# Build from source

Use Windows 10 or 11 x64, Python 3.12 with Tk, and PyInstaller 6.16.0. Run these commands from the repository root. From the extracted release ZIP, set `$BuilderSource` to `'.\Source\builder'` instead.

```powershell
$BuilderSource = '.\qol-builder'
py -3.12 -m venv .venv
.\.venv\Scripts\python.exe -m pip install PyInstaller==6.16.0
.\.venv\Scripts\python.exe -m PyInstaller --workpath .\work\qol --distpath .\dist\qol "$BuilderSource\DT2-QoL-Builder.spec"
```

`dist/qol/DT2-QoL-Builder.exe` contains the stock-input build resources. Packaging metadata can change the EXE hash when rebuilt. With the correct stock file, each edition produces the firmware hash in [RELEASE-MANIFEST.json](RELEASE-MANIFEST.json).

```powershell
py -3.12 "$BuilderSource\qoL_builder.py" --build C:\Firmware\Digitakt_II_OS1.17.syx --output C:\Firmware\DT2-QoL.syx --edition qol
py -3.12 "$BuilderSource\qoL_builder.py" --build C:\Firmware\Digitakt_II_OS1.17.syx --output C:\Firmware\DT2-Sample-Editing.syx --edition sample-editing
py -3.12 "$BuilderSource\qoL_builder.py" --build C:\Firmware\Digitakt_II_OS1.17.syx --output C:\Firmware\DT2-QoL-Sample-Editing.syx --edition qol-sample-editing
```

Use official Digitakt II OS 1.17 with SHA-256 `26c22f6652625ac2cfd47f7ee970d388ed8b6427dae3563c0a6a2f2d334350d5`. Choose new output names in an existing writable folder. A JSON receipt is written beside each output.

The QoL ColdFire source and linker script are under `experiments/dt2-qol-pack` in the builder source. In Linux or WSL with m68k-elf GCC 16.2.0 and binutils 2.47, run its `compile_runtime.sh` with a new output directory. Compare `runtime.bin` against the sealed manifest in `local-packages/dt2-qol-2026.12.03-color-editors-r1`. Set `DT2_QOL_CROSS` if the compiler prefix is outside the shell's PATH.

The repository's `sample-editing/source/builder-source` has the Sample Editing sources, link objects and MIT container encoder. In the ZIP this directory is under `Source`. Its `relink_modules.py` reconstructs the seven published ColdFire payloads. The stock DSP supplied by the user is composed with the pinned CFADE assets at build time.

[Quick Start](quick-start.md) · [Licences and asset origins](PROVENANCE.md)
