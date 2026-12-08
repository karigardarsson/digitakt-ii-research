# SPDX-License-Identifier: AGPL-3.0-or-later
import json
import os
import platform
from pathlib import Path

root = Path(SPECPATH)
sample = Path(os.environ["DT2_QOL_SAMPLE_STAGE"])
seal = root / "local-packages/dt2-qol-2026.12.03-color-editors-r1/manifest.json"
manifest = json.loads(seal.read_bytes())
datas = [(str(sample / "assets"), "assets"), (str(sample / "native"), "native")]
datas.extend((str(root / path), Path(path).parent.as_posix()) for path in manifest["resources"])
datas.append((str(seal), seal.parent.relative_to(root).as_posix()))
datas.extend((str(sample / name), ".") for name in ("LICENSE", "NOTICE", "THIRD_PARTY_NOTICES.txt"))
datas.append((str(sample / "licenses"), "licenses"))

name = "DT2 QoL Builder"
a = Analysis([str(root / "qoL_builder.py")], pathex=[str(root), str(sample)],
             binaries=[], datas=datas)
pyz = PYZ(a.pure)
exe = EXE(pyz, a.scripts, [], exclude_binaries=True, name=name, console=False,
          strip=False, upx=False, argv_emulation=False, target_arch=platform.machine())
coll = COLLECT(exe, a.binaries, a.datas, name=name, strip=False, upx=False)
app = BUNDLE(coll, name=name + ".app", bundle_identifier="is.karigardarsson.dt2qol",
             info_plist={"CFBundleShortVersionString": "1.0.0",
                         "LSMinimumSystemVersion": "15.0",
                         "NSHighResolutionCapable": True})
