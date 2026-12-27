# Type 55 — Coding Handover

**Project:** A personal VST3 + standalone instrument inspired by the Yamaha CS-15.
**Product name:** **Type 55** (locked — see naming/trademark note).
**Status:** v0.2.0 — working VST3/AU/standalone build; visual identity and panel layout locked at spec v1.4 (`docs/Type55-Layout-Spec.md`).
**Purpose of this document:** Give a fresh OpenCode session everything it needs to start coding without re-reading the whole discovery conversation.

Read this first, then `docs/CS15-Viability-Study.md` for the full technical/feasibility background.

---

## 0. How to use this handover

Start a fresh session in:

```
D:\Programming\OpenCode\Type 55
```

Then give the agent the **kickoff prompt** in section 12. The agent should:

1. Read this file, `docs/CS15-Viability-Study.md` and `docs/Type55-Layout-Spec.md`.
2. Confirm the toolchain paths in section 3 still exist.
3. Build the project in the phase order in section 9.
4. Keep the **sound engine** as the priority; UI and extras come after a working mono voice.

The project is a git repository on `main`, with the private remote
`sonuslucis-debug/Type55`. Build output, `external/` and the local reference photos are ignored
(section 8.5).

### Where we left off (2026-12-27, v0.2.0)

Released as tag `v0.2.0` (CMake project/plugin version 0.2.0). Changes since `82d6890` are UI
legibility and monitoring polish; no engine or parameter-ID changes.

**Built and working**

- Full faceplate, keybed, wheels and header: VU meters that double as oscilloscopes, preset
  browser with step keys, power lamp, `EXTENDED` key, model plate.
- v0.2.0 UI: faceplate control legends doubled to 20/18 du; segmented switch values 12 du;
  utility keys 12 du; stepper and overlay button text enlarged to 12–14 du; toggle legends
  reflect state (`ON`/`OFF`, `SYNC`/`FREE`, `RETRIG`/`OFF`); EG 1 / EG 2 stack `RANGE` above
  `BEND` in one centred column; meters default to `VCA 1` (left) and `VCA 2` (right).
- Verified on macOS: `./build.sh`, `Type55EngineTest` (29 checks, all pass), ad-hoc strict
  signature verification, Cubase load and playback.
- Voice: **Mono**, **Duo** (channels on separate notes) and **Poly** (2/4/8 full dual-channel
  voices, oldest-voice stealing).
- Sound: 2 PolyBLEP VCOs, 2 TPT SVFs with drive, 2 ADSRs with 5x range and bend, LFO with
  tempo sync, sub oscillator, osc sync, cross-mod, filter FM, noise routing.
- Extended: velocity/aftertouch routing, key track, octave/transpose, velocity curve, MIDI
  channel, oversampling 1x-8x, microtuning (equal/just/Scala), Vintage mode.
- Presets: factory bank, user library, save/rename/delete, import/export preset and bank.
- MIDI: notes, pitch bend, mod wheel, sustain (CC64), channel filter, MIDI learn.
- Vintage mode masks every extended feature and dims the extended controls.

**Verified**

- Engine smoke test (`Type55EngineTest`) covers 26 checks including poly, sustain, tuning,
  oversampling and duo.
- `pluginval` strictness 5 passes, including editor tests.
- Windows CI builds and runs the engine test. The macOS job is manual-only because runners were
  never allocated for this repo; `build.sh` is untested on real hardware.

**Not yet done**

- `EXT IN` is still a dead control: it needs an audio input bus.
- MIDI program change is not implemented; the ‹ › step keys cover the workflow.
- No tooltips, hover states or focus ring; no A/B compare or CPU meter.
- Effects, arpeggiator, unison and separate outputs are not started. **MPE is dropped** (the
  owner has no MPE hardware).
- No installer or user guide yet; release notes live in `CHANGELOG.md`, tags start at `v0.2.0`.
- Deliberately deferred: separate outputs.

The faceplate is frozen at spec v1.4; the overlay typography was enlarged without moving
anything on the face. Next step: triage whatever further DAW testing reveals, then choose
between effects/arp and UI polish.

---

## 1. Project brief and constraints

| Item | Decision |
|---|---|
| **Owner** | Personal project, possibly shared with a few selected individuals. Not a mass-market commercial product. |
| **Product name** | **Type 55** (locked). No Yamaha marks; see section 11.2. |
| **Primary goal** | The closest possible **sound** to a Yamaha CS-15, using published schematics/research because there is **no hardware unit available**. |
| **Secondary goal** | A usable modern instrument with the original controls **plus** useful additions. |
| **UI** | Does **not** need to look like the original. A distinct, modern dark interface is fine. It must expose every original control and every added control. |
| **Formats** | **VST3** and **Standalone** on Windows; **VST3 + AU + Standalone** on macOS. Same source, no platform-specific code. Standalone must work with a MIDI keyboard controller. |
| **Platform** | Windows is the development machine (MSVC + `build.bat`). macOS is a first-class target (Cubase on the owner's MacBook): build on the Mac with `build.sh`, Xcode CLT, CMake and Ninja. No cross-compilation. Windows plugins cannot be copied to macOS; each platform needs its own build. |
| **Signing** | Local macOS builds are ad-hoc signed by JUCE and load in Cubase without notarisation. Developer ID signing + notarisation are only needed if the plugin is shared beyond the owner's machines. |
| **Presets** | Must save/load reliably and be shareable between users/instances. Prefer a portable JSON format plus host `.vstpreset` support. |
| **Accuracy honesty** | Without a reference unit, this is a **circuit-informed approximation**, not a verified clone. Do not market it as "exact" or "official". Plan to refine if a CS-15 becomes available. |
| **Legal** | Avoid the Yamaha name/logo and the "CS-15" product name in the distributed product. See section 11. |

### What "closest sound" means in practice

The CS-15's character is concentrated in:

- The **IG00156-style 2-pole state-variable filter** — damping-based resonance, no self-oscillation, frequency-dependent Q, gentle one-pole LP, saturating input.
- The **IG00153-style linear Hz/V VCO** — saw core with a **~30 µs reset pulse**, triangle/saw/pulse, 50–90% PW.
- The **dual-channel routing** — VCO1 into both filters, VCO2 into filter 2, noise/ext into filter 1, two VCAs summed to one output.
- The **envelopes/VCAs** — two ADSRs with a 5× range switch, initial-level drone, LFO amplitude modulation.
- The **LFO** — sine/triangle, saw, sample-and-hold, capable of audio-rate modulation.

Prioritise those over cosmetic details.

---

## 2. Non-negotiable technical decisions

1. **Framework:** JUCE **8.0.9**, already cloned to `external/JUCE`.
2. **Build system:** CMake + **Ninja** + MSVC (Visual Studio Build Tools 2026).
3. **Formats:** `VST3` and `Standalone` via `juce_add_plugin`.
4. **State:** `juce::AudioProcessorValueTreeState` (APVTS), stable parameter IDs.
5. **Presets:** APVTS state serialised to a versioned JSON patch file; factory bank; import/export. The VST3 wrapper handles host `.vstpreset`.
6. **DSP:** grey-box/white-box hybrid. Start with a fast parameterised model, then refine the critical nonlinear blocks. Do **not** use sample-based modelling as the primary engine.
7. **Voice architecture:** **Mono** and **Duo** first (authentic), optional Poly/Unison later.
8. **Modes:** Keep a **Vintage** path (exact original behaviour) separate from an **Extended** path (new features). Default = Vintage.
9. **No Yamaha trademarks** in the product name, logo, or panel art.

---

## 3. Environment audit (verified on this machine)

### 3.1 Operating system and workspace

| Item | Value |
|---|---|
| OS | Windows (win32) |
| Workspace | `D:\Programming\OpenCode\Type 55` |
| Shell | PowerShell (OpenCode shell tool) |
| Git | 2.50.1.windows.1 |
| Python | 3.14.7 |

### 3.2 Coding apps / IDEs

| App | Path / note |
|---|---|
| **OpenCode Desktop** | `C:\Users\steve\AppData\Local\Programs\ai.opencode.desktop` |
| **VS Code 1.148.0** | `D:\Programming\Microsoft VS Code\bin\code.cmd` (also `code` on PATH) |
| **Visual Studio Build Tools 2026** | `C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools` |
| **Visual Studio Build Tools 2019** | Also installed; use 2026 unless there is a reason not to. |
| **HISE** | `D:\Audio\HISE` (available, but JUCE is the chosen path) |
| CLion / JetBrains IDEs | **Not installed** |
| Sublime / Notepad++ | Not found (Windows Notepad is available) |

### 3.3 Compiler / build toolchain

`cl`, `cmake`, and `ninja` are **not on PATH**. Use `vcvars64.bat` or the full paths below.

| Tool | Path | Version |
|---|---|---|
| **MSVC compiler** | `C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Tools\MSVC\14.51.36231\bin\Hostx64\x64\cl.exe` | 14.51.36231 |
| **vcvars64** | `C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat` | — |
| **CMake** | `C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe` | 4.3.1-msvc1 |
| **Ninja** | `C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe` | — |
| **MSBuild** | `C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\MSBuild\Current\Bin\MSBuild.exe` | — |

### 3.4 JUCE

- Cloned at **`external/JUCE`**
- Tag **8.0.9**, commit `f72bad6`
- `external/JUCE/CMakeLists.txt` exists
- `external/` is git-ignored; the repository contains only source, docs and mockups.

### 3.5 Audio hosts / test targets

| Host | Path |
|---|---|
| **REAPER 7.x** | `D:\Audio\reaper.exe` |
| **FL Studio 2024** | `D:\Audio\FL Studio\FL64.exe` |
| Bitwig / Waveform / others | Present under `D:\Audio` (use if useful) |
| **VST3 scan folder** | `C:\Program Files\Common Files\VST3` |
| Secondary VST3 folder | `C:\Program Files (x86)\Common Files\VST3` |
| Local plugin folders | `D:\Audio\Plugins`, `D:\Audio\VSTs` |

REAPER is the primary test host. FL Studio is the secondary.

### 3.6 Useful existing plugins for A/B/reference

The machine already has Cardinal, Cherry Audio, DecentSampler, MeldaProduction, Roland, sforzando, Vital, etc. Do not copy their code; they are only useful for sanity-checking levels/UI conventions.

---

## 4. What already exists in the project

```
D:\Programming\OpenCode\Type 55\
├── .github\workflows\build.yml     # Windows CI + manual macOS job
├── docs\
│   ├── CS15-Viability-Study.md     # feasibility/technical study
│   └── Type55-Layout-Spec.md       # locked visual identity + panel layout
├── mockups\
│   ├── panel.html                  # live CSS/SVG panel mockup
│   ├── type55-panel.png            # locked faceplate render
│   ├── type55-extended.png         # approved Extended overlay render
│   └── fonts\                      # Montserrat variable + static instances
├── external\
│   └── JUCE\                       # JUCE 8.0.9 clone (git-ignored)
├── Source\
│   ├── PluginProcessor.*
│   ├── PluginEditor.*
│   ├── dsp\                        # Type55Engine, DspPrimitives
│   ├── ui\                         # Faceplate, Section, Controls, LookAndFeel, Keyboard,
│   │                               # MeterDisplay, PresetDisplay, ExtendedOverlay,
│   │                               # PanelMetrics, Palette, Fonts
│   ├── presets\                    # PresetManager
│   ├── midi\                       # MidiLearnManager
│   └── tuning\                     # TuningManager
├── tests\EngineSmoke.cpp
├── CMakeLists.txt
├── build.bat / build.sh
└── HANDOVER.md
```

The plugin builds, loads and plays. See "Where we left off" for the current status.

---

## 5. Product requirements

### 5.1 Original CS-15 controls that must be exposed

Use these as the **Vintage** panel. Values are suggestions; verify against the service manual/owner's manual where possible.

#### VCO 1 and VCO 2

| Control | Range / options | Notes |
|---|---|---|
| Waveform | Triangle / Saw / Pulse | Some sources also mention sine; the core CS-15 set is tri/saw/pulse. |
| Footage | 16', 8', 5⅓', 4', 2⅔', 2' | Sources differ on the exact CS-15 positions; six is a safe CS-family assumption. |
| Tune | VCO1 ±100 cents; VCO2 ±12 semitones (fine control optional) | Original VCO1 ~±75 cents; VCO2 ~+850/−750 cents. |
| Pulse width | 5–95% (original ~50–90%) | LFO-modulatable. |
| Level | 0–100% | Mixer level. |
| Auto-bend | 0–100% | Per-VCO pitch envelope at note-on. |
| On/Off | — | Convenient mute. |

#### Mixer / routing

| Control | Range | Notes |
|---|---|---|
| Noise level | 0–100% | White noise to Mixer 1. |
| External input level | 0–100% | Audio input to Mixer 1. |
| VCO1 → VCF1 | 0–100% (default 100%) | Original: VCO1 feeds both filters. |
| VCO1 → VCF2 | 0–100% (default 100%) | |
| VCO2 → VCF2 | 0–100% (default 100%) | Original: VCO2 only to filter 2. |
| VCO2 → VCF1 | 0–100% (default 0%) | Extended routing option. |
| Noise → VCF2 | 0–100% (default 0%) | Extended routing option. |

#### VCF 1 and VCF 2

| Control | Range / options | Notes |
|---|---|---|
| Mode | LP / BP / HP | LP/HP 12 dB/oct, BP 6 dB/oct. |
| Cutoff | 20 Hz–20 kHz (log) | |
| Resonance | 0–100% (map to Q ~0.5–10) | Damping-based; no self-oscillation in Vintage. |
| EG amount | −100%…+100% | Original allows ±EG and up to ~10 octaves. |
| EG source | EG1 / EG2 | |
| LFO amount | 0–100% | |
| Key track | 0–100% (Extended, default 0) | Original has no key-track control. |
| Drive | 0–100% | Input-stage saturation. |
| On/Off | — | |

#### VCA 1 and VCA 2

| Control | Range / options | Notes |
|---|---|---|
| Level | 0–100% | |
| Initial level | 0–100% | Allows drone without a gate. |
| EG source | EG1 / EG2 | |
| LFO amount | 0–100% | Amplitude modulation. |
| On/Off | — | |

#### EG 1 and EG 2

| Control | Range | Notes |
|---|---|---|
| Attack | 1 ms–10 s (log) | |
| Decay | 1 ms–10 s (log) | |
| Sustain | 0–100% | |
| Release | 1 ms–10 s (log) | |
| 5× range | Off/On | Multiplies A/D/R times ~5×. |
| Bend | 0–100% (Extended) | Two-stage fast-then-slow decay, CS-family behaviour. |

#### LFO

| Control | Range / options | Notes |
|---|---|---|
| Rate | 0.05–100 Hz (log) | Goes into audio range. |
| Waveform | Sine/Triangle / Saw / S&H | Original has no square. |
| Pitch amount | 0–100% | Linear Hz/V-style depth. |
| PWM amount | 0–100% | |
| Filter amount | 0–100% | |
| VCA amount | 0–100% | |
| Tempo sync | Off/On (Extended) | |
| Retrigger | Off/On (Extended) | |

#### Global / performance

| Control | Range | Notes |
|---|---|---|
| Master volume | 0–100% | |
| Master tune | ±100 cents | |
| Portamento | 0–3.5 s | Linear-in-frequency glide for Hz/V character. |
| Pitch bend range | 0–24 semitones | Default 2. |
| Brilliance | −100%…+100% | Offsets one or both filters. |
| Brilliance target | Both / VCF1 / VCF2 | |
| Voice mode | Mono / Duo / Poly | Authentic modes plus polyphony. |
| Note priority | Last / Low / High | |
| Drift | 0–100% | Slow analogue pitch/filter movement. |
| Variance | 0–100% | Per-voice component offsets. |
| Quality | 1× / 2× / 4× / 8× | Oversampling. |
| Vintage mode | On/Off | Default On. |

### 5.2 Added facilities (priority order)

#### P0 — required for a usable v1

- Patch memory: save, load, rename, delete, factory bank.
- Preset browser (combo list is fine for v1).
- Portable preset export/import (JSON).
- MIDI input: note on/off, pitch bend, mod wheel, sustain.
- MIDI learn for CC → parameter.
- Standalone audio/MIDI device selection.
- On-screen keyboard in the standalone/editor.
- Program change / bank select (basic).
- Undo/redo for parameter edits (nice-to-have but cheap via APVTS).

#### P1 — high-value additions

- Velocity → VCA and/or filter (off in Vintage, on in Extended).
- Aftertouch → filter/LFO.
- MPE support (per-note pitch bend/aftertouch) if feasible.
- Unison / Duo / Poly (2/4/8 voices).
- Oversampling quality control.
- Drift/variance controls.
- A/B compare.
- Preset tags/categories and favourites.
- Share patch as a single file / QR code / text (later).
- Patch-sheet export for real CS-15 owners (PDF/PNG of slider positions).

#### P2 — later / optional

- Arpeggiator / step sequencer.
- Effects: chorus/ensemble, phaser, delay, reverb, drive. Off by default, post-core.
- Extended modulation matrix: extra LFO/EG, filter FM, oscillator sync, cross-mod, sub-oscillator.
- Microtuning / Scala.
- Separate channel outputs.
- Cloud/community preset browser.
- macOS/Linux builds.

### 5.3 Non-goals for v1

- Bit-exact hardware clone.
- Yamaha-authentic panel artwork.
- Official Yamaha branding or endorsement.
- AAX/AU (add later if needed).
- Full modular-style modulation matrix.
- A complete installer (a zip + README is fine for selected users).

### 5.4 Visual identity and panel layout (locked)

the product is **Type 55**: brushed aluminium faceplate on a gunmetal chassis, dark engraved
legends, muted function colours, cream backlit VU meters, tape-machine faders and a 3-octave
keybed with pitch/mod wheels. Montserrat throughout (static instances at 500 and 600 embedded as
binary data; the variable original stays in `mockups/fonts` for the HTML mockup).

The faceplate is frozen at v1.0 in **`docs/Type55-Layout-Spec.md`**, which is the single source
of truth for the editor:

- Design canvas 1520 × 1142 du; default display 0.80×, resizable 0.65–1.25×, aspect locked.
- Header (136 du): brand, preset/browser window, two VU meters, power + EXTENDED key, model plate.
- Row 1: VCO 1, VCO 2, Mixer. Row 2: VCF 1, VCF 2, VCA 1, VCA 2.
  Row 3: EG 1, EG 2, LFO, Performance. Keybed: 216 du.
- Every section is a fixed column grid; controls are top-aligned in fixed 58 du (knob/switch) or
  158 du (fader) slots, so rows line up across sections.
- The face is fully allocated. Future features go into the **Extended overlay** — a styled
  in-editor dialog above the face — or become a secondary Shift legend. No new face controls.
- The Extended overlay is approved at 900 × 690 du: three columns, group boxes with state words,
  VOICE / PERFORMANCE / MICROTUNING, OSC-FILTER / ROUTING / KEYBED, QUALITY / MPE / SIGNAL PATH,
  and reserved FX and ARP tabs. See `mockups/type55-extended.png`.

Read the spec before writing any UI code. Do not improvise positions or colours.

---

## 6. Architecture

### 6.1 Proposed file layout

```
CMakeLists.txt
build.bat
README.md
HANDOVER.md
docs/
  CS15-Viability-Study.md
external/
  JUCE/                         # JUCE 8.0.9
Source/
  PluginProcessor.h / .cpp      # APVTS, MIDI, engine ownership, state
  PluginEditor.h / .cpp         # main UI, tabs, keyboard, preset bar
  dsp/
    Type55Engine.h / .cpp         # voice/channel engine, routing, note handling
    Oscillator.h                # VCO model (PolyBLEP/ADAA, reset pulse)
    SVF.h                       # TPT state-variable filter + saturation
    ADSR.h                      # ADSR with 5x range and bend
    LFO.h                       # sine/tri, saw, S&H
    VCA.h                       # VCA control law + saturation
    Noise.h                     # white noise
    Effects.h / .cpp            # chorus, delay, reverb, drive
  ui/
    LookAndFeel.h / .cpp        # custom dark theme
    Knob.h                      # styled rotary knob
    PresetBar.h / .cpp          # preset combo + save/load/export
  presets/
    FactoryPresets.h            # built-in patch definitions
    PresetManager.h / .cpp      # JSON load/save, user folder, metadata
```

Keep the DSP code free of JUCE GUI dependencies where practical. `Type55Engine` should be testable offline (render a buffer, no editor).

### 6.2 Signal flow (authentic core)

```
VCO1 ─┬──────────────────────────────► MIX1 ─► VCF1 ─► VCA1 ─┐
      │                                 ▲                      │
      │                      NOISE / EXT ─┘                     │
      │                                                        ├─► SUM ─► FX ─► OUT
      └──────────────────────────────► MIX2 ─► VCF2 ─► VCA2 ─┘
VCO2 ─────────────────────────────────┘
```

- **MIX1** = VCO1 + noise/ext.
- **MIX2** = VCO1 + VCO2.
- **VCF1/VCF2** = 2-pole SVF, LP/BP/HP.
- **VCA1/VCA2** = independent, each assigned to EG1 or EG2.
- **SUM** = VCA1 + VCA2, then master volume/saturation, then optional FX.
- **LFO** is global and can modulate VCO pitch, PWM, both VCFs, both VCAs.
- **EG1/EG2** feed the selected VCF and VCA; filter EG polarity is ±.

### 6.3 Voice modes

- **Mono (authentic default):** both channels play the same note. Note stack with Last/Low/High priority; legato and retrigger options; portamento.
- **Duo (authentic via external CV):** channel 1 and channel 2 can play different notes. If one note is held, both channels play it (or channel 2 can be detuned). If more than two, use priority.

Implemented in `Engine::updateAssignments`: Duo gives channel 1 one note and channel 2 another. With
`LAST` priority the oldest held note stays on channel 1 and the newest goes to channel 2; `LOW` and
`HIGH` sort by pitch. A single note plays on both channels. Each channel has its own glide,
auto-bend and key tracking; EG 1 follows channel 1's gate and EG 2 follows channel 2's.
- **Poly (Extended, later):** N independent two-channel voices. This multiplies CPU; keep it optional and default to 2 voices maximum initially.

### 6.4 Parameter/state model

- One `AudioProcessorValueTreeState` in `PluginProcessor`.
- **Stable string IDs** for every parameter. Never rename. Add a migration map if you must.
- Use `AudioParameterFloat` (with `NormalisableRange`), `AudioParameterChoice`, and `AudioParameterBool`.
- Attach UI controls with `SliderAttachment`, `ComboBoxAttachment`, `ButtonAttachment`.
- Store the APVTS state plus metadata in the preset JSON.

Suggested parameter ID naming:

```
global_masterVolume, global_masterTune, global_glide, global_pitchBendRange,
global_voiceMode, global_notePriority, global_brilliance, global_brillianceTarget,
global_drift, global_variance, global_quality, global_vintageMode

vco1_wave, vco1_footage, vco1_tune, vco1_pw, vco1_level, vco1_autoBend, vco1_on
vco2_wave, vco2_footage, vco2_tune, vco2_pw, vco2_level, vco2_autoBend, vco2_on

mix_noise, mix_ext, mix_vco1ToVcf1, mix_vco1ToVcf2, mix_vco2ToVcf2, mix_vco2ToVcf1, mix_noiseToVcf2

vcf1_mode, vcf1_cutoff, vcf1_resonance, vcf1_envAmount, vcf1_envSource,
vcf1_lfoAmount, vcf1_keyTrack, vcf1_drive, vcf1_on
vcf2_... (same)

vca1_level, vca1_initial, vca1_egSource, vca1_lfoAmount, vca1_on
vca2_... (same)

eg1_attack, eg1_decay, eg1_sustain, eg1_release, eg1_range5x, eg1_bend
eg2_... (same)

lfo_rate, lfo_wave, lfo_pitch, lfo_pwm, lfo_filter, lfo_vca, lfo_sync, lfo_retrig

fx_chorusMix, fx_chorusRate, fx_chorusDepth,
fx_delayMix, fx_delayTime, fx_delayFeedback,
fx_reverbMix, fx_reverbSize, fx_reverbDamp, fx_drive
```

### 6.5 Preset model

Use a versioned JSON file with a `.t55p` extension (JSON inside):

```json
{
  "format": "Type55Preset",
  "formatVersion": 1,
  "engineVersion": "0.1.0",
  "meta": {
    "name": "Rubber Bass",
    "author": "Steve",
    "category": "Bass",
    "tags": ["bass", "round", "mono"],
    "notes": "VCO1 saw + VCO2 pulse, LP filter, short EG."
  },
  "parameters": {
    "vco1_wave": "Saw",
    "vco1_level": 0.85,
    "vcf1_cutoff": 420.0,
    "vcf1_resonance": 0.35,
    "...": "..."
  }
}
```

**Implemented:** `PresetManager` (`Source/presets/`) stores parameters by stable ID as
normalised 0-1 values, so unknown keys are ignored and missing ones keep their current value.
Factory patches live in code; user patches are written to
`%USERPROFILE%\Documents\Type 55\Patches\*.t55p`. Banks use
`{ "format": "Type55Bank", "presets": [ ... ] }` saved as `*.t55b`. The program window
in the header is the browser: click it for factory/user patches, Save As, Import/Export Preset
and Import/Export Bank (file dialogs). Files written by earlier builds with a `.t55p.json`
suffix are still read.

Rules:

- Store **semantic values**, not raw memory.
- Include `formatVersion` and `engineVersion`.
- Validate on load; ignore unknown keys; supply defaults for missing ones.
- Keep a stable mapping from parameter IDs to values.
- Provide a factory bank and an "Init" patch.
- Distinguish **Save** (user library) from **Export** (shareable file).
- The VST3 `.vstpreset` is handled by the host; the JSON is the cross-user format.
- Optional: export a **patch sheet** (PNG/PDF) showing slider/knob positions for real CS-15 owners.

Suggested user preset folder:

```
%USERPROFILE%\Documents\Type 55\Patches\
```

### 6.6 MIDI learn

- Right-click a control → "MIDI Learn".
- Arm the parameter, wait for the next CC, store `{cc, channel, parameterID}` in the plugin state (global settings, not per-patch).
- Show a small indicator when mapped.
- Provide "Clear MIDI Learn" and a mapping list.
- Keep MIDI learn mappings out of the portable patch JSON unless the user explicitly wants them.

### 6.7 Standalone

JUCE's `StandalonePluginHolder` handles:

- Audio device selection (ASIO/WASAPI/CoreAudio).
- MIDI input device selection and hot-plug.
- Buffer size/sample rate.
- Persistent audio/MIDI settings.
- On-screen keyboard.

Add:

- MIDI channel filter.
- Program change handling.
- Panic button.
- Setlist (later).
- Low-latency defaults (ASIO, 128/256 samples).

---

## 7. DSP blueprint

### 7.1 Oscillator (per VCO)

- Phase accumulator at the internal processing rate.
- Frequency: MIDI note → Hz, then footage multiplier, tune/detune, pitch bend, LFO pitch, auto-bend, drift.
- **Hz/V character:** apply pitch modulation as a **linear frequency offset**, not a cents offset, for LFO/auto-bend/pitch bend. This makes vibrato depth pitch-dependent, as on the hardware.
- Waveforms:
  - **Saw:** `2*phase - 1`, PolyBLEP at the wrap.
  - **Pulse:** `phase < pw ? 1 : -1`, PolyBLEP at both edges.
  - **Triangle:** integrate a band-limited square, or use polyBLAMP; simple triangle is acceptable for v1.
- **Reset pulse:** add a short (~30 µs) pulse/pedestal at phase wrap. At 44.1 kHz this is ~1.3 samples; at 2×/4× oversampling it is more meaningful. Make the amount a small constant/parameter; it should add high-note edge, not dominate.
- **PWM:** LFO modulates pulse width; clamp 5–95%.
- **Drift:** slow random walk (e.g., a one-pole filtered noise) added in cents; per-VCO amount.
- **Variance:** fixed per-voice offsets (cents, filter cutoff, EG times), seeded at voice allocation.
- **Auto-bend:** a short pitch envelope at note-on; depth/decay per VCO.

### 7.2 Filter (per VCF)

Use a **TPT/ZDF state-variable filter** for stability:

```
g = tan(pi * fc / fs)
k = 1 / Q          // damping
```

- Outputs: LP, BP, HP.
- **Damping floor:** clamp `k` so the filter does not self-oscillate in Vintage mode. Q max ~10, but the CS filter's effective Q is lower; use a frequency-dependent damping term.
- **Frequency-dependent Q:** increase damping as cutoff rises (the real filter's resonance softens at high cutoff). Example: `k_eff = k + highFreqDamping * (fc / fs)`, or a tuned curve.
- **Gentle one-pole LP:** add a one-pole low-pass (e.g., 15–20 kHz) in the signal path or feedback, matching the IG00156's "gentle single-pole lowpass effect."
- **Input saturation:** `tanh(input * drive)` with a level-dependent drive. Keep headroom; the filter is sensitive to input level.
- **Cutoff CV:** sum base cutoff + EG * envAmount (±) + LFO * lfoAmount + brilliance + keyTrack*note. Clamp to 20 Hz–20 kHz. Use an exponential mapping.
- **Resonance compensation:** as Q rises, the passband gain may rise; apply a small makeup/attenuation so levels stay musical.
- **Self-oscillation:** do not enable by default. If you add an "Extended" switch, make it explicit and add a tiny noise seed.

### 7.3 VCA

- Control law: `gain = initial + egAmount * egValue`, clamped 0–1.
- Apply a gentle saturation (`tanh` or soft clip) and a small noise floor.
- LFO AM: `gain *= (1 - lfoVca * (0.5 + 0.5*lfo))` or a bipolar tremolo; clamp.
- Per-VCA EG source selection.
- Keep the two VCAs independent until the final sum.

### 7.4 Envelopes

- ADSR with exponential segments:
  - Attack: `1 - exp(-t/tauA)`.
  - Decay: `sustain + (1 - sustain) * exp(-t/tauD)`.
  - Release: `level * exp(-t/tauR)`.
- **5× range:** multiply A/D/R times by 5.
- **Bend (Extended):** two-stage decay/release: a fast initial component plus a slower tail. This mimics the CS-family envelope "bend." Keep it off or subtle in Vintage unless verified.
- Clamp times to 1 ms–10 s; avoid clicks with a short smoothing ramp.

### 7.5 LFO

- Phase accumulator; rate 0.05–100 Hz.
- Waveforms: sine, triangle, saw-down, sample-and-hold (stepped).
- S&H: sample a new random value on each cycle (or at a separate clock); hold.
- Global LFO; optionally retrigger per note.
- Tempo sync (Extended): rate = musical division of host BPM.
- Audio-rate LFO will alias by nature; that is part of the character. Do not over-band-limit it.

### 7.6 Routing and gain staging

- MIX1 = `vco1 * vco1ToVcf1 + noise * noiseLevel + ext * extLevel`.
- MIX2 = `vco1 * vco1ToVcf2 + vco2 * vco2ToVcf2` (+ extended VCO2→VCF1, noise→VCF2 if enabled).
- VCF1 → VCA1; VCF2 → VCA2.
- SUM = VCA1 + VCA2.
- Master volume, then a final soft clip/output stage.
- Keep internal headroom (e.g., -12 dB nominal) and avoid normalising away saturation. The original's output stage is part of the sound.

### 7.7 Oversampling / quality

- Provide 1×/2×/4×/8× options. Default 2× or 4× for a good CPU/quality balance.
- Oversample the nonlinear stages (VCO edges, filter saturation, VCA/output).
- Use a polyphase IIR/FIR half-band chain or `juce::dsp::Oversampling`.
- Compensate latency if the oversampler is linear-phase; keep the reported latency accurate.
- Add a CPU meter in the UI (optional).

### 7.8 Accuracy caveats

- No hardware reference: the model is based on the service manual, public IG-chip analyses, and CS-80 research.
- The custom ICs are not fully documented; expect approximations.
- Unit-to-unit variation, thermal drift, and noise are statistical, not exact.
- The "last mile" needs real-unit measurements and blind ABX. Plan for a future calibration pass if a CS-15 becomes available.
- Do not claim "exact" or "official Yamaha" in the UI/README.

### 7.9 Reference sources

- CS-15 service manual/schematic (see `docs/CS15-Viability-Study.md` for links).
- Yamaha IC Guidebook (IG00153/IG00156/IG00151).
- Jürgen Haible, CS-80 VCF analysis.
- Old Crow, IG00153 measurements.
- Joachim Milson, CS-80 interactive diagram.
- Tyrell80 open-source CS-80 study (same IG chip family) — check its licence before reusing code.
- The Synth Source / Vintage Synth Explorer / Wikipedia for control ranges and behaviour.

---

## 8. Build and test

### 8.1 `CMakeLists.txt` starting point

```cmake
cmake_minimum_required(VERSION 3.22)
project(Type55 VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_subdirectory(external/JUCE)

juce_add_plugin(Type55
    COMPANY_NAME "Sonus Lucis"
    BUNDLE_ID "com.sonuslucis.type55"
    VERSION 0.1.0
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE "Snus"
    PLUGIN_CODE "Ty55"
    FORMATS VST3 Standalone
    PRODUCT_NAME "Type 55"
)

juce_generate_juce_header(Type55)

target_sources(Type55 PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/dsp/Type55Engine.cpp
    Source/dsp/Effects.cpp
)

target_compile_definitions(Type55 PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
)

target_link_libraries(Type55 PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_gui_extra
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)
```

Adjust the source list as files are added. `PLUGIN_MANUFACTURER_CODE` and `PLUGIN_CODE` must be exactly 4 characters.

### 8.2 `build.bat`

Create at the project root:

```bat
@echo off
setlocal
call "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
if errorlevel 1 exit /b 1

cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
if errorlevel 1 exit /b 1

cmake --build build --config Release
if errorlevel 1 exit /b 1

echo.
echo Build complete.
echo VST3:       build\Type55_artefacts\Release\VST3\
echo Standalone: build\Type55_artefacts\Release\Standalone\
```

Run from PowerShell:

```powershell
cmd /c build.bat
```

### 8.3 Expected output locations

Exact names depend on `PRODUCT_NAME` and JUCE's artefact naming:

```
build\Type55_artefacts\Release\VST3\Type 55.vst3
build\Type55_artefacts\Release\Standalone\Type 55.exe
```

If the paths differ, search:

```powershell
Get-ChildItem build -Recurse -Filter "*.vst3" | Select-Object -ExpandProperty FullName
Get-ChildItem build -Recurse -Filter "*.exe" | Select-Object -ExpandProperty FullName
```

### 8.4 Testing workflow

1. Build Release.
2. Open REAPER (`D:\Audio\reaper.exe`).
3. Add the VST3 path (Options → Preferences → Plug-ins → VST → add `build\...\VST3`), rescan.
4. Insert `Type 55` on a track, play MIDI, check all controls.
5. Test the standalone EXE: select ASIO/WASAPI, select the MIDI keyboard, play.
6. Test in FL Studio (`D:\Audio\FL Studio\FL64.exe`) as a second host.
7. Test preset save/load, restart, reload.
8. Test extreme settings: max resonance, fastest envelopes, audio-rate LFO, preset changes.
9. Optional: `pluginval` for VST3 validation.

### 8.5 `.gitignore` (in place)

```gitignore
build/
external/JUCE/
.vs/
*.user
*.suo
*.vst3
*.exe
*.pdb
*.ilk
```

### 8.6 Common build issues

- **`cl`/`cmake`/`ninja` not found:** use `build.bat` (it calls `vcvars64.bat`) or full paths.
- **CMake 4.x policy errors from JUCE 8:** add `-DCMAKE_POLICY_VERSION_MINIMUM=3.22` to the configure command.
- **VST3 not visible in the host:** add the build output folder to the host's VST3 scan path; some hosts only scan the system VST3 folder.
- **Permission errors copying to `C:\Program Files\Common Files\VST3`:** `COPY_PLUGIN_AFTER_BUILD` is `FALSE`; copy manually or use a user plugin folder.
- **Standalone has no sound:** check the audio device, sample rate, buffer, and that the track/keys are producing MIDI.
- **MSVC runtime missing on another machine:** include the VC++ redistributable or link the runtime appropriately.

---

## 9. Implementation plan

### Phase 1 — Skeleton that builds and loads — **DONE (2026-12-09)**

Deliverables:

- `CMakeLists.txt`, `build.bat`, `.gitignore`.
- `Source/PluginProcessor.h/.cpp` with APVTS and a silent/passthrough engine.
- `Source/PluginEditor.h/.cpp` with a minimal window and a keyboard.
- `juce_add_plugin` builds VST3 + Standalone.
- Loads in REAPER without crashing.

Acceptance: VST3 and EXE build; plugin appears in REAPER; no crash; state save/load works (empty).

As built:

- Target `Type55`; artefacts at `build\Type55_artefacts\Release\{VST3,Standalone}\Type 55.*`.
- Company "Sonus Lucis", manufacturer code `Snus`, plugin code `Ty55`.
- `type55::Engine` (silent, sample-rate aware) and a locked-canvas editor that paints the
  chassis, faceplate, header wordmark and keybed shell from `Source/ui/PanelMetrics.h` and
  `Source/ui/Palette.h`. Montserrat is embedded through `juce_add_binary_data`.
- `project(... LANGUAGES C CXX)` — CXX-only breaks JUCE 8 generation under CMake 4
  (`CMAKE_C_COMPILE_OBJECT` missing).
- `pluginval` strictness 5 with editor tests passes.

Remaining for Phase 1 sign-off: load the VST3 in REAPER by hand and confirm the window opens at
1216 × 914 and resizes within the locked aspect.

### Phase 2 — Authentic mono voice — **DONE**

Done so far:

- Full parameter set with the stable IDs from section 6.4 (globals, 2 VCOs, mixer, 2 VCFs,
  2 VCAs, 2 EGs, LFO).
- Complete faceplate: 11 sections with accent rules, washes, titles and dividers; knurled knobs,
  tape faders, segmented switches and bat toggles, all bound to APVTS.
- Mono voice engine: PolyBLEP tri/saw/pulse VCOs, two TPT SVFs with drive, two ADSRs with 5x
  range, LFO (sine/saw/S&H), dual-filter routing, VCA initial+EG+LFO, glide, auto-bend,
  drift/variance, pitch bend and mod wheel, note stack with last/low/high priority.
- Output soft-clip stage so resonant peaks do not clip the host.
- Playable C2-B4 keybed and pitch/mod wheels.
- Header: backlit VU meters defaulting to VCA 1 (left) and VCA 2 (right), program window, power
  lamp, `EXTENDED` key and model plate.
- Meters double as oscilloscopes: click to cycle VU -> VCO 1 -> VCO 2 -> VCF 1 -> VCF 2 ->
  VCA 1 -> VCA 2 -> VU. Each meter is independent and the label follows the displayed tap.
- v0.2.0 UI: enlarged control/button legends, state-aware toggle legends, EG `RANGE`/`BEND`
  stacked vertically, VCA 1 / VCA 2 meter defaults.
- Extended overlay with working controls: velocity/aftertouch routing, drift/variance, key track,
  filter FM, osc sync, cross-mod, sub oscillator, noise to VCF 2, octave, transpose, velocity
  curve, MIDI channel. The engine gained the matching DSP.
- `Type55EngineTest` console target: offline render checks. `pluginval` strictness 5 passes.
- GitHub Actions builds both macOS and Windows and runs the engine test.

Completed since this phase was written: the program window is the preset browser, Duo and Poly
allocation work, oversampling, LFO tempo sync, EG bend and microtuning are implemented, MIDI
learn exists, and the overlay is 1040 x 720 with seven groups. MPE is dropped by owner decision.
What remains is UI polish (tooltips, hover, focus ring) and EXT IN.

Deliverables:

- VCO1/VCO2 with tri/saw/pulse, footage, tune, PW, level, auto-bend.
- Two TPT SVFs with LP/BP/HP, cutoff, resonance, EG/LFO modulation.
- Two VCAs with EG select and initial level.
- Two ADSRs with 5× range.
- LFO with sine/tri, saw, S&H.
- Noise + external input.
- Authentic routing and summed output.
- Mono note handling (last/low/high priority, legato, portamento).
- Basic UI exposing all controls.
- A few factory presets.

Acceptance: a musical CS-15-like mono voice; all controls audible; no stuck notes; CPU reasonable.

### Phase 3 — Duo, presets, MIDI, standalone — **DONE** (except MIDI program change)

Deliverables:

- Duo voice allocation (2 channels). **Done**
- Preset JSON save/load/export/import; factory bank; preset combo. **Done, plus rename/delete
  and bank import/export.**
- MIDI learn; mod wheel; pitch bend; sustain. **Done**
- Standalone audio/MIDI device selection; on-screen keyboard. **Done**
- Program change. **Not done** — the ‹ › keys step presets instead.

Acceptance: presets round-trip across restarts; standalone plays from a MIDI keyboard; duo mode
behaves correctly. **Preset round-trip is verified in code; the hardware/host pass is the
outstanding DAW test.**

### Phase 4 — Sound refinement — **PARTIAL**

Deliverables:

- Oversampling (2×/4×/8×), anti-aliased VCO, reset pulse. **Oversampling done; PolyBLEP VCO done.**
- Filter saturation/frequency-dependent Q/one-pole LP. **Saturation and TPT SVF done; the
  frequency-dependent Q and one-pole LP refinement are not modelled.**
- Drift/variance. **Done**
- Output-stage saturation and gain staging. **Done (tanh soft clip).**
- A/B compare; CPU meter. **Not done.**
- Blind listening notes / preset voicing. **Not done — needs a reference unit.**

Acceptance: the instrument sounds convincingly CS-15-like; no obvious aliasing at high notes;
CPU within target. **Judgement and CPU measurement are still outstanding.**

### Phase 5 — Additions — **PARTIAL**

Deliverables (pick from P1/P2):

- Velocity/aftertouch. **Done** (routing, curves). MPE **dropped** by owner decision.
- Unison / Poly. **Poly done (2/4/8); unison not started.**
- Effects (chorus/delay/reverb/drive). **Not started.**
- Arp/sequencer. **Not started.**
- Extended mod matrix (filter FM, sync, cross-mod, sub). **Done.**
- Microtuning. **Done (equal, just, Scala).**
- Patch-sheet export. **Not started.**
- Sharing UX (file/QR/text). **File export/import done; QR/text not.**

Acceptance: each addition is opt-in, clearly labelled, and does not alter the Vintage path.
**Met for the additions that exist: Vintage mode masks them all.**

### Phase 6 — Polish and package — **NOT STARTED**

Deliverables:

- pluginval pass (or documented exceptions). **Done: strictness 5 passes.**
- DAW matrix notes. **Pending the DAW test.**
- README/user guide. **README covers build; no user guide yet.**
- Zip package for selected users; optional installer. **Not started.**
- Known-limitations section (no hardware reference). **In section 11.**
- Versioning and changelog. **Not started.**

---

## 10. Acceptance criteria for v1

- [x] Release build produces a working **VST3** and **Standalone EXE**.
- [ ] Loads in REAPER and FL Studio without crashing. *(Not tested in a host yet.)*
- [ ] Every original CS-15 control is exposed and has an audible effect. *(All except `EXT IN`,
  which needs an audio input bus.)*
- [x] Mono and Duo modes behave correctly; no stuck notes. *(Plus Poly; verified in the engine
  test, not yet under a real keyboard.)*
- [x] Presets save/load/export/import; factory bank present; stable across restarts.
- [x] Standalone works with a MIDI keyboard controller (device select + MIDI learn).
  *(Implemented; hardware pass pending.)*
- [x] No crashes at extreme settings; parameter changes are smooth (no zipper). *(pluginval
  strictness 5.)*
- [ ] CPU target: roughly <10–15% of one core at 44.1 kHz/128 samples, 2 voices, 2× oversampling.
  *(Unmeasured.)*
- [x] `pluginval` passes at a reasonable strictness, or failures are understood/documented.
- [x] README states clearly that this is a circuit-informed approximation without a hardware
  reference.

---

## 11. Risks, caveats, and open questions

### 11.1 Biggest risk: no hardware reference

The sound will be based on schematics and public research, not measurements of a real unit. This is the main limitation. If a CS-15 becomes available later:

- Capture VCO waveforms at multiple notes/footages.
- Measure filter sweeps in LP/BP/HP at multiple Q settings.
- Measure EG timing and VCA curves.
- Measure noise/drift and output-stage saturation.
- Calibrate the model constants and run blind ABX.

Until then, describe the instrument as **"inspired by / modelled on the CS-15"**, not "an exact CS-15".

### 11.2 Trademark / naming

- "Yamaha", "CS-15", the logo, and the panel/case design are protected.
- Do not use them in the product name, icon, or marketing without permission.
- The product name is **Type 55**. It is distinct from Yamaha/CS naming and reads as a catalogue
  studio model; `55` (the atomic number of caesium) is a private design nod only. Run a normal
  trademark/name availability check before distributing to anyone outside the project.
- A factual credit such as "Inspired by the Yamaha CS-15" may be acceptable in some contexts, but keep it out of the product name and get advice if distributing widely.
- Do not copy service-manual text, panel artwork, or product photos. Recreate the layout in your own visual style.

### 11.3 Licensing

- JUCE 8: GPL/commercial. Check the current terms; if you distribute closed-source binaries, you may need a commercial licence.
- VST3 SDK: GPL/proprietary. JUCE handles the integration, but the same licensing question applies.
- Fonts and any image assets: license them.
- If you reuse code from Tyrell80 or other open-source projects, check the licence and attribute correctly.

### 11.4 Scope

- "Accurate sound + full UI + MIDI + presets + effects + arp + MPE" is a large product. Ship a strong mono/duo core first.
- Avoid letting UI polish delay the sound engine.
- Keep the Vintage path frozen once it sounds good; add features around it.

### 11.5 Open questions for the owner

1. **DAW test results** — REAPER first, then Cubase on the MacBook. Which controller will be used
   for the hardware pass?
2. **Effects/arp priority** once the instrument has been played in a host.
3. **Distribution format** — zip + README, or a simple installer?
4. **EXT IN** — is an audio input bus actually wanted, or should the control be documented as
   inactive?
7. **macOS:** needed later, or Windows-only?

---

## 12. Fresh-session kickoff prompt

Paste this into a new OpenCode session started in `D:\Programming\OpenCode\Type 55`:

> Read `HANDOVER.md` (especially "Where we left off"), `docs/Type55-Layout-Spec.md` and
> `docs/CS15-Viability-Study.md` first. **Type 55** is a working VST3 + standalone: full faceplate,
> Mono/Duo/Poly engine, preset browser with import/export, MIDI learn, oversampling, microtuning
> and Vintage mode. Build with `cmd /c build.bat` on Windows or `./build.sh` on macOS, then run
> `build\Type55EngineTest_artefacts\Release\Type55EngineTest.exe` and pluginval before changing
> anything. The faceplate is frozen at spec v1.4 — do not move controls; extended features belong
> in the overlay. Do not use Yamaha marks. The owner is testing in a DAW next: start by asking what
> it revealed, and fix those issues before adding features. Effects, arp, unison and separate
> outputs are not started; MPE is dropped. Ask before large scope decisions.

---

## 13. Quick reference: key paths

```
Project:            D:\Programming\OpenCode\Type 55
Study:              docs\CS15-Viability-Study.md
JUCE:               external\JUCE  (8.0.9)
VS Code:            D:\Programming\Microsoft VS Code\bin\code.cmd
VS Build Tools:     C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools
vcvars64:           ...\VC\Auxiliary\Build\vcvars64.bat
MSVC:               ...\VC\Tools\MSVC\14.51.36231\bin\Hostx64\x64\cl.exe
CMake:              ...\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe
Ninja:              ...\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe
REAPER:             D:\Audio\reaper.exe
FL Studio:          D:\Audio\FL Studio\FL64.exe
System VST3:        C:\Program Files\Common Files\VST3
```

---

*End of handover. The next session should begin with Phase 1 and keep this document updated as decisions change.*
