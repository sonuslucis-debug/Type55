#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <cmath>

/*
    Small, allocation-free DSP primitives for the Type 55 voice.
    Nothing here depends on JUCE GUI code, so the engine can be rendered offline.
*/

namespace type55::dsp
{

inline float polyBlep (float t, float dt) noexcept
{
    if (dt <= 0.0f || dt >= 0.5f)
        return 0.0f;

    if (t < dt)
    {
        const auto x = t / dt;
        return x + x - x * x - 1.0f;
    }

    if (t > 1.0f - dt)
    {
        const auto x = (t - 1.0f) / dt;
        return x * x + x + x + 1.0f;
    }

    return 0.0f;
}

//------------------------------------------------------------------------------------------
// Band-limited-ish oscillator: triangle, saw, pulse with PolyBLEP on the discontinuities.
class Vco
{
public:
    enum Wave { triangle = 0, saw = 1, pulse = 2 };

    void prepare (double newSampleRate) noexcept
    {
        sampleRate = newSampleRate > 0.0 ? newSampleRate : 44100.0;
        reset();
    }

    void reset() noexcept { phase = 0.0; wrapped = false; }

    // True once after a phase wrap, for oscillator hard sync.
    bool consumeWrap() noexcept
    {
        const auto result = wrapped;
        wrapped = false;
        return result;
    }

    float process (float frequencyHz, int wave, float pulseWidth) noexcept
    {
        const auto dt = (float) juce::jlimit (0.0, 0.45, (double) frequencyHz / sampleRate);

        phase += dt;
        if (phase >= 1.0)
        {
            phase -= 1.0;
            wrapped = true;
        }

        const auto t = (float) phase;

        switch (wave)
        {
            case triangle:
                return 2.0f * std::abs (2.0f * t - 1.0f) - 1.0f;

            case saw:
                return 2.0f * t - 1.0f - polyBlep (t, dt);

            default:
            {
                const auto pw = juce::jlimit (0.05f, 0.95f, pulseWidth);
                auto out = t < pw ? 1.0f : -1.0f;
                out += polyBlep (t, dt);

                auto t2 = t + 1.0f - pw;
                if (t2 >= 1.0f)
                    t2 -= 1.0f;

                out -= polyBlep (t2, dt);
                return out;
            }
        }
    }

private:
    double phase = 0.0;
    bool wrapped = false;
    double sampleRate = 44100.0;
};

//------------------------------------------------------------------------------------------
// TPT state-variable filter (Zavalishin), with an optional saturating input stage.
class Svf
{
public:
    enum Mode { lowPass = 0, bandPass = 1, highPass = 2 };

    void prepare (double newSampleRate) noexcept
    {
        sampleRate = newSampleRate > 0.0 ? newSampleRate : 44100.0;
        reset();
    }

    void reset() noexcept { ic1 = ic2 = 0.0f; }

    float process (float input, float cutoffHz, float resonance, int mode, float drive) noexcept
    {
        const auto nyquist = (float) (sampleRate * 0.45);
        const auto fc = juce::jlimit (20.0f, nyquist, cutoffHz);

        const auto g = std::tan (juce::MathConstants<float>::pi * fc / (float) sampleRate);
        const auto q = 0.5f + juce::jlimit (0.0f, 1.0f, resonance) * 9.5f;
        const auto k = 1.0f / q;

        const auto a1 = 1.0f / (1.0f + g * (g + k));
        const auto a2 = g * a1;
        const auto a3 = g * a2;

        auto x = input;

        if (drive > 0.001f)
        {
            const auto d = 1.0f + drive * 8.0f;
            x = std::tanh (x * d) / std::tanh (d);
        }

        const auto v3 = x - ic2;
        const auto v1 = a1 * ic1 + a2 * v3;
        const auto v2 = ic2 + a2 * ic1 + a3 * v3;

        ic1 = 2.0f * v1 - ic1;
        ic2 = 2.0f * v2 - ic2;

        switch (mode)
        {
            case bandPass: return v1;
            case highPass: return x - k * v1 - v2;
            default:       return v2;
        }
    }

private:
    float ic1 = 0.0f, ic2 = 0.0f;
    double sampleRate = 44100.0;
};

//------------------------------------------------------------------------------------------
// RBJ biquad, used for the decimation filter when oversampling.
class Biquad
{
public:
    void setLowPass (double sampleRate, float cutoffHz, float q) noexcept
    {
        const auto w0 = juce::MathConstants<double>::twoPi
                          * juce::jlimit (20.0, sampleRate * 0.49, (double) cutoffHz) / sampleRate;
        const auto cosw = std::cos (w0);
        const auto alpha = std::sin (w0) / (2.0 * juce::jmax (0.1f, q));

        const auto a0 = 1.0 + alpha;
        b0 = (float) ((1.0 - cosw) * 0.5 / a0);
        b1 = (float) ((1.0 - cosw) / a0);
        b2 = b0;
        a1 = (float) (-2.0 * cosw / a0);
        a2 = (float) ((1.0 - alpha) / a0);
    }

    void reset() noexcept { z1 = z2 = 0.0f; }

    float process (float x) noexcept
    {
        const auto y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }

private:
    float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f, a1 = 0.0f, a2 = 0.0f;
    float z1 = 0.0f, z2 = 0.0f;
};

//------------------------------------------------------------------------------------------
// Analogue-feeling ADSR: exponential attack with a slight overshoot, exponential decay
// and release. The 5x range switch multiplies A/D/R.
class Adsr
{
public:
    void prepare (double newSampleRate) noexcept
    {
        sampleRate = newSampleRate > 0.0 ? newSampleRate : 44100.0;
        reset();
    }

    void reset() noexcept
    {
        stage = idle;
        value = 0.0f;
    }

    void set (float attackSec, float decaySec, float sustainLevel, float releaseSec,
              bool range5x, float bendAmount = 0.0f) noexcept
    {
        const auto mult = range5x ? 5.0f : 1.0f;
        const auto bent = juce::jlimit (0.0f, 1.0f, bendAmount);

        attackCoef   = coefficient (attackSec  * mult);
        decayCoef    = coefficient (decaySec   * mult);
        releaseCoef  = coefficient (releaseSec * mult);
        sustainValue = juce::jlimit (0.0f, 1.0f, sustainLevel);

        // Bend turns the decay into a fast-then-slow two-stage curve.
        decayFastCoef = coefficient (decaySec * mult * (1.0f - 0.6f * bent));
        decaySlowCoef = coefficient (decaySec * mult * (1.0f + 2.5f * bent));
        bend = bent;
    }

    void noteOn() noexcept
    {
        stage = attack;
    }

    void noteOff() noexcept
    {
        if (stage != idle)
            stage = release;
    }

    void kill() noexcept
    {
        stage = idle;
        value = 0.0f;
    }

    bool isActive() const noexcept { return stage != idle; }

    float process() noexcept
    {
        switch (stage)
        {
            case attack:
                value += (1.18f - value) * attackCoef;
                if (value >= 1.0f)
                {
                    value = 1.0f;
                    stage = decay;
                }
                break;

            case decay:
            {
                const auto threshold = sustainValue + (1.0f - sustainValue) * 0.35f;
                const auto coefficientToUse = (bend > 0.0f && value > threshold)
                                                  ? decayFastCoef : decaySlowCoef;

                value += (sustainValue - value) * coefficientToUse;

                if (std::abs (value - sustainValue) < 0.0005f)
                {
                    value = sustainValue;
                    stage = sustain; // holds until note off
                }
                break;
            }

            case sustain:
                value = sustainValue;
                break;

            case release:
                value += (0.0f - value) * releaseCoef;
                if (value < 0.0002f)
                {
                    value = 0.0f;
                    stage = idle;
                }
                break;

            case idle:
            default:
                break;
        }

        return value;
    }

private:
    enum Stage { idle, attack, decay, sustain, release };

    float coefficient (float seconds) const noexcept
    {
        const auto t = juce::jmax (0.0005f, seconds);
        return 1.0f - std::exp (-1.0f / (t * (float) sampleRate));
    }

    Stage stage = idle;
    float value = 0.0f;
    float attackCoef = 0.01f, decayCoef = 0.01f, releaseCoef = 0.01f;
    float decayFastCoef = 0.01f, decaySlowCoef = 0.01f;
    float bend = 0.0f;
    float sustainValue = 0.7f;
    double sampleRate = 44100.0;
};

//------------------------------------------------------------------------------------------
// LFO: sine, saw, sample-and-hold. Runs at full sample rate.
class Lfo
{
public:
    enum Wave { sine = 0, saw = 1, sampleHold = 2 };

    void prepare (double newSampleRate) noexcept
    {
        sampleRate = newSampleRate > 0.0 ? newSampleRate : 44100.0;
        reset();
    }

    void reset() noexcept
    {
        phase = 0.0;
        held = 0.0f;
    }

    float process (int wave, float rateHz) noexcept
    {
        const auto rate = juce::jlimit (0.02f, 100.0f, rateHz);
        const auto dt = (double) rate / sampleRate;

        phase += dt;

        if (phase >= 1.0)
        {
            phase -= 1.0;
            held = random.nextFloat() * 2.0f - 1.0f;
        }

        switch (wave)
        {
            case saw:        return (float) (2.0 * phase - 1.0);
            case sampleHold: return held;
            default:         return (float) std::sin (phase * juce::MathConstants<double>::twoPi);
        }
    }

private:
    double phase = 0.0;
    float held = 0.0f;
    juce::Random random;
    double sampleRate = 44100.0;
};

} // namespace type55::dsp
