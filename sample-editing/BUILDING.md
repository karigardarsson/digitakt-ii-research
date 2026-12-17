# Sample Editing Pack · 2026-12-17

The Windows x64 archive contains one portable builder. Extract the whole archive and open Quick start.html. For macOS, download the Apple Silicon or Intel app from the release page. The macos folder here contains the build scripts. Keep the original OS and generated files outside this tree.

## Provenance

Kári / karigardarsson. Modified work derived from DigiKit. digikit by Em D - https://github.com/ElekLabs/digikit

Based on karigardarsson/digitakt-ii-research, sample-editing at bad9a6414ed38bf962fb58f368dfdfbba033cb57. New selection logic, local preferences, packaging tests and illustrated guide. Firmware assets, objects, linker, preferred firmware sources, vendor source and credits retained. Historical evidence and PROVENANCE.json refer to earlier builds. CAPTURE_NOTES.md and SCREENSHOT_INDEX.json cover the original collection. Four unchanged native images are included here. Preserve LICENSE, NOTICE and third-party terms.

The stock SHA-256 is 26c22f6652625ac2cfd47f7ee970d388ed8b6427dae3563c0a6a2f2d334350d5.
All four tools reproduce 880d810f036bdc56a5aac0fb85d249366aa8678fbdd7435b1fd95a7ed4a1df06. Only this full firmware has prior hardware acceptance. The other selections are experimental.

## Windows x64

Use Python 3.12 with Tk. Install source/builder-source/requirements-build.txt in an isolated environment. Run source/builder-source/build_windows.ps1 in a clean copy. The executable appears in source/builder-source/dist. From the package root set DT2_TEST_STOCK to the absolute original OS file path and run

    python source/test_builder.py
    python source/test_gui.py
    python source/matrix.py source/builder-source/dist/DT2-Sample-Editing-Builder.exe matrix.json
    python source/builder-source/relink_modules.py

The file-only CLI accepts --build STOCK.syx --output NEW.syx --features smart,lab,zoom,cfade --report NEW.json. Omit --features for all four. CLI calls leave GUI preferences alone. The GUI stores only tool IDs in DT2 Sample Editing/selection.json under LocalAppData or ~/Library/Application Support.

## macOS 15 or later

Use native Python 3.12 with Tk 8.6 and Xcode Command Line Tools on each target (arm64 and x86_64). From a fresh extracted kit, use a separate virtual environment for each architecture. Run with assertions enabled.

    python3 -m pip install -r source/builder-source/requirements-build.txt
    python3 macos/build_macos.py --stock "$HOME/Downloads/Digitakt_II_OS1.17.syx" --output "$HOME/DT2-build-$(uname -m)"

Use a new output directory. The script builds the native container tool from the included MIT source, checks assets, seals the native tool and builds the app. It tests the relocated app, signature, dependencies, GUI, file safety, original firmware and all 15 choices before creating a local ZIP in the publish subdirectory. No upload occurs. Ad hoc signing only. No Apple notarization. Without --stock, CI tests the packaged GUI, resources, signature, dependencies and file safety only. The report marks firmware validation NOT_TESTED. Run with a local stock file for the 15-selection matrix.

## Verification model

Masks use smart=1, lab=2, zoom=4, cfade=8. Loader and credits are mandatory. Lab and SmartSlice share background, SmartSlice alone needs overflow. Zoom owns SRC hooks, SLICE G and no C parameter. CFADE owns C initialization and DSP replacement. Lab has independent editor zoom. reference.py reconstructs by patch index from stock, independent of the builder’s owner mapping. Run with a new JSON output path to compare against assets/choices.json. Never replace a pin just to silence a mismatch. matrix.py verifies all six sections, included and omitted sites, segment chain, dependency targets, DSP and refusal cases. No physical device access.

## D+ icon · 2026-12-17

Original Digitakt II Personal Modular+ mark from DT2_PERSONAL_BUILDER_20261115/assets. Existing ICO, SVG and PNG files unchanged. The ICNS container uses the same PNG artwork. The Windows builder checks the SHA-256 of assets/choices.json. Windows-matrix.json records all 15 selections tested with the packaged executable.
