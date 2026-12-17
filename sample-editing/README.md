# Sample Editing Pack

*Digitakt II · OS 1.17 · Windows and macOS*

[Windows](#windows) · [Mac](macos/README.md) · [All controls](docs/HOW_TO.md)

Choose any combination of the four tools. The builder remembers your last successful selection on this computer. Start with the original OS 1.17 file each time.

<img src="media/builder.png" width="700" alt="Builder with all four tools selected">

[Download checksums](https://github.com/karigardarsson/digitakt-ii-research/releases/download/sample-editing-2026-12-17/SHA256SUMS.txt) · [Build and test notes](docs/TECHNICAL_NOTES.md)

## Separate hits or one break?

[SampleLAB](samplelab.md) lets me take a recording apart. I can save just the snare to the **+Drive**, or add it to the **sample pool** so I can use it on a track straight away. I get the same choice for the whole kit.

<img src="media/reddit/02-samplelab-smartchop-edit.gif" width="384" alt="SampleLAB finding hits and trimming a region">

[SmartSlice](smartslice.md) keeps the recording in one piece. It adds **SMART** to the SLICE machine’s own **CREATE SLICE GRID** menu.

<img src="media/rockfill.png" width="320" alt="RockFill with 11 uneven slices in the Digitakt II slice editor">

*Two seconds of drums, 11 slices. Emulator capture with the waveform supplied from the recording.*

## A closer look

[Universal Zoom](zoom.md) goes from the full waveform to **64×**. I can zoom right in on the start of a hit, pan along it and get the whole thing back with one long press.

<img src="media/reddit/03-universal-zoom.gif" width="384" alt="Zooming into a waveform">

[CFADE](cfade.md) smooths the join when a slice loops back to the start. It’s on **C** on the SLICE page, so zoom moves to **G** there.

<img src="docs/images/6x/cfade-02-value-30.png" width="320" alt="CFADE set to 30 on the SLICE page">

## Windows

**[Download the Windows package](https://github.com/karigardarsson/digitakt-ii-research/releases/download/sample-editing-2026-12-17/DT2-Sample-Editing-Pack-Windows-x64.zip)** · **[HOW-TO and demonstrations](docs/HOW_TO.md)**

For macOS, see the **[Apple Silicon and Intel packages](macos/README.md)**.
All 15 combinations passed the Windows build checks. Only the version with all four tools has been tested on my Digitakt II.

### Create the firmware file

1. Extract the ZIP to a writable folder on Windows x64.
2. Open **DT2-Sample-Editing-Builder.exe**.
3. Select your own official **Digitakt II OS 1.17 `.syx`** file.
4. Tick the tools you want, choose a new output `.syx` filename and click **Build firmware**.
5. Wait for **Verified and saved**. Use the generated file for installation.

The builder works offline. It needs no Python, compiler or administrator rights,
and it never connects to or flashes your instrument. It checks the stock file
and preserves existing output files. The EXE is unsigned; Windows may show a
publisher warning.

## Install and start editing

Back up your projects, Sounds and samples, then install the generated file with
Elektron Transfer using [Elektron's update instructions](https://support.elektron.se/support/solutions/articles/43000662890-how-to-update-your-device).
Keep your official stock firmware for recovery.

The [HOW-TO](docs/HOW_TO.md) covers loading from +Drive, opening SampleLAB after
recording, SmartSlice, trimming, saving, zoom and CFADE. Screenshots and four
short demonstrations show the controls.

## Package contents

- The Windows builder and its source.
- Quick start.html and screenshots. The full HOW-TO and GIFs are linked above.
- Licenses, credits and technical reference material.

No Elektron firmware is included: you supply stock OS 1.17 yourself.
The Windows builder is tested on Windows 11 x64; Windows 10 and ARM64 are not
confirmed. See [technical notes](docs/TECHNICAL_NOTES.md) for checksums,
source-build instructions and compatibility details.

## Credits and licensing

Modified work by **Kári / karigardarsson**, derived from
**digikit by Em D - https://github.com/ElekLabs/digikit**.
Keep the [LICENSE](LICENSE), [NOTICE](NOTICE) and [third-party notices](THIRD_PARTY_NOTICES.txt).
The repository's root MIT license does not replace this pack's license terms.
This unofficial modification is not affiliated with Elektron.


[Back to Digitakt II](../README.md)
