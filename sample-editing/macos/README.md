# Sample Editing Pack for Mac

[See the four tools](../README.md) · [Editing guide](../docs/HOW_TO.md)

Choose the download for your Mac. Both versions let you choose any combination of SampleLAB, SmartSlice, Universal Zoom and CFADE from your own official Digitakt II OS 1.17 file.

## Download

- **[Apple Silicon / M-series Mac](https://github.com/karigardarsson/digitakt-ii-research/releases/download/sample-editing-2026-12-17/DT2-Sample-Editing-Pack-macOS-arm64.zip)** - native arm64, tested on macOS 15.8.3.
- **[Intel Mac](https://github.com/karigardarsson/digitakt-ii-research/releases/download/sample-editing-2026-12-17/DT2-Sample-Editing-Pack-macOS-x86_64.zip)** - native x86_64, tested on macOS 15.8.3.
- [Checksums](https://github.com/karigardarsson/digitakt-ii-research/releases/download/sample-editing-2026-12-17/SHA256SUMS.txt) · [Build/validation records](releases/) · [Successful CI run](https://github.com/karigardarsson/digitakt-ii-research/actions/runs/49948685518)

Both apps require macOS 15 or later. The native builds passed GUI, resource and file safety tests on macOS 15.8.3. CI did not run the new Mac apps with an official OS file. See the [Windows results for all 15 combinations](../Windows-matrix.json).

## Install the app

1. Choose the Apple Silicon package for an M-series Mac, or Intel for an Intel Mac.
2. Extract the ZIP and move **DT2 Sample Editing Builder.app** to Applications.
3. Open the app, select your own stock OS 1.17 file and choose a new output filename.
4. Select the tools you want, click **Build firmware** and wait for **Verified and saved**. The builder checks the exact
   firmware output before saving; existing files are preserved.

No Python installation is needed. macOS 15 is the initial supported/tested target;
older macOS versions are not qualified. The app is ad-hoc signed, not Developer ID
signed or notarized. macOS may block first launch; use the per-app **Open Anyway**
option in System Settings → Privacy & Security only after checking the package
hash and source. Follow [Apple's per-app opening instructions](https://support.apple.com/en-us/102445);
managed Macs may disallow this. Do not disable Gatekeeper globally.

## Build from source

See [BUILDING.md](../BUILDING.md) for local testing with your own OS file.

Keep LICENSE, NOTICE and third-party notices. This is modified DigiKit-derived
work by Kári; digikit by Em D - https://github.com/ElekLabs/digikit.
