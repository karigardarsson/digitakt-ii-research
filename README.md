# Digitakt II

[Sample Editing Pack](sample-editing/README.md) · [QoL](qol/README.md) · [All-in-One](docs/ALL_IN_ONE_v0.3.0.md) · [Downloads](#choose-a-builder)

## [Sample Editing Pack](sample-editing/README.md)

Pick any combination of SmartSlice, SampleLAB, Universal Waveform Zoom and CFADE. If you just want waveform zoom, you can have just waveform zoom.

**OS 1.17** · [Windows x64](https://github.com/karigardarsson/digitakt-ii-research/releases/download/sample-editing-2026-12-17/DT2-Sample-Editing-Pack-Windows-x64.zip) · [Apple Silicon](https://github.com/karigardarsson/digitakt-ii-research/releases/download/sample-editing-2026-12-17/DT2-Sample-Editing-Pack-macOS-arm64.zip) · [Intel Mac](https://github.com/karigardarsson/digitakt-ii-research/releases/download/sample-editing-2026-12-17/DT2-Sample-Editing-Pack-macOS-x86_64.zip) · [Instructions](sample-editing/README.md)

A two-second drum fill, sliced on the Digitakt. **SmartSlice** found 11 hits. Turn the slice count down past 2 to get to **SMART**.

<img src="sample-editing/docs/images/6x/smartslice-03-smart.png" width="288" alt="SMART in Create Slice Grid"> <img src="sample-editing/media/rockfill.png" width="288" alt="RockFill with 11 uneven slices in the Digitakt II slice editor">

*SMART in the menu and the result in EDIT SLICE POINTS. Emulator captures with the waveform supplied from the recording.*

For separate samples, I use **SampleLAB**. I can trim a single snare or save the whole kit to the **+Drive** or the project’s **sample pool**.

<img src="sample-editing/media/reddit/02-samplelab-smartchop-edit.gif" width="320" alt="Trimming one hit in SampleLAB">

**Universal Zoom** goes up to 64×. Hold the zoom knob to get the whole waveform back. **CFADE** smooths out the join when a slice loops.

[SampleLAB](sample-editing/samplelab.md) · [SmartSlice](sample-editing/smartslice.md) · [Universal Zoom](sample-editing/zoom.md) · [CFADE](sample-editing/cfade.md)

## [QoL v1.0.0](qol/README.md)

Which trigs have parameter locks? What was STRT set to when I saved the project? And what am I about to paste over?

I can check all three on the Digitakt. There are 18 options under **Settings → Personalize → QoL Options**. Turn on the ones you want.

<img src="qol/media/plock-color.png" width="320" alt="Parameter lock color editor"> <img src="qol/media/track-color-saved.png" width="320" alt="Track 4 saved as blue">

*OLED captures from the emulator.*

[Try QoL with the demo projects](qol/README.md) · [Track and pattern colors](qol/colors.md) · [Controls](qol/how-to.md)

## Choose a builder

Start with your own **Digitakt II OS 1.17** file from [Elektron](https://www.elektron.se/support-downloads/digitakt-ii). Back up your projects, Sounds and samples first. The offline builders create a file for Elektron Transfer. No Elektron firmware is included.

| I want | Windows x64 | Mac |
| --- | --- | --- |
| Sample Editing Pack | [Windows ZIP](https://github.com/karigardarsson/digitakt-ii-research/releases/download/sample-editing-2026-12-17/DT2-Sample-Editing-Pack-Windows-x64.zip) · [Instructions](sample-editing/README.md#windows) | [Apple Silicon or Intel](sample-editing/macos/README.md) |
| QoL alone or with Sample Editing | [QoL v1.0.0](https://github.com/karigardarsson/digitakt-ii-research/releases) · [Quick Start](qol/quick-start.md) | See the [release files](https://github.com/karigardarsson/digitakt-ii-research/releases) |

The QoL builder also offers Sample Editing on its own. Both boxes start unchecked. The standalone Sample Editing app is unsigned. [Installation and recovery](sample-editing/README.md#install-and-start-editing)

## Synths and modulation

[All-in-One v0.3.0](docs/ALL_IN_ONE_v0.3.0.md) is a separate Windows beta. It has [Plaits and four DX7 banks](docs/plaits.md), [Musical WAVE and Déjà Vu](docs/musical-wave.md) and One-Shot Zoom. Plaits can click on triggers. I haven’t tested this exact beta on hardware.

[Earlier Déjà Vu and Zoom builds](docs/musical-wave.md#earlier-editions) · [Source checkpoint](all-in-one/README.md) · [Recovery](docs/RECOVERY.md)

## Credits and source

QoL and Sample Editing are my modifications of **[digikit by Em D](https://github.com/ElekLabs/digikit)**. [QoL sources and licenses](qol/PROVENANCE.md) · [Sample Editing source](sample-editing/source/) · [Sample Editing license](sample-editing/LICENSE) · [DigiKit NOTICE](sample-editing/NOTICE) · [Third-party notices](sample-editing/THIRD_PARTY_NOTICES.txt)

The root MIT license does not replace the AGPL-3.0-or-later terms. See the individual releases for their corresponding source and notices. Unofficial project, unaffiliated with Elektron.

[Sample Editing discussion on Reddit](https://www.reddit.com/r/Elektron/comments/1xor9mi/digitakt_ii_sample_editing_pack_os_117/) · [QoL discussion on Reddit](https://www.reddit.com/r/Elektron/comments/1yc2b2b/)

## Older editions

The earlier All-in-One and Déjà Vu/Zoom editions are separate packages. Their
downloads, instructions, credits and release history are preserved below.

<details>
<summary>All-in-One and Déjà Vu/Zoom documentation archive</summary>


# Digitakt II All-in-One

## v0.3.0 Community Beta - OS 1.17

[Download the Windows builder, matching source and notices](https://github.com/karigardarsson/digitakt-ii-research/releases/tag/v0.3.0-beta) · [HOW TO: Plaits, Musical WAVE, Déjà Vu, Zoom/Pan](docs/DIGITAKT_II_ALL_IN_ONE_USER_GUIDE.md) · [Installation](docs/INSTALLATION.md) · [Recovery](docs/RECOVERY.md) · [Known issues](docs/ALL_IN_ONE_v0.3.0.md)

25 optimized Plaits model selections and four DX7 banks from Tyler Neely/spacejam, Kári's graphical Plaits UI2.1, Musical WAVE V4/Déjà Vu and One-Shot Zoom V11. Original Elektron animation retained, followed by legal credits.

Supply your own official OS1.17. No Elektron firmware is distributed; the offline Windows builder never connects to or flashes hardware. The complete corresponding source is the explicitly named release asset, **not** GitHub's automatically generated source archive of this research repository.

**Experimental/as-is:** recurring Plaits trigger click remains. Earlier Plaits25/DX7 hardware behavior is confirmed; the exact upper-label-fix plus credits image is NOT hardware-tested. No guaranteed support, requested features, maintenance schedule or future OS compatibility. Community contributions welcome. Read the recovery prerequisites before installing.

This All-in-One edition derives from **digikit by Em D - https://github.com/ElekLabs/digikit** and is supplied under AGPL-3.0-or-later plus DigiKit NOTICE and applicable per-file MIT/runtime licenses. Original Plaits: Emilie Gillet/Mutable Instruments. Earlier releases and this repository's separately authored MIT materials keep their existing licenses. See the release's source/license package; the repository's root MIT file does not replace upstream AGPL obligations.

## Current development source checkpoint (not a release update)

[Reviewed All-in-One source and validation](all-in-one/README.md) for candidate
`bbc534fae45fd4044625edba07c12d4be8b24d8997ccab313e6af0dfccd43626`:
native Settings > System > Credits/About with no additional boot delay,
SY FANG, TWIN/FUSE Repair4/polish, existing Plaits25 graphics, Musical WAVE and
Zoom. Exact candidate hardware acceptance remains unverified. No firmware,
unfinished CHIMERA/ARP implementation or personal machine paths are included.
The downloadable v0.3.0 builder and release assets above remain unchanged.

## Earlier Déjà Vu / Zoom editions - v0.1/v0.2 only

The older builder and output hashes below are **not** the v0.3.0 All-in-One. Use the links above for v0.3.0 (OS1.17 only).

# Digitakt II Déjà Vu + ONESHOT Zoom

An unofficial Digitakt II OS 1.17 and OS 1.16 modification that adds two random-loop LFO waveforms:

- **DV-F** (WAVE 7): a free-running random loop.
- **DV-T** (WAVE 8): a random loop whose read position resets when the track triggers. Retriggering does not erase the stored loop.

DV-F and DV-T are available on all three LFOs. Stock WAVE 0–6 remain on their original firmware paths.

## Windows beta

The v0.2.0 Beta release provides a portable Windows x64 builder. It contains no Elektron firmware. You supply the official Digitakt II OS 1.17 or OS 1.16 `.syx`; the builder detects the exact version by SHA-256 and offers only compatible editions.

**Download builder → Select official stock OS → Build → Install via Elektron Transfer**

No Python, Git, WSL, terminal, internet connection, or administrator rights are needed. The application never connects to the instrument and never flashes firmware.

- Device: **Digitakt II only**
- Recommended base: **official OS 1.17**
- Also supported: **official OS 1.16**
- OS 1.17 stock/output SHA-256: `26c22f6652625ac2cfd47f7ee970d388ed8b6427dae3563c0a6a2f2d334350d5` / `cd553ef6e84d60401b8ac3abc3492b61343ba8a6ac720cf019e15b613cd67b2e`
- OS 1.17 Déjà Vu + Zoom output SHA-256: `6163640ce056b2266b57a9b0d3d8b568c6423ac1dfe8c9d079b03519e3bfebd4`
- OS 1.16 stock/output SHA-256: `278541e466edcd77d6b3e018a91fb90185932d3c7de224dd3e68294dddf3a9ec` / `d9fe67b3778ce5d31aaaa807e6e43ac1929d0f36a10c393adc0a8c590c547835`

The Windows executable is unsigned. Windows SmartScreen may show an unrecognized-app warning.

## Get the required stock OS

The builder accepts these exact official stock files:

- Recommended: `Digitakt_II_OS1.17.syx`, SHA-256 `26c22f6652625ac2cfd47f7ee970d388ed8b6427dae3563c0a6a2f2d334350d5`
- Supported: `Digitakt_II_OS1.16.syx`, SHA-256 `278541e466edcd77d6b3e018a91fb90185932d3c7de224dd3e68294dddf3a9ec`

1. Open [Elektron Support & Downloads - Digitakt II](https://www.elektron.se/support-downloads/digitakt-ii).
2. Under **Updates**, download the official Digitakt II OS 1.17 distribution ZIP and extract `Digitakt_II_OS1.17.syx`.
3. OS 1.16 remains supported when its exact official file is available.
4. Before selecting either file, confirm its SHA-256 above. Modified and other-version files are rejected.

## Controls

MODE selects a loop length of 2, 4, 8, 16, or 32 steps.

SPH controls the random loop:

- 0: generate a new random value when each step is visited.
- 64: lock the stored values and their order.
- 127: retain the stored values while reordering them.
- Intermediate values blend probabilistically toward the corresponding endpoint behavior.

Existing SPD, MULT, FADE, DEP, and DEST processing remains on the stock paths.

## ONESHOT Zoom

The OS 1.17 combined edition adds real waveform detail to the ONESHOT SRC waveform page. Press encoder C to cycle 1x, 2x, 3.75x, and 1x. Turn C to pan while zoomed. Zoom depends on Déjà Vu's runtime allocation and is therefore not offered as a standalone edition.

## Hardware status

The exact OS 1.16 and OS 1.17 V5.1 outputs have both been generated by the Windows builder and tested on a physical Digitakt II. For OS 1.17, initial testing confirmed normal boot, DV-F modulation, DV-T modulation and retrigger, and normal operation with no problems observed. This is initial hardware validation, not exhaustive long-term regression. Across the two tested builds:

- Normal boot completed.
- DV-F and DV-T appeared on the LFO pages.
- Both custom waveforms produced modulation.
- DV-T repeating and retrigger behavior was observed.
- Stock LFO waveforms remained functional.

Offline verification also covers exact package identity, six-section decode, HMAC/checksums, stock WAVE 0–6 differential behavior, native ColdFire routing, and Sound-object conversion.

The following areas remain incomplete or limited:

- Broad MIDI, sequencer, transport, and synchronization regression.
- Real Sound/Pattern/Project save, reload, and power-cycle persistence.
- Long-duration stability across a wider set of projects.
- Compatibility with every setup, project, or future OS version.

## Install and recover

Read [installation](docs/INSTALLATION.md) and [stock recovery](docs/RECOVERY.md) before using the generated firmware. Keep a known-good official stock OS file and a physical MIDI interface available.

Elektron's normal update instructions are available at [How to update your device](https://support.elektron.se/support/solutions/articles/43000662890-how-to-update-your-device). The startup-menu recovery route is documented at [How to update via SysEx transfer](https://support.elektron.se/support/solutions/articles/43000662701-how-to-update-your-device-via-sysex-transfer).

## Repository contents

- windows-builder/: Windows GUI builder source, tests, frozen V5.1 patch data, and pinned MIT-licensed container tooling.
- src/dv/: deterministic host model and native phase-input adapter.
- coldfire/: ColdFire DV, routing, trampoline, and startup-allocation source.
- tests/: standard-library host tests.
- research/: byte-backed findings and evidence reports.
- tools/midisniff.py: passive SysEx capture and envelope decoder; it does not transmit.

No official Elektron firmware, extracted firmware section, emulator snapshot, generated firmware, sample library, or credential is stored in this repository.

## Credits & acknowledgements

- [Mutable Instruments - Marbles](https://pichenettes.github.io/mutable-instruments-documentation/modules/marbles/) inspired the Déjà Vu random-loop concept. No Marbles code is included here.
- [Bezronczek - Syntakt Firmware Workbench](https://github.com/Bezronczek/syntakt-firmware-workbench) provided the DV-F/DV-T behavioral reference. Its MIT-licensed implementation informed the behavior; Digitakt II uses its own native ColdFire implementation adapted to the Digitakt II LFO architecture.
- [ElekLabs - digikit](https://github.com/ElekLabs/digikit) (AGPL-3.0) provided reverse-engineering and emulation infrastructure during research and development. For the earlier v0.1/v0.2 editions it is development tooling, not bundled in their Windows application. The v0.3 All-in-One builder DOES include DigiKit native tooling and source, with its AGPL/NOTICE obligations as described above.
- [mischa85 - elektron-firmware-tool](https://github.com/mischa85/elektron-firmware-tool) provides the MIT-licensed firmware-container handling, compression, and repacking code used by the builder. Its pinned source and license notice are included under [`windows-builder/vendor/elektron-firmware-tool/`](windows-builder/vendor/elektron-firmware-tool/).

See [third-party notices](THIRD_PARTY_NOTICES.md) for the redistribution boundaries and attribution details. These acknowledgements do not imply collaboration, approval, or endorsement by any named project, author, or company.

## Evidence levels

| Level | Meaning |
| --- | --- |
| SOURCE/STATIC | Addresses and control flow derived from byte-level inspection. |
| HOST | Deterministic host model or test result. |
| SYNTHETIC UNICORN | Isolated guest-memory execution with controlled inputs. |
| NATURAL EMULATED | Observed during bounded emulated firmware execution. |
| HARDWARE | Observed on a physical Digitakt II. |

This project is unofficial and is not affiliated with or endorsed by Elektron. Elektron and Digitakt are trademarks of their respective owners.

</details>
