# Yamaha CS-15 Emulation — Viability Study

*Status: research/feasibility only. No code written.*

---

## 1. Verdict

**Yes — a very accurate CS-15 emulation is technically feasible, and the CS-15 is a better candidate than most vintage polysynths for a high-accuracy "white-box" model.**

Why this instrument is unusually tractable:

- It is **monophonic / duophonic** (1–2 voices). That leaves enormous CPU headroom for expensive per-sample circuit simulation and high oversampling. A CS-80 emulation must do 8 voices; the CS-15 needs 1–2.
- It uses the **same Yamaha IG custom-chip family as the CS-80** (`IG00153` VCO, `IG00158` waveshaper, `IG00156` VCF, `IG00151` VCA). The CS-80 has been studied publicly in some depth, so a lot of the hardest reverse-engineering work is already documented.
- The architecture is small and legible: **2 VCOs → 2 mixers → 2 multimode filters → 2 VCAs → one summed output**, plus 2 ADSRs, 1 LFO, noise, and an external input.
- The "analogue character" is concentrated in a few identifiable nonlinear blocks — above all the **IG00156 state-variable filter** — rather than spread across a large, undocumented polyphonic voice card.

**But "accurate" needs a definition.** Treat it as: *in a blind, loudness-matched ABX test, across the instrument's useful range, listeners cannot reliably distinguish the plugin from the reference unit.* That is achievable. The last 10% is where most of the time goes.

A convincing, musical CS-15 can be built much faster than a research-grade replica. The realistic range is roughly **4–6 months for a credible MVP** and **9–18 months for a polished, validated product**, depending on team size and how far you chase the last mile.

---

## 2. What the CS-15 actually is

| Block | Original design | Why it matters for modelling |
|---|---|---|
| **VCO 1 / VCO 2** | Yamaha `IG00153` saw-core VCO + `IG00158` waveshaper. Linear **Hz/V** control. Triangle, sawtooth and variable pulse (roughly 50–90% PW); white noise. Footage switch; VCO1 fine detune (~±75 cents), VCO2 coarse (~+850/−750 cents). Individual **auto-bend** per VCO. | The VCO is **not** a generic analogue saw. It is a linear-CV relaxation oscillator with a fixed **~30 µs reset pulse** at the start of every cycle, and the waveshaper inherits that pulse. This affects high-note timbre and tuning. Hz/V means vibrato and portamento are **linear in frequency**, not in cents — a subtle but audible behaviour. |
| **Mixer 1 / Mixer 2** | VCO1 feeds **both** mixers. VCO2 feeds only Mixer 2. External input / noise feeds only Mixer 1. | This is a real routing constraint and a big part of the CS-15's dual-filter sounds. Do not "normalise" it to a single mixer. |
| **VCF 1 / VCF 2** | Yamaha `IG00156` 2-pole **state-variable filter**. LP and HP at 12 dB/oct, BP at 6 dB/oct. Cutoff and resonance per filter; Q roughly 0.5–10. Either/both envelopes, with +/− polarity. LFO modulation. "Brilliance" slider offsets one or both filters. | This is the heart of the sound. Resonance is achieved by **damping**, not a positive-feedback loop, so it **does not self-oscillate** by design. Q is **frequency-dependent**, and there is a gentle single-pole low-pass behaviour. The input stage is level-sensitive and saturates. Real units vary; some can be coaxed into oscillation after calibration drift. |
| **VCA 1 / VCA 2** | Yamaha `IG00151` VCA. Each assignable to either envelope; "Initial Level" allows drone; LFO amplitude modulation. | The VCA control law and saturation are part of the "feel." Initial Level is a performance feature, not a bug. |
| **EG 1 / EG 2** | Two ADSR generators. Each has a switch that extends attack/decay/release roughly **5×**. | The CS-family envelope is a capacitor/OTA charge curve, not a mathematically perfect exponential. It may exhibit the CS "bend" (a faster initial fall followed by a longer tail). Verify against the CS-15 schematic/unit. |
| **LFO** | One LFO: sine/triangle, sawtooth, and sample-and-hold. Speed goes well into the **audio range**. Routable to pitch, PWM, filter and amplitude. | The audio-rate LFO is a characterful feature — it produces the "bubbling" and gnarly effects. Model the full range, including S&H stepping. |
| **Output** | Two independent channels summed to a **single mixed output**; output-stage gain/saturation; AC coupling. | The summing and output stage contribute to the sound. Keep internal headroom; do not normalise away the saturation. |
| **Control** | **Hz/V** CV, two CV/gate inputs (one per channel), portamento (max ~3.5 s), pitch-bend lever, brilliance slider. **No MIDI, no velocity, no aftertouch, no patch memory.** | Duophony is only possible via external CV/gate. The keyboard itself is monophonic. These absences are exactly where the plugin can add value. |

### The sound in one paragraph

The CS-15 is usually described as **clean, focused and controlled** rather than heavy or "Moog-like." Its personality comes from the **two 2-pole multimode filters** and the way they can be routed and offset: VCO1 into both filters at once, one LP and one HP/BP, produces hollow, vocal, phase-like tones that a single-filter monosynth cannot make. The filter's damping-based resonance, frequency-dependent Q and inability to self-oscillate give it a polite, precise character. The VCO's 30 µs reset pulse and Hz/V linearity add a particular high-note "edge" and a vibrato/portamento behaviour that is subtly different from V/Oct synths.

---

## 3. Can it be emulated accurately?

### 3.1 The four broad approaches

| Approach | How it works | Accuracy | Effort | CPU | Parameter control | Verdict |
|---|---|---|---|---|---|---|
| **White-box circuit modelling** | Translate the schematic into DSP: state-space / WDF / modified nodal analysis, with per-sample nonlinear solvers for OTAs, transistors, diodes. | Highest; captures nonlinearity and interaction. | High | Moderate–high (but only 1–2 voices) | Excellent; every knob maps to a circuit parameter. | **Recommended core.** |
| **Grey-box / measured behavioural** | Model each stage with measured transfer functions, static nonlinear curves, state-variable filters, fitted envelopes. | High (often 90–95%); the last few percent is hard. | Medium | Low–moderate | Excellent. | **Best MVP path.** |
| **Black-box neural** | Train an LSTM/TCN/diffusion model on recordings of the hardware. | Can be uncanny on training material; poor generalisation and parameter interpolation. | Medium–high (data hungry) | Moderate–high | Poor; hard to expose knobs and guarantee stability. | Useful as a **validation/residual** tool, not the primary engine. |
| **Sample-based** | Multi-sample every note/knob position. | Static snapshots only; no continuous modulation. | Very high (huge libraries) | Low | Poor; no real-time parameter sweep. | Not suitable for a playable, fully parameterised emulation. |

### 3.2 Recommended architecture

**A white-box circuit-derived core, calibrated with measurements, with a grey-box prototype first.**

1. **Start grey-box.** Build a fast, parameterised model of each stage (VCO, SVF, VCA, EG, LFO) using measured curves. This gives you a playable prototype in weeks and validates the parameter ranges.
2. **Replace the critical blocks with circuit models.** The filter is the priority: model the `IG00156` as a state-variable filter with damping-based Q, frequency-dependent Q, a gentle one-pole LP, input saturation, and the exact cutoff/EG/LFO summing. Then the VCO (linear Hz/V core + 30 µs reset + waveshaper) and the VCA/EG control laws.
3. **Calibrate against a reference unit.** Store a "unit profile" of component/calibration constants. Optionally offer "golden unit," "typical unit," and "worn/vintage" profiles.
4. **Use neural nets only where they earn their keep.** A small residual model or a learned noise/drift generator can help, but keep the interpretable circuit model as the backbone.
5. **Oversample aggressively.** 8×–16× for the nonlinear stages; anti-aliased VCO (PolyBLEP/ADAA/minBLEP for the reset pulse); implicit/WDF filter integration. Two voices makes this affordable.
6. **Keep a "Vintage" mode and an "Extended" mode.** Vintage = exact original behaviour (including no self-oscillation, no velocity, fixed routing). Extended = new features, clearly labelled.

### 3.3 What "accuracy" actually means

Accuracy is multidimensional. Decide which dimensions matter most:

- **Static timbre** — steady-state spectrum at a given knob setting.
- **Dynamic behaviour** — attack/decay/release shapes, transients, envelope "snap."
- **Nonlinear behaviour** — filter drive, resonance peak compression, VCA/output saturation.
- **Modulation behaviour** — LFO depth/rate, PWM, pitch bend, portamento, auto-bend.
- **Noise and drift** — the analogue "bed" and slow thermal movement.
- **Playability/feel** — latency, parameter response, MIDI feel.

For the CS-15, the priority order is usually: **filter → VCO reset/Hz-V behaviour → envelopes/VCAs → noise/drift → output stage.** The dual-filter routing is more important than the oscillator choice.

### 3.4 Why the CS-15 is a good candidate

- Only 1–2 voices, so high-accuracy simulation is computationally realistic.
- Shared IG chips with the CS-80, which has public reverse-engineering work.
- Simple, well-documented signal path.
- No internal effects to hide behind; the character is in the core.
- No patch memory in the original, so preset support is a clear, valuable addition without conflicting with "vintage" behaviour.

---

## 4. Limitations and risks

### 4.1 Technical

- **The custom ICs are not fully documented.** The `IG00153` is a complex chip (~120 BJTs, many current mirrors). The `IG00156` is understood at block level (SVF with variable-gm cells and damping), but exact internal values and nonlinearities are not public. Expect to fit/estimate, not to reproduce perfectly.
- **Unit-to-unit variation.** Component tolerances, calibration, aging, power-supply differences, and the fact that these are 40+ year-old instruments. "Accurate to which unit?" You must choose:
  - a **golden/reference unit** (recommended for a definitive sound),
  - a **typical unit** (average of several),
  - or a **range** with a "variance" control.
- **Thermal drift and noise are stochastic.** You can model their statistics and spectra, but not a specific unit's exact drift over time. Too much drift sounds broken; too little sounds sterile. Calibrate the amount.
- **Nonlinear solver stability and aliasing.** High resonance, high notes, fast modulation, and audio-rate LFO all stress the model. Needs oversampling, careful integration, and limiting/denormal protection. The filter is designed not to self-oscillate; do not force it in Vintage mode.
- **The "last mile."** Matching the exact transient, the filter's peak compression, the VCA control law, the output-stage saturation, and the way the two channels sum is where most of the time goes. Measurements alone are not enough; you need ears and ABX.
- **CPU vs quality.** Manageable at 1–2 voices, but a naive per-sample Newton solver at 16× oversampling can still be heavy. Optimise: fixed iteration counts, look-up tables, SIMD, adaptive oversampling.
- **Validation requires hardware.** Without a real CS-15 and a proper measurement/ABX protocol, "accuracy" is a claim rather than a verified property.

### 4.2 Perceptual

- **Loudness bias.** A slightly louder model always sounds "better." Every comparison must be loudness-matched.
- **Visual bias.** A faithful-looking panel makes people hear it as more accurate. Blind tests should hide the UI.
- **"Better" vs "accurate."** Many users prefer a slightly idealised, fatter, more stable version. Offer both, but do not call the idealised one "vintage."
- **The player and the recording chain.** The original's sound on records includes the player, the desk, the tape/converters, and the specific unit. A plugin can only model the instrument.

### 4.3 Legal and business

- **Patents:** the CS-15 is from 1978–82; relevant patents have long expired. Circuit emulation is generally lawful.
- **Trademark / trade dress:** "Yamaha," "CS-15," the logo, and the panel/case design are protected. Do **not** use the Yamaha name or logo in the product name or marketing without permission. Arturia licenses Yamaha for the CS-80 V — that is a strong signal that a commercial release should be licensed or given a distinct name. A factual "inspired by the Yamaha CS-15" statement may be defensible in some jurisdictions, but get advice.
- **Copyright:** do not copy the service-manual text, panel artwork, or photographs. Using the schematic as functional information is generally fine, but the drawing itself may be protected. Recreate, don't scan-and-ship.
- **Fonts and photos:** license them. The panel typeface and any product photography need clear rights.
- **Framework licences:** JUCE is GPL/commercial; the VST3 SDK is GPL/proprietary. If you ship closed-source, budget for the appropriate licences. Check the current terms before committing.
- **Personal/non-commercial use** carries much lower risk, but the trademark issue does not disappear if you distribute binaries.

### 4.4 Scope

- "Accurate sound + accurate look + VST3 + standalone + presets + extensions" is a **multi-disciplinary product**, not a single coding task. It needs DSP, analogue measurement, UI/UX, QA, and legal work.

---

## 5. What you need

### 5.1 Hardware

| Item | Why |
|---|---|
| **A serviced CS-15** (ideally 2–3 units) | The reference. One "golden" unit, one for unit-variation data, one "worn" unit for character. A technician who can calibrate it and keep it stable is essential. |
| **MIDI-to-CV interface supporting Hz/V** (e.g., Kenton Pro Solo MK3 or equivalent) | To drive the hardware from repeatable MIDI test sequences. Note: the CS-15 is Hz/V, not V/Oct. |
| **High-quality audio interface** | Low-noise, 96 kHz/24-bit recordings; stable clock. |
| **Oscilloscope** (≥100 MHz), DMM, signal generator, frequency counter | To measure the VCO reset pulse, filter response, CV levels, envelope timing. |
| **Spectrum analyser / audio analyser** | Sweeps, THD, noise, resonance behaviour. |
| **DI / attenuator / dummy load** | Safe, consistent capture of the output stage. |
| **Calibrated monitoring** | Treated room, neutral monitors, reference headphones. ABX is only as good as the monitoring. |

### 5.2 Documents

- **CS-15 service manual and schematic** (available online; note that some scans have errors — Florian Anwander's merged/corrected schematic is useful).
- **CS-15 owner's manual** (panel layout, intended ranges, patch examples).
- **Yamaha IC Guidebook** (block diagrams for `IG00153`, `IG00156`, `IG00151`).
- **CS-80 research**: Jürgen Haible's VCF analysis, Old Crow's `IG00153` measurements, Joachim Milson's interactive diagram, and the open-source **Tyrell80** CS-80 study (if its licence permits reuse).
- **Service notes / mods** (e.g., schematic corrections, known failure modes).

### 5.3 Software

- **C++17/20**, **JUCE** (or DPF/iPlug2), VST3 SDK, a DAW for testing, **pluginval**.
- **SPICE** (LTspice/Ngspice) for circuit simulation and fitting.
- **Python/NumPy/SciPy** (and librosa or similar) for measurement analysis, spectral comparison, and ABX tooling.
- **Git + CI**, crash reporting, and a test harness that renders MIDI sequences and compares against hardware captures.
- **Loudness-matching and ABX tools** (e.g., a custom ABX player, or existing perceptual-testing tools).

### 5.4 Visual assets

- **High-resolution, evenly lit photos or a flatbed scan** of the panel, knobs, sliders, switches, case, and any wear details. Colour-calibrate against a reference target.
- **Vector recreation** in Figma/Illustrator (recommended: scalable, resolution-independent, easier to license than photos) or a photo-based UI with vector overlays.
- **Font identification and licensing** (or a close, licensed match).
- **Knob/slider rendering**: vector or 3D-rendered, with realistic highlights/shadows; high-DPI assets (SVG or 2×/3× PNG).
- **Consistent visual language** for the added "Extended" panel, so it does not clash with the faithful front panel.

### 5.5 People

- **DSP engineer** — circuit modelling, real-time audio, optimisation.
- **Analogue technician** — calibration, measurement, unit care.
- **Sound designer** — patch design, voicing, validation.
- **UI/UX artist** — faithful panel and usable extended controls.
- **Beta testers** — blind ABX, DAW matrix, live use.

---

## 6. Plugin architecture: VST3 + standalone + MIDI

### 6.1 Framework choice

**JUCE is the pragmatic choice** for this brief:

- One codebase builds **VST3, Standalone, AU and AAX**.
- Mature audio/MIDI device handling for the standalone app (ASIO/WASAPI/CoreAudio).
- High-DPI GUI, preset management, parameter automation, MIDI learn.
- Large community and good tooling.

Alternatives:

- **DPF** — leaner and very open; VST3/CLAP/LV2; standalone on Windows is less turnkey.
- **iPlug2** — capable, but JUCE has the broader ecosystem.
- **CLAP** — worth adding later for future-proofing; not required for the brief.

> Check the current JUCE and VST3 SDK licences. If the plugin will be closed-source commercial, budget for a JUCE licence (or choose a permissive framework).

### 6.2 Engine design

- **Double-precision internal DSP**, 8×–16× oversampling around nonlinear stages.
- **Anti-aliased VCO**: PolyBLEP/ADAA for the saw/pulse edges, plus a dedicated model of the 30 µs reset pulse.
- **WDF or implicit state-variable filter** for the `IG00156`, with damping-based Q, frequency-dependent Q, one-pole LP, and input saturation.
- **Parameter smoothing / CV slew** that matches the hardware's response; avoids zipper noise and preserves the "analogue" feel.
- **Denormal protection**, click-free preset changes, and a **voice manager** for 1/2/4/8-voice modes.
- **Split "Vintage" and "Extended" signal paths** so the exact model is never polluted by optional features.

### 6.3 Standalone + MIDI keyboard

- Audio device selection (ASIO/WASAPI/CoreAudio), sample rate, buffer size, latency readout.
- MIDI input device selection, channel filter, hot-plug, **MIDI learn**, controller templates.
- On-screen keyboard, computer-keyboard input, pitch-bend/mod-wheel, sustain pedal.
- **Program Change / Bank Select**, setlist, panic, seamless patch changes.
- **Pitch bend, mod wheel, aftertouch/MPE** (extended), velocity routing (extended).
- Save/load audio and MIDI settings globally, independent of patches.

### 6.4 GUI

- Faithful front panel as the default view; **added features in a secondary "Extended" tab or drawer** so the original look is preserved.
- Resizable, high-DPI, tooltips, value readouts, fine-drag, double-click-to-default, undo/redo, A/B compare.
- Subtle, optional "vintage" wear; do not overdo it.
- Do not ship the Yamaha logo/name without permission.

### 6.5 Testing

- **pluginval** for VST3 validation.
- DAW matrix: Reaper, Cubase, Ableton Live, Studio One, Logic (via AU), Bitwig.
- Sample rates 44.1–192 kHz; buffer sizes 32–1024; offline render; automation; state save/load; preset round-trip.
- Windows and macOS; later Linux if desired.
- Stress tests: audio-rate LFO, max resonance, fastest envelopes, 2-voice duophony, preset changes under load.

---

## 7. Presets and portability

### 7.1 Formats

| Format | Use | Portability |
|---|---|---|
| **VST3 `.vstpreset`** | Host/DAW preset management. | Good across DAWs, but tied to the plugin's class ID and the chunk format. Not the best sole sharing format. |
| **Custom `.cs15p` JSON** | Primary portable patch format for sharing between users/instances. | Excellent: human-readable, versioned, diffable, platform-independent. |
| **MIDI Program Change / Bank Select** | Live set changes, hardware controllers. | Good, but limited to 128/16k slots; needs a mapping. |
| **SysEx** | Optional patch dump to/from hardware or other instances. | Good if implemented; the original has no MIDI, so this is an extension. |
| **Patch-sheet PDF/PNG** | For owners of a real CS-15 (which has no memory). | Prints slider/knob positions; the only practical way to transfer a patch to hardware. |

### 7.2 Design rules for the portable format

- **Stable parameter IDs** — never rename; keep a migration map for old presets.
- **Semantic values** — store parameter values, not raw memory or object layouts. Endian-independent.
- **Versioned schema** — include a format version and an **engine version**; warn if a preset is newer than the plugin.
- **Metadata** — name, author, category, tags, notes, created/modified, source (hardware/plugin), optional audio preview.
- **Checksum** — detect corruption.
- **Validation** — a JSON schema and a validator; reject or repair gracefully.
- **Round-trip tests** — Windows/macOS, multiple DAWs, old/new plugin versions, forward/backward compatibility.

### 7.3 Sharing UX

- Drag-and-drop a patch file onto the plugin.
- "Share patch" → single file + QR code / copy-as-text / URL scheme.
- Optional cloud/community browser (later).
- "Export patch sheet" for hardware owners.
- Distinguish **Save** (to the user's library) from **Export** (a shareable file).

---

## 8. Facilities the original never had

| Facility | Original | Plugin extension | Notes |
|---|---|---|---|
| **Patch memory / browser** | None | Preset browser, tags, favourites, A/B, undo | The single biggest quality-of-life win. |
| **MIDI** | None | MIDI in/out, CC, program change, MIDI learn | Essential for the standalone + controller brief. |
| **Velocity / aftertouch / MPE** | None | Routable to filter, VCA, PWM, etc. | Keep off by default in Vintage mode. |
| **Poly / unison / duo** | Mono; duophonic only via external CV | 1/2/4/8-voice modes, unison, stacking | The CS-15's two channels make 2-voice duophony natural. |
| **Arpeggiator / sequencer** | None | Arp, step sequencer, tempo sync | Optional; keep out of the vintage path. |
| **Effects** | None | Chorus/ensemble, phaser, delay, reverb, drive | Post-core, bypassable, off by default. |
| **Modulation matrix** | Fixed routing | Extra LFO/EG, filter key tracking, filter FM, sync, cross-mod, sub-osc | The CS-30/CS-80 family and common mods point the way. |
| **Microtuning / pitch bend range** | Fixed | Scala/tuning tables, bend range | Useful for microtonal players. |
| **Portamento modes** | One glide | Legato/always/off, constant-time/constant-rate | Quality-of-life. |
| **Vintage drift / variance** | Unit-dependent | Amount control, unit profiles | Default to the measured reference unit. |
| **Oversampling / quality** | N/A | Eco/standard/ultra | Let users trade CPU for precision. |
| **External input / separate outs** | External in; one mixed out | Process external audio; optional separate channel outs | The CS-15D had separate outs; the CS-15 did not. |
| **Preset sharing** | None | JSON/QR/URL, patch sheets | See section 7. |
| **Accessibility / UI scaling** | N/A | Resizable, high-DPI, tooltips, keyboard navigation | Important for a modern plugin. |

**Rule:** the default must be **Vintage** — exact routing, no self-oscillation, no velocity, fixed behaviour. Extensions are opt-in and clearly labelled. Do not "fix" the original's limitations in the vintage path; that is the whole point of an accurate emulation.

---

## 9. Effort and phased plan

| Phase | Work | Rough duration |
|---|---|---|
| **0. Reference & measurement** | Acquire/service a CS-15; document; measure VCO, VCF, VCA, EG, LFO, noise, output; build a capture library and ABX protocol. | 4–8 weeks |
| **1. Grey-box prototype** | Parameterised VCO/SVF/VCA/EG/LFO; playable; validate ranges and routing. | 6–10 weeks |
| **2. White-box core** | Circuit-derived models of the critical blocks; calibration; oversampling; optimisation. | 3–6 months |
| **3. Product shell** | JUCE VST3 + standalone; GUI; MIDI; preset system; automation; state save/load. | 2–3 months |
| **4. Extensions** | Velocity/MPE, poly/unison, arp, effects, mod matrix, drift/variance, sharing UX. | 2–3 months |
| **5. Validation & polish** | ABX, DAW matrix, pluginval, performance, manuals, beta. | 2–4 months |

**Total:** ~9–18 months for a polished product; ~4–6 months for a credible MVP; longer for a solo part-time effort.

**Costs to budget:**

- CS-15 purchase + service/calibration.
- MIDI-CV interface, audio interface, oscilloscope, test gear.
- JUCE/VST3 licences (if closed-source commercial).
- Font/photo licences.
- DSP/UI/sound-design time; beta testers.
- Legal review for trademark/trade dress.

---

## 10. Go / no-go checklist

- [ ] Can you obtain a **serviced CS-15** and a technician to keep it calibrated? Without this, accuracy is unverifiable.
- [ ] Have you decided between a **golden unit**, a **typical unit**, and a **range/profile** approach?
- [ ] Are you willing to do **measurement + loudness-matched ABX**? If not, expect "close," not "accurate."
- [ ] Is this **personal** or **commercial**? If commercial with the Yamaha name, plan for a licence or a distinct brand.
- [ ] Which extensions are **must-have** vs nice-to-have? (Patch memory and MIDI are must-haves for the brief; arp/effects are optional.)
- [ ] What are the **target platforms/DAWs** and the **timeline/budget**?
- [ ] Do you want to **license or reuse** existing CS-80 research (e.g., Tyrell80) where the licence allows?

---

## 11. Sources and further reading

- Vintage Synth Explorer — Yamaha CS-15: <https://www.vintagesynth.com/yamaha/cs-15>
- Wikipedia — Yamaha CS-15: <https://en.wikipedia.org/wiki/Yamaha_CS-15>
- The Synth Source — Yamaha CS-15: <https://thesynthsource.com/yamaha-cs-15/>
- Yamaha CS-15 service manual (scanned): <https://www.florian-anwander.de/yamaha_cs15/Yamaha_CS-15_Servicemanual.pdf>
- Yamaha CS-15 owner's manual: <https://synthfool.com/docs/Yamaha/CS_Series/Yamaha%20CS-15%20Owners%20Manual.pdf>
- Eddy Bergman — Yamaha CS filter with IG00156: <https://www.eddybergman.com/2025/02/Yamaha%20CS%20VCF.html>
- Jürgen Haible — CS-80 VCF analysis (SPICE): <http://www.jhaible.com/cs80_vcf_spice_jh.pdf>
- Old Crow — The Yamaha IG00153 VCO chip: <https://www.cs80.com/vco.html>
- Joachim Milson — CS-80 interactive diagram (VCO, waveshaper, filters, EGs): <http://joachim.milson.free.fr/cs80-interactive-diagram/master-boards.html>
- Tyrell80 — open-source CS-80 study (same IG chip family): <https://github.com/nagualcode/tyrell80>
- VST 3 preset format: <https://steinbergmedia.github.io/vst3_dev_portal/pages//Technical+Documentation/Locations+Format/Preset+Format.html>
- Audio plugin frameworks compared (JUCE, iPlug2, DPF, nih-plug): <https://sonore.dev/blog/audio-plugin-frameworks-compared/>
- Attack Magazine — The legalities of emulations: <https://www.attackmagazine.com/features/long-read/the-legalities-of-emulations/>

---

*This document is a feasibility study, not legal advice. Trademark and copyright questions should be reviewed by a qualified lawyer in your jurisdiction.*
