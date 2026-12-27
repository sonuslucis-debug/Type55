# Changelog

All notable changes to Type 55 are recorded here. Versions correspond to CMake project and
plugin version numbers and to git tags.

## [0.2.0] — 2026-12-27

UI legibility and monitoring release. No parameter IDs or sound-engine behaviour changed.

### Changed

- **Control labels doubled:** knob/fader legends 9/10 → 18/20 du; two-line fader labels 8 → 18 du.
  Long names condense slightly horizontally rather than shrinking vertically.
- **Smaller buttons enlarged:** segmented switch values 7 → 12 du, metal utility keys and preset
  step arrows 6.2–6.9 → 12–16 du, Extended-dialog steppers 8.4–8.6 → 13.5–14 du, overlay button
  and footer text 7.3–8.5 → 12–12.5 du, overlay row labels 11 → 14 du.
- **State-aware toggle legends:** VCO/VCF/VCA toggles show `ON` / `OFF`; LFO SYNC shows
  `SYNC` / `FREE`; LFO RETRIG shows `RETRIG` / `OFF`.
- **EG 1 / EG 2:** `RANGE` (×1/×5 switch) sits above `BEND` (knob) in one centred column, each with
  its own legend.
- **Meter defaults:** left meter now opens on `VCA 1`, right meter on `VCA 2`. Clicking still
  cycles each meter independently through VU → VCO 1 → VCO 2 → VCF 1 → VCF 2 → VCA 1 → VCA 2 → VU.
- Faceplate spec advanced to **v1.4**; `README.md`, `HANDOVER.md` and
  `docs/Type55-Layout-Spec.md` updated.

### Build

- CMake project and plugin version bumped from `0.1.0` to `0.2.0` (VST3/AU bundle versions follow).
- Verified on macOS: `./build.sh`, `Type55EngineTest` (29 checks, all pass), ad-hoc strict
  signature verification, installed VST3/AU loads and plays in Cubase.

## [0.1.0] — 2026-12-10

Initial playable baseline (commit `31ff7da`): full faceplate, keybed, wheels and header;
Mono/Duo/Poly engine; preset browser with import/export; MIDI learn; oversampling; microtuning;
Vintage mode; Extended overlay; VU meters that cycle through per-section oscilloscopes.
