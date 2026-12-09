# Type 55

A personal VST3 + standalone two-channel analogue synthesizer, inspired by the Yamaha CS-15.
Not affiliated with or endorsed by Yamaha. See `HANDOVER.md` §11 for the naming and legal notes.

**Status:** design locked; no plugin source code yet. The faceplate and Extended overlay are
specified in `docs/Type55-Layout-Spec.md`.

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

Then follow the build instructions in `HANDOVER.md`. The build tree (`build/`) is ignored.
