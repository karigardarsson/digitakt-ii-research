# Digitakt II QoL

![Digitakt II Track Color editor on T04 with SAVED BLUE](media/track-color-saved.png)

*OLED capture from the final QoL + Sample Editing build in the emulator.*

See which trigs have locks, see where a paste will land, and check what changed from the saved Project without leaving the Digitakt II. Each of the 18 options has its own switch under **Settings → Personalize → QoL Options**.

The switches start off on a first installation. The Digitakt II remembers each choice after you change it.

**[START HERE](<START HERE.md>)** · **[Quick Start](quick-start.md)** · **[Windows builder ZIP on GitHub Releases](https://github.com/karigardarsson/digitakt-ii-research/releases)** · **[How To](how-to.md)**

| Builder selection | What the builder makes | First PLAY |
| --- | --- | --- |
| **QoL** | **QoL only** with all 18 controls. | [DT2 QOL PLAY](<Projects/DT2 QOL PLAY.dt2prj>) · **A01 PLAY ME** |
| **Sample Editing** | **Sample Editing only** with Universal Zoom, SmartSlice, SampleLAB and CFADE. | [DT2 QOL CHOP](<Projects/DT2 QOL CHOP.dt2prj>) · **A03 CHOP ME** |
| **Both** | **QoL + Sample Editing**. | [DT2 QOL CHOP](<Projects/DT2 QOL CHOP.dt2prj>) · **A01 PLAY ME** or **A03 CHOP ME** |

The offline Windows x64 builder takes your own official Digitakt II OS 1.17 .syx and saves a new file for Transfer.

## See it on the OLED

**Save the Project to a +Drive slot first.** In QoL Options open **Set Track Color** or **Set Pattern Color**. Hold **TRK** or **PTN**, press a TRIG, and use **UP/DOWN** to preview. Press **YES** for **SAVED**, then choose the next TRIG in the same editor.

![Digitakt II Pattern Color editor on A04 showing SAVING COLORS after YES](media/pattern-color-saved.png)

[Preview and save side by side](how-to.md#preview-and-confirm) · [Capture provenance](media/captures.json)

[CHOP ME Sample Pack on GitHub Releases](https://github.com/karigardarsson/digitakt-ii-research/releases) · [CC0 sample dedication](<Projects/CHOP ME LICENSE.txt>)

## What's new in v1.0.0

- Save colors for locked trigs, Piano keys and Piano C markers. Open **Set Track Color** or **Set Pattern Color** in QoL Options. Hold **TRK** or **PTN**, pick the target with its TRIG pad, and save the color with **YES**. Each saved Project keeps its own palette. Early and late microtimed trigs share stock color 133.
- See occupied sequencer pages in yellow. Set your own pattern colors, track colors and track labels.
- See where a copy came from and what Paste will replace. Safe Paste and Safe Clear use the normal Undo path.
- See saved and current STRT base values, alongside the changed-parameter dot and Dirty Pattern indicator.
- Build any of the three editions from stock and start with the matching demo Project.

[Build from source](BUILDING.md) · [Hashes and input identity](RELEASE-MANIFEST.json) · [Origins and licensing](PROVENANCE.md)
