# Licences and asset origins

| Material | Origin and terms |
| --- | --- |
| QoL runtime and Windows builder | Modified work by Kári / karigardarsson, derived from **digikit by Em D**. [AGPL-3.0-or-later](LICENSE) with the retained [NOTICE](NOTICE). The Windows window and the instrument's **Credits / About** screen carry the attribution. |
| Sample Editing | The published Universal Zoom, SmartSlice, SampleLAB and CFADE implementation. The release ZIP includes its corresponding source, link objects, binary resources and inherited notices. |
| Firmware container tool | mischa85's `elektron-firmware-tool`, MIT, pinned to `a5bce9a6af644386d900924082993a805e812874`. The release ZIP includes the source and licence. |
| Windows runtime | Python 3.12.10, Tcl/Tk 8.6, PyInstaller 6.16.0 and supporting notices in `Source/sample-editing/licenses`. Windows 10 and 11 provide the system UCRT and API-set libraries. The public EXE uses the blue Digitakt II layout and opens with both builder checkboxes unchecked. The two QoL editions include the verified color-editor runtime. |
| Demo Projects | Kári's authored patterns, based on a fresh stock Project and serialized as Project5. The A01 sounds use sample references. The CHOP Project embeds only the original CHOP ME WAV. |
| CHOP ME.wav | Original drum synthesis from oscillators and deterministic noise. The standalone WAV in the separate Sample Pack matches the WAV embedded in the CHOP Project. [CC0 1.0 dedication and provenance](<Projects/CHOP ME LICENSE.txt>). |
| OLED images | Native emulator framebuffer captures of the combined LED OFF release image. See [capture provenance and hashes](media/captures.json). |

The package uses a user-supplied official OS 1.17 `.syx`. Elektron owns its firmware and trademarks. This modification is independent of Elektron.

[DigiKit source](https://github.com/ElekLabs/digikit) · [Published Sample Editing source](https://github.com/karigardarsson/digitakt-ii-research/tree/main/sample-editing) · [MIT encoder source](https://github.com/mischa85/elektron-firmware-tool) · [CC0 1.0 Universal](https://creativecommons.org/publicdomain/zero/1.0/)

The Windows builder image in Quick Start shows the Sample Editing-only selection in the blue Digitakt II builder. The OLED images document the separately verified QoL + Sample Editing firmware.
