# Quick Start

Both builder checkboxes start unchecked. Choose **QoL**, **Sample Editing**, or both before you click **Build**.

## Build a file

1. Download `Digitakt-II-QoL-v1.0.0-Windows-x64.zip` from [GitHub Releases](https://github.com/karigardarsson/digitakt-ii-research/releases). Extract it and open **DT2-QoL-Builder.exe** on Windows 10 or 11 x64.
2. Choose the official **Digitakt II OS 1.17** `.syx` from [Elektron](https://www.elektron.se/support-downloads/digitakt-ii). The exact stock file has SHA-256 `26c22f6652625ac2cfd47f7ee970d388ed8b6427dae3563c0a6a2f2d334350d5`.
3. Choose an **Output folder** and one of these combinations.

   | QoL | Sample Editing | Output |
   | --- | --- | --- |
   | On | Off | **QoL only**. All 18 QoL options. |
   | Off | On | **Sample Editing only**. Universal Zoom, SmartSlice, SampleLAB and CFADE. |
   | On | On | **QoL + Sample Editing**. Both feature sets. |

   Click **Build**, then **Open Output Folder** when the builder shows **Verified and saved**. Rebuilding in the same folder gives the new file a numbered name.

![Blue Windows builder showing Sample Editing checked and QoL unchecked](media/builder-selection.png)

## Transfer and play

1. Back up your projects and samples in [Elektron Transfer](https://www.elektron.se/support-downloads/transfer). Install the generated `.syx` with [Elektron's update instructions](https://support.elektron.se/support/solutions/articles/43000662890-how-to-update-your-device). Keep your official stock file for recovery.
2. In Transfer, open **Explore**, select **Projects** on the Digitakt II side and move the matching `.dt2prj` into a free slot. Then load it on the Digitakt II via **Settings → Project → Load Project**.

   | If you built | Transfer this Project | Start here |
   | --- | --- | --- |
   | **QoL only** | [DT2 QOL PLAY.dt2prj](<Projects/DT2 QOL PLAY.dt2prj>) | **A01 PLAY ME** |
   | **Sample Editing only** or **QoL + Sample Editing** | [DT2 QOL CHOP.dt2prj](<Projects/DT2 QOL CHOP.dt2prj>) | **A01 PLAY ME** for the groove or **A03 CHOP ME** to hear the break on T1 |

3. Hold **PTN** and press **TRIG 1** for A01 or **TRIG 3** for A03. Press **PLAY**. The CHOP Project embeds the drum break. The [standalone WAV](<Projects/CHOP ME.wav>) is also available in the separate Sample Pack.

## If you included Sample Editing

Use **A03 CHOP ME**, **T1**, to try the editing tools. [The Sample Editing guide](https://github.com/karigardarsson/digitakt-ii-research/blob/main/sample-editing/docs/HOW_TO.md) covers Universal Zoom, SmartSlice, SampleLAB and CFADE.

## If you included QoL

**All 18 QoL switches start OFF on first installation**, including the color features and **Encoder Fine Mode**. Piano and its C markers start on **STOCK** colors. Open **Settings → Personalize → QoL Options** and press **YES** on each feature you want. The Digitakt II remembers both ON and OFF choices on its +Drive through restarts and compatible firmware updates. Let **SAVING SETTINGS** clear before switching off.

For a quick look at the lights, stop on **A01**, select **T1**, enter **Grid Recording** and go to page 1. Choose **Set P-lock Color → GREEN** in **Settings → Personalize → QoL Options** with **P-lock Colors** switched on. Back in Grid, TRIG 5 is the green p-lock example and TRIG 9 and 13 share the same Piano color.

## Save colors

**Save Project to a +Drive slot before you start assigning Track or Pattern Colors.** Use **Settings → Project → Save Project** or load the demo from its slot in step 2. If the picker says **SAVE PROJECT FIRST**, save the Project before returning to it.

1. Open **Set Track Color** or **Set Pattern Color** in QoL Options. The Track and Pattern Colors switches control the lights in the normal sequencer selectors.
2. Hold **TRK** for tracks or **PTN** for patterns. Press a **TRIG** to choose its target and use **UP/DOWN** to preview the color on that pad.
3. Press **YES**, look for **SAVED**, then press the next **TRIG** in the same picker. The previous pad keeps its saved color. Use **NO** to exit.

![Track color picker showing SAVED BLUE after YES on T04](media/track-color-saved.png)

*OLED capture from the final combined build in the emulator.*

[How To](how-to.md) · [Back to QoL](README.md)
