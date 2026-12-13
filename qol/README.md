# Digitakt II QoL v1.0.0

[Digitakt II](../README.md) · [Quick Start](quick-start.md) · [All 18 options](how-to.md) · [Colors](colors.md) · [Reddit discussion](https://www.reddit.com/r/Elektron/comments/1yc2b2b/)

## What am I about to paste over?

I copy A01, switch to A02 and press **FUNC + STOP**. With **Safe Paste** on, the Digitakt shows **PASTE TO A02?** and **FROM A01**. I can press NO and leave A02 alone.

On **A02 COPY AND COMPARE** in the demo project, change **STRT** on track 1. Open **Settings → Personalize → QoL Options → Compare STRT Base** and press YES to see the saved and current One Shot start values side by side.

## Which trigs have locks?

I can give locked trigs their own color. I can also set the color of the C notes on the keyboard and give tracks and patterns their own colors per project.

<img src="media/plock-color.png" width="320" alt="Setting the color of locked trigs"> <img src="media/piano-c-color.png" width="320" alt="Choosing the color for C notes">

*Emulator captures.* [Preview colors before saving](colors.md)

## Pick a demo project

<img src="media/builder-selection.png" width="460" alt="Windows builder with separate checkboxes for QoL and Sample Editing">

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

<img src="media/pattern-color-saved.png" width="320" alt="Saving a pattern color">

[Preview and save side by side](how-to.md#preview-and-confirm) · [Capture provenance](media/captures.json)

[CHOP ME Sample Pack on GitHub Releases](https://github.com/karigardarsson/digitakt-ii-research/releases) · [CC0 sample dedication](<Projects/CHOP ME LICENSE.txt>)

## What's new in v1.0.0

- Save colors for locked trigs, Piano keys and Piano C markers. Open **Set Track Color** or **Set Pattern Color** in QoL Options. Hold **TRK** or **PTN**, pick the target with its TRIG pad, and save the color with **YES**. Each saved Project keeps its own palette. Early and late microtimed trigs share stock color 133.
- See occupied sequencer pages in yellow. Set your own pattern colors, track colors and track labels.
- See where a copy came from and what Paste will replace. Safe Paste and Safe Clear use the normal Undo path.
- See saved and current STRT base values, alongside the changed-parameter dot and Dirty Pattern indicator.
- Build any of the three editions from stock and start with the matching demo Project.

[Build from source](BUILDING.md) · [Hashes and input identity](RELEASE-MANIFEST.json) · [Origins and licensing](PROVENANCE.md)
