#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

#include "DspPrimitives.h"

#include <array>

namespace type55
{

/*
    Flat parameter snapshot, filled from APVTS once per block.
    Keeping it a plain struct keeps the engine free of JUCE parameter plumbing.
*/
struct Params
{
    float masterVolume   = 0.8f;
    float masterTuneCents = 0.0f;
    float glideSeconds   = 0.0f;
    float pitchBendRange = 2.0f;
    float pitchWheel     = 0.0f;   // -1 .. +1
    float modWheel       = 0.0f;   //  0 .. 1
    int   voiceMode      = 0;      // 0 mono, 1 duo
    int   notePriority   = 0;      // 0 last, 1 low, 2 high
    float brilliance     = 0.0f;   // -1 .. +1
    int   brillianceTarget = 0;    // 0 both, 1 vcf1, 2 vcf2
    float drift          = 0.0f;
    float variance       = 0.0f;
    int   quality        = 0;      // 0..3 => 1x, 2x, 4x, 8x
    bool  vintageMode    = true;
    int   polyVoiceCount = 4;      // 2, 4 or 8

    // Extended performance and oscillator options
    float velocityToVca    = 0.0f;
    float velocityToVcf    = 0.0f;
    float aftertouchToVcf  = 0.0f;
    float aftertouchToLfo  = 0.0f;
    int   velocityCurve    = 0;    // 0 linear, 1 soft, 2 hard
    int   octaveShift      = 0;    // -2 .. +2
    int   transpose        = 0;    // -12 .. +12 semitones
    bool  oscSync          = false;
    float crossMod         = 0.0f;
    float subLevel         = 0.0f;
    float filterFm         = 0.0f;

    // Tuning
    int tuningMode = 0;            // 0 equal, 1 just, 2 Scala
    int tuningRoot = 0;            // pitch class of the root
    std::array<float, 64> scalaCents {};
    int scalaCount = 0;

    struct VcoSettings
    {
        int   wave      = 1;       // 0 tri, 1 saw, 2 pulse
        int   footage   = 1;       // index into footageRatios
        float tune      = 0.0f;    // semitones
        float pw        = 0.5f;
        float level     = 1.0f;
        float autoBend  = 0.0f;
        bool  on        = true;
    };

    VcoSettings vco1, vco2;

    struct MixSettings
    {
        float noise       = 0.0f;
        float ext         = 0.0f;  // no input bus yet; reserved
        float vco1ToVcf1  = 1.0f;
        float vco1ToVcf2  = 1.0f;
        float vco2ToVcf2  = 1.0f;
        float vco2ToVcf1  = 0.0f;
        float noiseToVcf2 = 0.0f;
    };

    MixSettings mix;

    struct VcfSettings
    {
        int   mode       = 0;      // 0 lp, 1 bp, 2 hp
        float cutoff     = 1200.0f;
        float resonance  = 0.2f;
        float envAmount  = 0.4f;
        int   envSource  = 0;      // 0 eg1, 1 eg2
        float lfoAmount  = 0.0f;
        float keyTrack   = 0.0f;
        float drive      = 0.0f;
        bool  on         = true;
    };

    VcfSettings vcf1, vcf2;

    struct VcaSettings
    {
        float level     = 0.9f;
        float initial   = 0.0f;
        int   egSource  = 0;
        float lfoAmount = 0.0f;
        bool  on        = true;
    };

    VcaSettings vca1, vca2;

    struct EgSettings
    {
        float attack   = 0.005f;
        float decay    = 0.35f;
        float sustain  = 0.75f;
        float release  = 0.30f;
        bool  range5x  = false;
        float bend     = 0.0f;
    };

    EgSettings eg1, eg2;

    struct LfoSettings
    {
        float rate   = 5.0f;
        int   wave   = 0;
        float pitch  = 0.0f;
        float pwm    = 0.0f;
        float filter = 0.0f;
        float vca    = 0.0f;
        bool  sync   = false;
        bool  retrig = false;
    };

    LfoSettings lfo;

    // Host tempo and the rate knob position, for LFO tempo sync.
    float bpm = 120.0f;
    float lfoRateNorm = 0.5f;
};

class Engine
{
public:
    // Scope taps, in meter-cycle order.
    enum class ScopeTap { vco1 = 0, vco2, vcf1, vcf2, vca1, vca2, count };

    static constexpr int scopeSize = 2048;
    static constexpr int maxPolyVoices = 8;

    /*  One polyphonic note: the complete dual-channel voice.  */
    struct PolyVoice
    {
        dsp::Vco vco1, vco2;
        dsp::Svf vcf1, vcf2;
        dsp::Adsr eg1, eg2;

        int note = -1;
        bool active = false;
        juce::uint32 age = 0;

        double currentFreq = 440.0, targetFreq = 440.0;
        double subPhase = 0.0, driftPhase1 = 0.0, driftPhase2 = 0.0;
        double driftRate1 = 0.0, driftRate2 = 0.0;
        double sampleRate = 44100.0;
        float autoBendCoef = 0.0f;
        float autoBendValue = 0.0f;
        float velocity = 1.0f;
        float shapedVelocity = 1.0f;

        struct Outputs
        {
            float vco1 = 0.0f, vco2 = 0.0f, vcf1 = 0.0f, vcf2 = 0.0f;
            float vca1 = 0.0f, vca2 = 0.0f;
        };

        void prepare (double sampleRate);
        void reset();
        void start (int midiNote, float vel, const Params& params, double sampleRate,
                    double frequency);
        void release();
        bool isFinished() const noexcept { return ! eg1.isActive() && ! eg2.isActive(); }

        Outputs render (const Params& params, float lfoValue, float bendRatio,
                        float masterTuneRatio, float modDepth, float glideCoef,
                        juce::Random& noiseRandom);
    };

    Engine() = default;

    void prepare (double newSampleRate, int maximumBlockSize, int numOutputChannels);
    void reset();

    void setParams (const Params& newParams) noexcept { params = newParams; }

    void process (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) noexcept;

    double getSampleRate() const noexcept { return sampleRate; }

    // Post-VCA RMS per channel (0 = VCA 1, 1 = VCA 2), for the VU meters.
    float getMeterLevel (int channel) const noexcept
    {
        return meterLevel[juce::jlimit (0, 1, channel)].load (std::memory_order_relaxed);
    }

    // Copies the most recent samples from a scope tap. Safe to call from the UI thread.
    void readScope (int tap, float* destination, int count) const noexcept;

    // Frequency of a MIDI note under the active tuning system.
    double frequencyForNote (int midiNote) const noexcept;

    // LFO rate in Hz, honouring tempo sync.
    float getEffectiveLfoRate() const noexcept { return effectiveLfoRate(); }

private:
    void render (float* channel1, float* channel2, int startSample, int numSamples) noexcept;
    void updateInternalRate() noexcept;
    void handleMidi (const juce::MidiMessage& message) noexcept;

    void noteOn (int note, float velocity) noexcept;
    void noteOff (int note) noexcept;
    void releaseNote (int note) noexcept;
    void releaseSustained() noexcept;
    void allNotesOff() noexcept;

    int  selectNote() const noexcept;
    void updateAssignments() noexcept;
    float effectiveLfoRate() const noexcept;

    void polyNoteOn (int note, float velocity) noexcept;
    void polyNoteOff (int note) noexcept;
    void renderPolySegment (float* channel1, float* channel2, int startSample,
                            int numSamples, float bendRatio, float masterTuneRatio,
                            float modDepth, float glideCoefLocal) noexcept;

    Params params;

    dsp::Vco vco1, vco2;
    dsp::Svf vcf1, vcf2;
    dsp::Adsr eg1, eg2;
    dsp::Lfo lfo;
    juce::Random noiseRandom;

    // Note stack
    std::vector<int> heldOrder;
    std::vector<int> sustainedNotes;
    bool sustainPedal = false;
    bool  held[128] {};
    bool  gate1 = false, gate2 = false;
    int   note1 = -1, note2 = -1;
    float playedNote1 = 60.0f, playedNote2 = 60.0f;
    float velocity = 1.0f;

    // Pitch, one per channel (Duo mode gives each channel its own note)
    double currentFreq1 = 440.0, currentFreq2 = 440.0;
    double targetFreq1 = 440.0, targetFreq2 = 440.0;
    double glideCoef = 1.0;
    float  autoBendValue = 0.0f;
    float  autoBendCoef = 0.0f;

    // Slow drift
    double driftPhase1 = 0.0, driftPhase2 = 0.0;

    float midiPitchBend = 0.0f;
    float midiModWheel = 0.0f;
    float aftertouch = 0.0f;
    float shapedVelocity = 1.0f;
    float lastOsc2 = 0.0f;
    double subPhase = 0.0;

    float lastEnv1 = 0.0f, lastEnv2 = 0.0f;

    std::atomic<float> meterLevel[2] { { 0.0f }, { 0.0f } };
    double meterSum1 = 0.0, meterSum2 = 0.0;
    int meterSamples = 0;

    std::array<std::array<float, scopeSize>, (size_t) ScopeTap::count> scopeData {};
    std::atomic<int> scopeWritePos { 0 };
    int scopePos = 0;
    int scopeCounter = 0;

    // Oversampling: render at factor x base rate, then decimate.
    double baseSampleRate = 44100.0;
    int oversampleFactor = 1;
    juce::AudioBuffer<float> renderBuffer;
    dsp::Biquad decimator[2][2];

    std::array<PolyVoice, maxPolyVoices> polyVoices;
    juce::uint32 voiceAgeCounter = 0;

    double sampleRate = 44100.0;
    int    blockSize = 512;
    int    outputChannels = 2;

    static constexpr double footageRatios[6] = { 0.5, 1.0, 1.5, 2.0, 3.0, 4.0 };

    JUCE_LEAK_DETECTOR (Engine)
};

} // namespace type55
