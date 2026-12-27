# Type 55

A personal VST3 + standalone two-channel analogue synthesizer, inspired by the Yamaha CS-15.
Not affiliated with or endorsed by Yamaha. See `HANDOVER.md` §11 for the naming and legal notes.

**Status:** v0.2.0 — playable in Cubase (VST3) with full faceplate, header (VCA-scope meters,
preset browser, EXTENDED key), Extended overlay and Mono/Duo/Poly engine. The faceplate and
Extended overlay are specified in `docs/Type55-Layout-Spec.md`; see `CHANGELOG.md` for releases.

Builds on **Windows** (MSVC) and **macOS** (VST3 + AU + standalone), from the same source.

## Reading order

1. `HANDOVER.md` — project brief, control list, parameter IDs, phase plan.
2. `docs/Type55-Layout-Spec.md` — locked UI specification (the source of truth for the editor).
3. `docs/CS15-Viability-Study.md` — technical and feasibility background.

## References

| Asset | Path |
|---|---|
| Faceplate render | `mockups/type55-panel.png` |
| Extended overlay render | `mockups/type55-extended.png` |
| Live HTML mockup | `mockups/panel.html` |
| UI font | `mockups/fonts/Montserrat.ttf` |

## Building

JUCE is not committed. Clone JUCE **8.0.9** into `external/JUCE` before configuring:

```
git clone --branch 8.0.9 --depth 1 https://github.com/juce-framework/JUCE.git external/JUCE
```

Then build with the script for your platform. The build tree (`build/`) is ignored.

**Windows**

```
cmd /c build.bat
```

**macOS** (Xcode command line tools, CMake and Ninja via Homebrew)

```
brew install cmake ninja
./build.sh
```

macOS builds a universal binary for the host architecture by default; pass
`ARCHS="arm64;x86_64"` for a universal binary, or `ARCHS=x86_64` for Intel only.

Output:

```
Windows  build\Type55_artefacts\Release\VST3\Type 55.vst3
         build\Type55_artefacts\Release\Standalone\Type 55.exe
macOS    build/Type55_artefacts/Release/VST3/Type 55.vst3
         build/Type55_artefacts/Release/AU/Type 55.component
         build/Type55_artefacts/Release/Standalone/Type 55.app
```

Copy the VST3 to `~/Library/Audio/Plug-Ins/VST3/` (user) or
`/Library/Audio/Plug-Ins/VST3/` (all users) for Cubase to find it. Locally built plugins are
ad-hoc signed by JUCE and load without notarisation; notarisation is only needed for distribution.
