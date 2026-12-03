# Digitakt II QoL v1.0.0 verification

## Digitakt II hardware

Kári tested Digitakt II QoL on the instrument during development. Recorded observations include A01 playback, green P-lock TRIG 5 with matching Piano colors on TRIG 9 and 13, visible yellow PAGE activity, Safe Paste cancellation and native Undo, and the saved/current STRT comparison. These observations span several firmware builds. The handoff filenames identify the expected builds where recorded. The instrument did not provide a firmware SHA-256 readback for those sessions.

The standalone Sample Editing output is byte-for-byte identical to the standalone pack accepted on hardware on November 5, 2026. That result still applies at the SHA-256 below. On the combined development builds, A03 CHOP ME played in one session and was silent with an empty T1 sample field in a later session.

## Checks on the final firmware outputs

| Edition | Firmware SHA-256 |
| --- | --- |
| QoL only | `be4b013519c6c43d4acb1a715929f045eb419684563fa15172c8592111042cc9` |
| Sample Editing only | `880d810f036bdc56a5aac0fb85d249366aa8678fbdd7435b1fd95a7ed4a1df06` |
| QoL + Sample Editing | `3e8b726e53799df2158c8fc1be43183d897ac5654f6fd6b6ead0e4f2908b047e` |

- All three outputs were reproduced with the Windows EXE from a clean ZIP extraction using pinned stock OS 1.17. The final documentation and attribution changes preserve the EXE and all three firmware hashes.
- Emulator checks on both final QoL outputs verified a fresh state with all 18 options off and stock Piano and C colors. The color-editor replays verified held TRK/PTN previews, saving and recalling multiple assignments in a saved Project, and 48 OLED layouts per image.
- Earlier emulator replays of the persistent settings implementation used the same emulated +Drive across cold starts in both QoL editions and checked restoration of ON and OFF choices.
- The final demo Projects passed native Project5 cold import in the emulator. Both Sample Editing outputs read the embedded CHOP ME sample in slot 17 for A03 T1.

## Open on the exact final QoL outputs

Physical TRK/PTN LED appearance, OLED readability, switch and color recall after restart or a compatible update, and A03 CHOP ME audibility still need an exact-build hardware record. The final publication pass checked files and hashes.

[Quick Start](quick-start.md) · [Build manifest](RELEASE-MANIFEST.json)
