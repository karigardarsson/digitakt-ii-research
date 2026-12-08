# SPDX-License-Identifier: AGPL-3.0-or-later
"""Package the released QoL builder on a native macOS host."""

import argparse
import hashlib
import os
from pathlib import Path
import platform
import shutil
import subprocess
import sys
import tempfile


ROOT = Path(__file__).resolve().parent
SAMPLE = ROOT.parent / "sample-editing/source/builder-source"
NAME = "DT2 QoL Builder"
EXPECTED = {
    "qol": "be4b013519c6c43d4acb1a715929f045eb419684563fa15172c8592111042cc9",
    "sample-editing": "880d810f036bdc56a5aac0fb85d249366aa8678fbdd7435b1fd95a7ed4a1df06",
    "qol-sample-editing": "3e8b726e53799df2158c8fc1be43183d897ac5654f6fd6b6ead0e4f2908b047e",
}


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, required=True, help="New output directory")
    parser.add_argument("--stock", type=Path, help="Your official DT2 OS 1.17 .syx for exact-output testing")
    args = parser.parse_args()
    if sys.platform != "darwin" or platform.machine() not in ("arm64", "x86_64"):
        parser.error("Run on macOS with a native Apple Silicon or Intel Python.")
    stock = args.stock.resolve(strict=True) if args.stock else None
    out = args.output.resolve()
    out.mkdir(parents=True, exist_ok=False)

    with tempfile.TemporaryDirectory(prefix="dt2-qol-macos-") as folder:
        work = Path(folder)
        stage = work / "sample"
        stage.mkdir()
        shutil.copytree(SAMPLE / "assets", stage / "assets")
        shutil.copytree(SAMPLE / "licenses", stage / "licenses")
        for name in ("builder_core.py", "LICENSE", "NOTICE", "THIRD_PARTY_NOTICES.txt"):
            shutil.copy2(SAMPLE / name, stage / name)
        encoder = work / "encoder"
        shutil.copytree(SAMPLE / "vendor/elektron-firmware-tool", encoder)
        env = dict(os.environ, MACOSX_DEPLOYMENT_TARGET="15.0", DT2_QOL_SAMPLE_STAGE=str(stage))
        subprocess.run(["make", "-C", str(encoder), "-j2", "CC=clang",
                        "CFLAGS=-O2 -mmacosx-version-min=15.0"], check=True, env=env)
        tool = stage / "native/elektron-firmware-tool"
        tool.parent.mkdir()
        shutil.copy2(encoder / tool.name, tool)
        subprocess.run(["/usr/bin/codesign", "--force", "--sign", "-", str(tool)], check=True)
        resources = {
            p.relative_to(stage).as_posix(): sha(p)
            for directory in ("assets", "native")
            for p in sorted((stage / directory).rglob("*")) if p.is_file()
        }
        (stage / "resource_seal.py").write_text("RESOURCE_HASHES = " + repr(resources) + "\n",
                                                encoding="utf-8")
        dist = work / "dist"
        subprocess.run([sys.executable, "-m", "PyInstaller", "--noconfirm",
                        "--distpath", str(dist), "--workpath", str(work / "pyinstaller"),
                        str(ROOT / "DT2-QoL-Builder-Mac.spec")], check=True, env=env)
        app = dist / (NAME + ".app")
        executable = app / "Contents/MacOS" / NAME
        subprocess.run([str(executable), "--macos-smoke"], check=True)
        invalid = work / "wrong-stock.syx"
        invalid.write_bytes(b"invalid test input")
        refused = work / "must-not-exist.syx"
        result = subprocess.run([str(executable), "--build", str(invalid), "--output", str(refused)],
                                check=False)
        if result.returncode != 1 or refused.exists() or refused.with_suffix(".json").exists():
            raise RuntimeError("The packaged builder did not safely reject invalid stock firmware.")
        print("Mac GUI, bundled resources and invalid-input rejection passed.", flush=True)
        for edition, expected in EXPECTED.items() if stock else ():
            firmware = work / (edition + ".syx")
            subprocess.run([str(executable), "--build", str(stock), "--output", str(firmware),
                            "--edition", edition], check=True)
            if sha(firmware) != expected:
                raise RuntimeError(f"{edition} differs from the released Windows firmware.")
            print(f"{edition}: matches released SHA-256 {expected}", flush=True)
        subprocess.run(["/usr/bin/ditto", str(app), str(out / app.name)], check=True)
        (out / "VALIDATION.txt").write_text(
            "Mac GUI, bundled resources and invalid-input rejection passed.\n"
            + ("All three firmware hashes match the Windows release.\n" if stock
               else "Exact-output test skipped: official stock download unavailable.\n"),
            encoding="utf-8",
        )


if __name__ == "__main__":
    main()
