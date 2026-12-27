# Type 55 — Visual Identity & Panel Layout Specification

**Product:** Type 55 — two-channel analogue synthesizer (CS-15-inspired, non-Yamaha branding)
**Status:** faceplate **LOCKED v1.4** (2026-12-27) — enlarged control/button legends, state-aware toggle legends, stacked EG RANGE/BEND and VCA 1 / VCA 2 meter defaults; Extended overlay **APPROVED v1** (2026-12-09)
**Reference render:** `mockups/type55-panel.png` (2400 × 1920 PNG; chassis at 1.5× = 2280 × 1713)
**Overlay render:** `mockups/type55-extended.png` (2400 × 1920 PNG, overlay open at 1.5×)
**Reference source:** `mockups/panel.html` (CSS/SVG, Montserrat embedded locally)
**Related:** `HANDOVER.md` §5 (control requirements), §6.4 (parameter IDs)

This document is the single source of truth for the plugin editor. The faceplate is frozen:
once the JUCE editor is built from these numbers, existing controls do not move. Future
features extend the instrument through the Extended dialog, never by re-flowing the face.

---

## 1. Design principles

1. **Late-1970s studio instrument.** Brushed aluminium faceplate, gunmetal chassis, engraved
   dark legends, tape-machine faders, knurled bakelite knobs.
2. **Two materials only.** Warm brushed aluminium for the face; dark gunmetal for the chassis,
   keybed and meter bezels. No wood, no chrome highlights, no glossy plastic.
3. **Colour as function code.** The face is neutral aluminium. Muted sage, teal, blue, slate,
   ochre, terracotta and oxblood identify circuit groups; no colour is decorative.
4. **Fixed canvas.** All coordinates are design units (du). The editor scales uniformly; it
   never re-flows.
5. **Vintage face, extended mind.** The face carries the original CS-family controls plus three
   marked Extended switches. Everything deeper lives in the Extended overlay.
6. **No Yamaha IP.** No Yamaha name, logo, CS-15 designation, panel artwork or product
   silhouette. "Type 55" is the product name.

---

## 2. Canvas and scaling

| Item | Value |
|---|---|
| Design canvas | **1520 × 1142 du** |
| Chassis border (all sides) | 26 du |
| Faceplate | **1468 × 1090 du** |
| Header band | 136 du |
| Control rows | 3 × 246 du |
| Keybed | 216 du |
| Chassis corner radius | 14 du |
| Faceplate corner radius | 7 du |
| Default display scale | **0.80×** (1216 × 914 px) |
| Allowed scale range | 0.65× – 1.25×, aspect locked |
| Authoring scale | 1.00× (1520 × 1142) |

The plugin opens at 0.80× so it fits a 1080p host without covering the transport. The user may
resize between 0.65× and 1.25×; the layout, fonts and strokes scale as one transform, so no
re-flow occurs. At 1.25× the canvas is 1900 × 1428.

JUCE: one `AffineTransform::scale(s)` on the editor's content component; hit-testing is
transformed automatically. Never scale individual fonts independently.

---

## 3. Vertical structure (face-relative)

| Region | y (du) | Height |
|---|---|---|
| Header | 0 | 136 |
| Row 1 — VCO 1, VCO 2, Mixer | 136 | 246 |
| Row 2 — VCF 1, VCF 2, VCA 1, VCA 2 | 382 | 246 |
| Row 3 — EG 1, EG 2, LFO, Performance | 628 | 246 |
| Keybed | 874 | 216 |
| **Total** | | **1090** |

Within every control row:

| Element | Value |
|---|---|
| Accent rule at section top | 3 du |
| Section side padding | 9 du |
| Section header top padding | 14 du |
| Section title line box | ≈16 du (13 px type) |
| Control body top padding | 10 du |
| Knob / switch slot (`ctl-body`) | 58 du |
| Fader slot (`ctl-body`) | 158 du |
| Label top margin | 7 du |
| Single-line label | 12 du |
| Two-line label | 24 du |
| Tier gap (knob rows) | 22 du |

Derived positions for knob rows: first knob centre at **y = row + 68.5**; second tier centre at
**y = row + 167.5** for single-line tiers, **+179.5** where the first tier has a two-line label
(VCO sections).

---

## 4. Horizontal grid

Every row is a fixed-column grid. Widths below are derived from the 1440 fr layout and rounded
to whole design units; the three rows each sum to the face width of 1468.

### Row 1 — y 136–382

| Section | x | Width | Content | Columns | Cell width |
|---|---|---|---|---|---|
| 01 VCO 1 | 0 | 469 | 451 | 3 + 44 du fader column | 133 |
| 02 VCO 2 | 469 | 469 | 451 | 3 + 44 du fader column | 133 |
| 03 MIXER | 938 | 530 | 512 | 6 | 85.3 |

### Row 2 — y 382–628

| Section | x | Width | Content | Columns | Cell width |
|---|---|---|---|---|---|
| 04 VCF 1 | 0 | 438 | 420 | 4 | 105 |
| 05 VCF 2 | 438 | 438 | 420 | 4 | 105 |
| 06 VCA 1 | 876 | 296 | 278 | 2 + 44 du fader column | 113 |
| 07 VCA 2 | 1172 | 296 | 278 | 2 + 44 du fader column | 113 |

### Row 3 — y 628–874

| Section | x | Width | Content | Columns | Cell width |
|---|---|---|---|---|---|
| 08 EG 1 | 0 | 387 | 369 | 6 | 61.5 |
| 09 EG 2 | 387 | 387 | 369 | 6 | 61.5 |
| 10 LFO | 774 | 398 | 380 | 4 | 95 |
| 11 PERFORMANCE | 1172 | 296 | 278 | 3 | 92.7 |

Split sections (VCO, VCA) reserve 44 du on the right for the level fader with an 8 du gap.

Column centres are `section.x + 9 + cell/2 + n·cell`. They are used only by the mockup; the
JUCE implementation lays out whole cells rather than centres.

---

## 5. Section anatomy

```
┌──────────────────────────────────────────┐
│▬▬▬▬▬▬▬ accent rule, 3 du, 58% opacity    │
│  ▍SECTION TITLE                      01  │  14 du top padding
│                                          │
│   [ctl]   [ctl]   [ctl]                  │  10 du body top
│   label   label   label                  │
│                                          │
│   [ctl]   [ctl]   [ctl]                  │  22 du tier gap
│   label   label   label                  │
└──────────────────────────────────────────┘
```

- Section divider: 1 du `--line` with a 1 du white highlight offset one pixel right.
- Header: title left, section number right, baseline-aligned.
- Accent rule runs the full section width.
- Background: vertical wash from the section accent at the top, fading to transparent at 96%.
  Wash values in §6.
- Every control is a column (`ctl`) containing a fixed-height slot (`ctl-body`) and a label.
  The slot is top-aligned inside its row, so all knobs in a row share a centre line regardless
  of label or readout content.

---

## 6. Colour tokens

### 6.1 Materials

| Token | Value | Use |
|---|---|---|
| `chassis` | `#191a1c` | Outer chassis, keybed frame |
| `chassis-black` | `#000000` | Outer edge, deepest shadows |
| `face-1` | `#dad7cf` | Faceplate gradient top |
| `face-2` | `#cbc8bf` | Faceplate gradient middle |
| `face-3` | `#d4d1c8` | Faceplate gradient bottom |
| `face-grain` | white 5.5 % + black 2.2 % | 2 px horizontal brushed grain |
| `face-noise` | 11 % multiply | Fine grain overlay |
| `line` | `#a8a398` | Section dividers, panel rules |
| `ink` | `#26282b` | Wordmark, primary headings |
| `legend` | `#3d3f41` | Control labels |
| `legend-muted` | `#6b6d6f` | Eyebrow, micro-labels |
| `sub` | `#56585b` | Subtitle |
| `title` | `#2f3134` | Section titles |
| `oxblood` | `#7a2c28` | Primary accent, felt strip, Performance |
| `amber` | `#dfa044` | Program readout, power LED |

### 6.2 Section accents and washes

| Sections | Accent | Wash top | Wash mid (58 %) |
|---|---|---|---|
| VCO 1, VCO 2 | `#5d7f6f` sage | `rgba(93,127,111,.20)` | `rgba(93,127,111,.075)` |
| Mixer | `#4f7472` teal | `rgba(79,116,114,.18)` | `rgba(79,116,114,.065)` |
| VCF 1, VCF 2 | `#5f748c` dusty blue | `rgba(95,116,140,.19)` | `rgba(95,116,140,.07)` |
| VCA 1, VCA 2 | `#6b7787` slate | `rgba(107,119,135,.17)` | `rgba(107,119,135,.06)` |
| EG 1, EG 2 | `#96794f` ochre | `rgba(150,121,79,.19)` | `rgba(150,121,79,.07)` |
| LFO | `#94705f` terracotta | `rgba(148,112,95,.18)` | `rgba(148,112,95,.06)` |
| Performance | `#7a2c28` oxblood | `rgba(122,44,40,.16)` | `rgba(122,44,40,.055)` |

Accent rule opacity 58 %. Section number and title marker use the accent at full strength.

### 6.3 Components

| Component | Colours |
|---|---|
| Knob body | `#505356 → #2d2f32 → #1a1b1d` radial |
| Knob rim | `#b3ada0` / `#6d695f` conic |
| Knob pointer | `#e9e4d6` |
| Fader cap | `#ddd7c9 → #bdb7aa → #948e82 → #726d63` |
| Fader track | `#b8b2a5 → #a09a8e → #837e73` |
| Fader slot | `#6f6b62 → #38362f → #1d1e20` |
| Segmented switch | `#e0dbd0 → #c9c4b8`, active `#35373b → #1d1f22` |
| Toggle base | `#aca69a → #8b857a → #655f56` |
| Toggle lever | `#f1ecdf → #c2bcaf → #837d72` |
| Meter bezel | `#1b1c1e` with `#414346` inner stroke |
| Meter face | `#fffdf2 → #f9f1dd → #ecdfc4 → #dccdb0` radial |
| Meter red zone | `#8c332c` |
| Meter ink | `#332f27` |
| Program window | `#1e1f21 → #0f1011` |
| Program text | `#dfa044` |
| Plate text | `#2b2d30`, secondary `#4c4e50` |
| White keys | `#f5f1e4 → #ebe5d5 → #ddd5c3` |
| Black keys | `#3d3f42 → #1b1c1e → #0b0c0d` |
| Keybed felt | `#6e2c27` |
| Keybed shell | `#202124 → #161719` |

---

## 7. Typography

Family: **Montserrat** variable (weight axis 100–900), embedded locally. Used weights: 300, 500,
600. No other family appears in the UI.

| Role | Size (du) | Weight | Tracking | Notes |
|---|---|---|---|---|
| Wordmark "TYPE" | 49 | 500 | .235 em | Uppercase |
| Wordmark "55" | 49 | 300 | — (0.30 em left margin) | Uppercase |
| Eyebrow | 8 | 600 | .36 em | "STUDIO INSTRUMENT · 1978" |
| Subtitle | 8.5 | 500 | .27 em | "TWO-CHANNEL ANALOGUE SYNTHESIZER" |
| Program label | 6.2 | 600 | .22 em | "PROGRAM" |
| Program number | 17 | 500 | .18 em | "A01" |
| Program name | 6.8 | 500 | .16 em | "INIT PATCH" |
| Plate heading | 12 | 600 | .23 em | "TYPE 55" |
| Plate rows | 6.8 | 500 | .11 em | Two columns, right-aligned values |
| Meter channel | 7 | 600 | .18 em | Below meter |
| Meter scale | 6.6 | 600 | 0 | SVG text |
| Section title | 13 | 600 | .17 em | Accent marker 4 × 13 du |
| Section number | 10 | 600 | .10 em | Accent colour |
| Control label | 20 | 600 | .05 em | Single line; state-aware on ON/OFF, SYNC/FREE and RETRIG/OFF toggles |
| Control label (two-line) | 18 | 600 | .02 em | e.g. NOISE / EXT IN, VCO 1 / VCF 1 |
| Segmented button | 12 | 600 | .06 em | Uppercase |
| Utility key | 12 | 600 | .10 em | "EXTENDED", preset step keys, overlay keys |
| Stepper value | 13.5 | 600 | — | Extended dialog steppers |
| Power label | 6.2 | 600 | .18 em | "POWER" |
| Wheel label | 6.5 | 600 | .15 em | "PITCH", "MOD" |
| Key octave mark | 6 | 600 | .08 em | C2, C3, C4 |

Numerals are tabular where the host supports it. All caps for legends.

v1.4 legibility pass: control legends doubled (9/8 → 20/18 du), segmented switch values 7 → 12 du,
utility keys 6.2 → 12 du, and overlay/stepper button text enlarged to 12–14 du. Where a legend or
segment would exceed its cell, the glyphs condense horizontally (minimum 0.72× for legends,
0.55× for segments) rather than shrinking vertically, so the enlarged height is preserved.

---

## 8. Control geometry

| Control | Dimensions (du) | Notes |
|---|---|---|
| Knob column | cell width × 97 | 58 slot + 5 + 24 label; 10 du tier gap |
| Knob wrap | 58 × 58 | 11 tick marks from −135° to +135°, 27° spacing, radius 25 |
| Knob body | 42 × 42 | Knurled ring from 61–100 % radius |
| Knob pointer | 2 × 16 | Cream, rotates −135°…+135° |
| Fader column | cell × 179 | 150 slot + 5 + 48 two-line label |
| Fader wrap | 38 × 150 | Vertical travel scaled to slot |
| Fader track | 16 wide | Recessed metal channel |
| Fader cap | 32 × 17 | Centre index line |
| Fader ticks | 5 pairs | Both sides of the track |
| Segmented switch | auto × 26 | 2–6 positions; active = dark |
| Toggle | 34 × 26 | Bat lever 4 × 16 at ±24° |
| Readout | — | Not used on the face; values live in labels |
| Utility key | 62 × 17 | "EXTENDED" |
| Chassis screw | 7 dia | Four corners |
| Plate screw | 4 dia | Two corners of the model plate |

Control labels never wrap; two-line labels are explicit (arrays), not automatic.

---

## 9. Section and control inventory (frozen)

Cell order is left-to-right, tier 1 then tier 2. `K` = knob, `S` = 3-position switch,
`S2` = 2-position switch, `T` = toggle, `F` = fader, `R` = stepped rotary.

### Row 1

**01 VCO 1** — 3 columns + level fader

| Tier | Col 1 | Col 2 | Col 3 |
|---|---|---|---|
| 1 | WAVE (S: TRI/SAW/PULSE) | FOOTAGE (R: 16′, 8′, 5⅓′, 4′, 2⅔′, 2′) | TUNE (K) |
| 2 | PW (K) | BEND (K) | ON (T) |

Level fader: **LEVEL** (F). Footage prints its value on the label's second line.

**02 VCO 2** — identical structure, independent values.

**03 MIXER** — six equal fader columns

`NOISE`, `EXT IN`, `VCO 1 → VCF 1`, `VCO 1 → VCF 2`, `VCO 2 → VCF 2`, `VCO 2 → VCF 1`
(two-line labels where shown).

### Row 2

**04 VCF 1** — 4 columns × 2 tiers

| Tier | Col 1 | Col 2 | Col 3 | Col 4 |
|---|---|---|---|---|
| 1 | MODE (S: LP/BP/HP) | CUTOFF (K) | RESONANCE (K) | DRIVE (K) |
| 2 | EG AMT (K) | LFO AMT (K) | EG SRC (S2: EG 1/EG 2) | ON (T) |

**05 VCF 2** — identical structure.

**06 VCA 1** — 2 columns + level fader

| Tier | Col 1 | Col 2 |
|---|---|---|
| 1 | INITIAL (K) | EG SRC (S2) |
| 2 | LFO (K) | ON (T) |

Level fader: **LEVEL** (F).

**07 VCA 2** — identical structure.

### Row 3

**08 EG 1** — four fader columns plus a centred stacked pair

`A`, `D`, `S`, `R` (F) in cols 1–4; `RANGE` (S2: ×1/×5) in tier 1 above `BEND` (K) in tier 2,
centred as a pair across the remaining right-hand space with one legend under each control.

**09 EG 2** — identical structure.

**10 LFO** — 4 columns × 2 tiers

| Tier | Col 1 | Col 2 | Col 3 | Col 4 |
|---|---|---|---|---|
| 1 | RATE (K) | WAVE (S: SINE/SAW/S&H) | SYNC (T, Ext) | RETRIG (T, Ext) |
| 2 | PITCH (K) | PWM (K) | FILTER (K) | VCA (K) |

**11 PERFORMANCE** — 3 columns × 2 tiers

| Tier | Col 1 | Col 2 | Col 3 |
|---|---|---|---|
| 1 | MASTER (K) | TUNE (K) | GLIDE (K) |
| 2 | BRILLIANCE (K) | VOICE (S: MONO/DUO/POLY) | TARGET (S: BOTH/VCF1/VCF2, Ext) |

### Parameter IDs

Follow `HANDOVER.md` §6.4. The three face-mounted Extended controls use the existing IDs:

```
lfo_sync, lfo_retrig, global_brillianceTarget
```

Newly exposed vintage controls use the already-suggested IDs:

```
vcf1_envSource, vcf1_on, vcf2_envSource, vcf2_on
```

**The face is fully allocated.** There are no empty cells left. Future face-level parameters may
only appear as secondary legends on an existing control (Shift), never as new knobs or faders.

---

## 10. Header

Height 136 du; horizontal padding 30 du; fixed-width zones distributed with `space-between`
(resulting gaps ≈ 22 du).

| Zone | x | Width | Contents |
|---|---|---|---|
| Brand | 30 | 400 | Eyebrow, TYPE 55 wordmark, subtitle |
| Program / browser | 452 | 190 | "PROGRAM" label, dark window `A01 / INIT PATCH`; becomes the preset browser. Two 24 × 18 step keys (‹ ›) sit beneath it at x 520 / 550, y 92 |
| Meters | 664 | 430 | Two 206 × 88 VU meters, 18 du gap, source labels below; default VCA 1 (left) and VCA 2 (right) |
| Utility | 1117 | 64 | POWER lamp + label, `EXTENDED` key (62 × 17) |
| Model plate | 1203 | 235 | TYPE 55, ANALOGUE SYNTHESIZER / MODEL 55, SERIAL No. 0055 / 50-60 Hz, STUDIO INSTRUMENT / 30 W |

- Header bottom rule: 1 du `line` + 1 du white highlight.
- The `EXTENDED` key opens the Extended overlay (§13).
- The program window is the only header element that changes with presets.
- The plate is static. Serial text is fixed at `0055`.
- Chassis screws sit at the four face corners (7 du), clear of the keybed.

---

## 11. VU meters

Implemented as inline SVG in the mockup; in JUCE these are a custom `Component` drawing the same
geometry.

| Item | Value |
|---|---|
| Widget | 206 × 88 du + 12 du channel label |
| Bezel | 204 × 86 at (1, 1), radius 4, fill `#1b1c1e`, inner stroke `#414346` |
| Face | 196 × 78 at (5, 5), radius 2 |
| Pivot | (103, 140) — **57 du below the face bottom** |
| Scale radius | 118 du |
| Sweep | −41° to +41° from vertical |
| Scale | −20 … +3 VU, ticks at −20, −10, −7, −5, −3, −1, 0, +1, +2, +3 |
| Labelled | −20, −10, −5, 0, +3 |
| Red zone | 0 … +3, 4 du stroke |
| Needle | Pivot to R−4, clipped to the face rectangle; only the visible portion is drawn |
| Face style | Radial cream backlight, edge vignette, diagonal glass sheen |
| Channel label | 7 px below the widget; `CHANNEL 1` / `CHANNEL 2` in VU mode, or the active tap name |
| Default source | Left meter: `VCA 1`; right meter: `VCA 2` (scope mode) |

Ballistics: RMS with ~10 ms attack and ~300 ms release; the needle shows programme level, not
instant peaks. Values −6 and −4 are only display values in the mockup; the plugin drives them
from audio. Clicking a meter cycles its source independently; see §14.

---

## 12. Keybed

| Item | Value |
|---|---|
| Band | 216 du tall, padding 22 du top/bottom, 16 du sides |
| Shell | `#202124 → #161719`, 1 du `#8d887e` top rule |
| Felt strip | 4 du `#6e2c27` at the top of the key area |
| Wheels block | 104 du, two 32 × 144 slots, 24 × 126 wheels, 12 du gap |
| Wheel labels | PITCH, MOD at 6.5 px |
| Key area | flexible, 168 du tall, radius 3 |
| Range | C2–B4 (36 notes, 21 white keys) |
| White key | width = key area / 21 (≈62.5 du at 1×) |
| Black key | 56 % white width, offset −28 % from the boundary |
| Octave marks | C2, C3, C4 at the bottom of the white keys |

On-screen keys use the same press state as the physical keyboard. Octave shift and MIDI channel
live in the Extended dialog.

---

## 13. Extended overlay (dialog, approved v1)

The Extended page is presented **above the main face** as a styled overlay, not an OS child
window. It is transitory: settings apply live, there is no OK/Cancel, and it can be dismissed at
any time. This avoids host focus/window issues while still reading as a separate instrument
panel.

| Item | Value |
|---|---|
| Shell | **1040 × 720 du**, centred over the face at the current scale |
| Scrim | Full-face `rgba(0,0,0,.58)`, click to dismiss |
| Frame | 26 du gunmetal border, brushed aluminium inner face, radius 7, four 7 du corner screws |
| Title band | 54 du: small "TYPE 55", rule, "EXTENDED", 32 × 28 close key |
| Tab strip | 34 du: **EXTENDED**, FX, ARP (FX/ARP reserved, disabled in v1) |
| Body | padding 24 du horizontal, 3 columns of 305 du with 12 du gaps |
| Footer | 42 du: VINTAGE toggle + path status, CLOSE key |
| Behaviour | Draggable by the title band; Esc, close key or scrim dismisses; no modal host dialog |
| Motion | 120 ms fade/scale-in, optional; honour reduced-motion |

The mockup is `mockups/type55-extended.png`, rendered at the same 1.5× scale as the faceplate.
Group bottoms are distributed to a common baseline with `justify-content: space-between`; the
columns therefore share one bottom edge regardless of how many rows each group holds.

### First-tab groups (mockup v1)

| Column | Group | Controls |
|---|---|---|
| 1 | VOICE | Voice mode (Mono/Duo/Poly), Poly voices (2/4/8), Unison (Off/2/3/4), Note priority (Last/Low/High), Bend range |
| 1 | PERFORMANCE | Velocity → VCA, Velocity → VCF, Aftertouch → VCF, Aftertouch → LFO, Drift, Variance |
| 1 | MICROTUNING | Temperament (Equal/Just/Scala), Root note |
| 2 | OSC / FILTER | Key track VCF 1, Key track VCF 2, Filter FM, Osc sync, Cross-mod, Sub level |
| 2 | ROUTING | Noise → VCF 2, External input gain, Separate outputs (reserved) |
| 2 | KEYBED | Octave shift, Transpose, Velocity curve (Lin/Exp/Log) |
| 3 | QUALITY | Oversampling (1/2/4/8×), Vintage path, Tuning (440.0 Hz), MIDI channel, Program change |
| 3 | MPE | MPE enable, Member channels, Pitch range |
| 3 | SIGNAL PATH | Vintage path status lamp; live-apply note; FX/ARP tab note |

Every column carries a right-aligned state word in its group header (`MONO`, `LIVE`, `EQUAL`,
`VCO`, `MIXER`, `C2–B4`, `GLOBAL`, `OFF`, `VINTAGE`). These are display states, not controls.

In the current build the EXTENDED tab implements seven groups: VOICE (note priority, bend range),
PERFORMANCE, MICROTUNING (equal, just, Scala), OSC / FILTER, ROUTING, KEYBED and QUALITY.
Poly/unison, MPE and the signal-path panel are reserved until their DSP exists; they are left out
rather than shown as controls that do nothing.

### Dialog component sizes

The dialog is denser than the face and uses a compact calibration strip rather than full-size
knobs. All components use the same palette and material recipes as §6.3.

| Component | Size (du) | Notes |
|---|---|---|
| Setting row | auto × 34 | Label left, control right, 1 du faint bottom rule |
| Group header | auto × 36 | 3 du accent marker, 13.5 px title, 8 px state word |
| Segmented switch | auto × 22 | 9.5 px buttons, active = dark |
| Toggle | 44 × 29 | 5 × 21 du lever, ±24° |
| Calibration fader | 86 × 22 | Horizontal; 10 × 20 du cap, recessed slot |
| Stepper | 90–104 × 22 | − / value / + |
| Readout | auto × 16 | Engraved well, 8 px value |
| Group note | — | 8 px, `#5b5d5f`, max 2 lines |

Group title 13.5 px / 600; setting label 11 px / 600; footer note 8 px / 600. No knobs are used in
the Extended mockup: continuous amounts are horizontal calibration faders, and discrete choices
are segmented switches or steppers, which keeps the panel scannable.

FX and ARP tabs keep the same shell and are not specified until those features are scheduled.

---

## 14. Interaction and states

| Action | Behaviour |
|---|---|
| Knob drag | Vertical drag; 150 du ≈ full range; Shift = fine (0.2×) |
| Knob double-click | Reset to default |
| Knob right-click | MIDI Learn / automation menu |
| Fader drag | Vertical; Shift = fine; double-click reset |
| Segmented switch | Click a position; clicking the active position does nothing |
| Toggle | Click to flip; 24° lever travel |
| Toggle legend | Follows switch state: `ON` / `OFF` (VCO, VCF, VCA), `SYNC` / `FREE` (LFO SYNC), `RETRIG` / `OFF` (LFO RETRIG) |
| Meter click | Cycle source: VU → VCO 1 → VCO 2 → VCF 1 → VCF 2 → VCA 1 → VCA 2 → VU; defaults are VCA 1 (left) and VCA 2 (right) |
| Hover | Bezel/pointer brighten 6 %; no layout movement |
| Focus | 1 du oxblood focus ring, keyboard-operable |
| Tooltip | Parameter name + formatted value after 600 ms |
| Disabled (Vintage) | 45 % opacity, pointer events off, host automation still present |
| MIDI learn armed | Amber dot beside the control label |

Extended-only face controls (`SYNC`, `RETRIG`, `TARGET`) are **active in Extended mode** and
render **disabled at 45 %** in Vintage mode. They never move.

Vintage mode is the default. While it is on, the engine snapshot neutralises every extended
feature (velocity/aftertouch routing, key track, filter FM, osc sync, cross-mod, sub, noise to
VCF 2, octave/transpose, drift/variance, microtuning), and the overlay dims and disables those
groups. The toggle lives in the overlay footer, so it is always reachable. Voice allocation
(mono/duo/poly) and oversampling are treated as playback and quality settings, not signal-path
changes, and stay available in Vintage.

---

## 15. JUCE implementation mapping

1. **Constants** — `Source/ui/PanelMetrics.h` mirrors §2–§5 and §8 as `constexpr` values.
2. **Editor** — content component at design size; `scale = min(w/1520, h/1142)`; apply one
   `AffineTransform`. Children are placed with `juce::Rectangle<int>` built from the tables.
3. **LookAndFeel** — owns knob, fader, switch, toggle, meter and plate drawing in design units.
   No component hard-codes a colour; all come from a `Palette` header generated from §6.
4. **Fonts** — Montserrat variable TTF embedded via `BinaryData`; helper `typeface(weight, size)`.
5. **Parameters** — APVTS with the stable IDs from `HANDOVER.md` §6.4. IDs are additive only;
   never rename. UI bindings use `SliderAttachment`, `ButtonAttachment`, `ComboBoxAttachment`.
6. **Presets** — versioned JSON; unknown keys ignored; missing keys defaulted. The face layout is
   independent of preset content.
7. **Overlay** — an `ExtendedOverlay` component added last to the editor, with a scrim child and
   `toFront()`. If an OS-level `DialogWindow` is ever preferred, host the same content component;
   no visual change.
8. **Resizing** — window constrained to the 0.65–1.25 scale range and the locked 1520:1142 ratio.
9. **Testing** — screenshot the editor at 1.0× and compare against the faceplate region of
   `mockups/type55-panel.png` (rendered at 1.5×) before adding any new controls.

---

## 16. Change control

The faceplate is **frozen at v1.4**. Revision history:

- **v1.0** - initial locked layout.
- **v1.1** (2026-12-09) - Extended dialog typography and shell enlarged (1040 × 720). The
  faceplate itself was left unchanged.
- **v1.2** (2026-12-10) - the VOICE switch gained a third position, POLY. No other face control
  moved or changed size.
- **v1.3** (2026-12-10) - two 24 × 18 preset-step keys (‹ ›) sit beneath the program window at
  x 520 and 550, y 92. Nothing else moved.
- **v1.4** (2026-12-27) - legibility and monitoring pass: control legends doubled (9/8 → 20/18 du),
  segmented switch values 7 → 12 du, utility keys 6.2 → 12 du, steppers and overlay button text
  enlarged (12–14 du); ON/OFF, SYNC/FREE and RETRIG/OFF toggle legends now reflect switch state;
  EG 1 / EG 2 stack `RANGE` above `BEND` in one centred column; meters default to `VCA 1` (left)
  and `VCA 2` (right). No section rectangles changed.
From this point:

- Existing control positions, sizes, labels and colours do not change.
- New sound features go into the **Extended overlay** (preferred) or become a **secondary
  legend** on an existing control (Shift), printed in 6 px at `#6b6d6f` inside the existing
  label area.
- No new knob, fader, switch or section is added to the face.
- Any exception requires a new v1.x spec revision; the revision is recorded at the top of this file.
- FX and ARP are dialog tabs, not faceplate sections.
- The Vintage signal path is frozen independently: Extended switches must not alter Vintage DSP.

The Extended overlay shell (**1040 × 650**, §13) is frozen alongside the face. Groups may gain or
lose rows inside their column, and FX/ARP tabs are still to be specified, but the shell size,
title band, tab strip, three-column grid, footer and dismissal behaviour do not change.

Dialog typography was enlarged in the first playable build (labels 7.6 → 11 px, titles 10 → 13.5 px,
rows 26 → 34 du) because the original mockup text was too small at 0.80× scale. The faceplate was
not changed.

---

## Appendix A — Section rectangles (du)

| # | Section | x | y | w | h |
|---|---|---|---|---|---|
| 01 | VCO 1 | 0 | 136 | 469 | 246 |
| 02 | VCO 2 | 469 | 136 | 469 | 246 |
| 03 | MIXER | 938 | 136 | 530 | 246 |
| 04 | VCF 1 | 0 | 382 | 438 | 246 |
| 05 | VCF 2 | 438 | 382 | 438 | 246 |
| 06 | VCA 1 | 876 | 382 | 296 | 246 |
| 07 | VCA 2 | 1172 | 382 | 296 | 246 |
| 08 | EG 1 | 0 | 628 | 387 | 246 |
| 09 | EG 2 | 387 | 628 | 387 | 246 |
| 10 | LFO | 774 | 628 | 398 | 246 |
| 11 | PERFORMANCE | 1172 | 628 | 296 | 246 |

## Appendix B — Header zones (du)

| Zone | x | w |
|---|---|---|
| Brand | 30 | 400 |
| Program / browser | 452 | 190 |
| Meters | 664 | 430 |
| Utility | 1117 | 64 |
| Model plate | 1203 | 235 |

## Appendix C — Reference assets

| Asset | Path |
|---|---|
| Live mockup | `mockups/panel.html` |
| Locked face render | `mockups/type55-panel.png` |
| Extended overlay render | `mockups/type55-extended.png` |
| Font | `mockups/fonts/Montserrat.ttf` |
| Control requirements | `HANDOVER.md` §5 |
| Parameter IDs | `HANDOVER.md` §6.4 |
| Feasibility study | `docs/CS15-Viability-Study.md` |
