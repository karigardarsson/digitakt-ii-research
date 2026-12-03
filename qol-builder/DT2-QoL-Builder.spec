# SPDX-License-Identifier: AGPL-3.0-or-later
import json
import sys
from pathlib import Path

root = Path(SPECPATH)
sample = root.parent / "sample-editing/source/builder-source"
sealed = root / "local-packages/dt2-qol-2026.12.03-color-editors-r1/manifest.json"
manifest = json.loads(sealed.read_bytes())
datas = [(str(sample / "assets"), "assets"), (str(sample / "native" / "elektron-firmware-tool.exe"), "native")]
datas.extend((str(root / path), Path(path).parent.as_posix()) for path in manifest["resources"])
datas.append((str(sealed), sealed.parent.relative_to(root).as_posix()))
for name in ("LICENSE", "NOTICE"):
    datas.append((str(sample / name), "."))

a = Analysis([str(root / "qoL_builder.py")], pathex=[str(root), str(sample)], binaries=[], datas=datas)
# Windows 10 and 11 provide UCRT and API sets as OS components.
a.binaries = [
    entry for entry in a.binaries
    if Path(entry[0]).name.lower() != "ucrtbase.dll"
    and not Path(entry[0]).name.lower().startswith(("api-ms-win-", "ext-ms-win-"))
]
python_root = Path(sys.base_prefix).resolve()
for name, path, _ in a.binaries:
    if name.lower().endswith(".dll") and not Path(path).resolve().is_relative_to(python_root):
        raise RuntimeError(f"Unexpected runtime DLL: {name}")

pyz = PYZ(a.pure)
exe = EXE(pyz, a.scripts, a.binaries, a.datas, [], name="DT2-QoL-Builder", debug=False,
          strip=False, upx=False, console=False, disable_windowed_traceback=True)
