# Sample Editing Pack - technical reference

For day-to-day use, see the [HOW-TO](HOW_TO.md) or [Windows package instructions](../README.md).
This page keeps release identities and engineering context separate from those guides.

## Release identities and compatibility

17 December 2026 · [Download checksums](https://github.com/karigardarsson/digitakt-ii-research/releases/download/sample-editing-2026-12-17/SHA256SUMS.txt) · [Build instructions](../BUILDING.md) · [Manifest](../PUBLIC_MANIFEST.json)

| File | SHA-256 |
|---|---|
| Official Digitakt II OS 1.17 input | `26c22f6652625ac2cfd47f7ee970d388ed8b6427dae3563c0a6a2f2d334350d5` |
| All four tools selected | `880d810f036bdc56a5aac0fb85d249366aa8678fbdd7435b1fd95a7ed4a1df06` |
| Windows x64 builder | `04d86f14c3d7f351ffd8f3b79490e50df4ba791c72ddaf2c7ca91a1d00186ebd` |

All 15 non-empty selections passed the [Windows matrix](../Windows-matrix.json). The builder checks the choices.json digest before using the output hashes. Only the full selection reproduces the [hardware-tested firmware](../HARDWARE_ACCEPTANCE.md). Other combinations remain experimental.

The Windows EXE is unsigned. [SHA256SUMS.txt](../SHA256SUMS.txt) lists files inside the Windows ZIP. Run the checks in the extracted folder.

### macOS builders

[Apple Silicon and Intel](../macos/README.md) passed native packaging and GUI tests on macOS 15.8.3. The apps are ad hoc signed and have no Apple notarization. [CI](https://github.com/karigardarsson/digitakt-ii-research/actions/runs/49948685518) ran without stock firmware. [Validation records](../macos/releases/).

## Encoder behavior and earlier regression context

The current SampleLAB response policies are:

- A advances one region after four directional motion events.
- H advances one adjacent action after two eligible directional events, retaining
  its existing tick guard and CHOP/LOOP bounds. H-push navigation is separate.
- Settings B uses four delivered units per AUTO sensitivity step and six per
  COUNT/EVEN step. These units are not promises of physical detent counts.
- START/END use `max(48, view_span / 512)` frames per delivered unit, with held
  single-frame precision. Deep-zoom behavior is preserved; larger visible spans
  travel faster. Native acceleration remains, without the earlier additional
  magnitude-based multiplier that caused jumps.

Direction changes reset partial selection gestures. The previous six-event H
threshold was reduced to two after hardware feedback that rotation felt too
sluggish. The accepted correction leaves other encoders, H-push, rendering,
sample processing, DSP and persistent formats unchanged.

These details explain the implementation, not a new user control. Current source
is in [workflow.c](../source/builder-source/firmware-source/sample_lab/workflow.c).

## Screenshots, GIFs and validation

The images are native 128×64 emulator renders, with nearest-neighbor enlarged
copies. GIF pauses are edited for readability; they are not operation-speed
measurements. Looping restarts a demonstration and does not imply automatic undo.

The SmartSlice sequence uses genuine dialog/result captures. Its example has
16 actual native regions; the editor was opened separately and the CF-only
capture lacks its DSP waveform trace. Universal Zoom uses deterministic waveform
data and supplied completed waveform responses; those captures do not exercise
physical waveform acquisition. SampleLAB examples use supplied PCM and native
filesystem/UI fixtures. None of this material is presented as hardware video.

Full timing, pixel-preservation, capture identities, native/emulator evidence
and original limitations remain in:

- [Capture notes](CAPTURE_NOTES.md)
- [Screenshot index](SCREENSHOT_INDEX.json)
- [GIF provenance and timings](../media/reddit/MEDIA_MANIFEST.json)
- [Test report](../TEST_REPORT.md)
- [Historical release evidence](../source/release-evidence/)

Historical pending statuses belong to their original snapshots. The dated
hardware acceptance record identifies the current accepted firmware; it does
not invent a granular checklist or imply exhaustive testing of every setup.

## Source, provenance and licensing

See [build instructions](../BUILDING.md), [preferred source](../source/builder-source/),
[provenance](../source/builder-source/PROVENANCE.json) and
[public preparation notes](../PUBLIC_PREPARATION.md). Clean recompilation of every
historical CF/DSP component is not newly qualified; captured custom objects and
preferred source are retained, and all seven CF payloads relink exactly.
No proprietary Elektron firmware or restricted DSP compiler is distributed.

The pack introduces no new Sound/Project format. Native file, pool and parameter
storage paths remain in use. SampleLAB marker undo is one-level layout undo,
not file/audio history; partial exports or pool assignments can remain after
cancellation. Playback CFADE is loop-wrap blending, not cross-slice transitions.

Keep the [AGPL-3.0-or-later LICENSE](../LICENSE), [DigiKit NOTICE](../NOTICE) and
[third-party notices](../THIRD_PARTY_NOTICES.txt). The repository's root MIT
license does not replace these obligations.
