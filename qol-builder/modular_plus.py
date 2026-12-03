# SPDX-License-Identifier: AGPL-3.0-or-later
"""Public QoL edition of the Modular+ stock-input build interface.

Modified work derived from digikit by Em D - https://github.com/ElekLabs/digikit.
The sealed QoL overlay uses a fixed parent. Sample Editing can also build directly from stock.
"""

import importlib.util
import json
import os
from pathlib import Path
import shutil
import struct
import sys
import tempfile


HERE = Path(__file__).resolve().parent
SAMPLE_ROOT = HERE if getattr(sys, "frozen", False) else HERE.parent / "sample-editing/source/builder-source"
sys.path.insert(0, str(SAMPLE_ROOT))
import builder_core as sample


CORE_VERSION = "0.9.6-qol-public"
QOL_RESOURCE = "local-packages/dt2-qol-2026.12.03-color-editors-r1"
OVERLAY = HERE / "experiments/dt2-qol-pack"
EDITION_PARENTS = {"qol": "credits", "qol-sample-editing": "sample-editing"}
QOL_MANIFEST_SHA256 = "7f57a2ea51af7cce44c6a7f6bddbf48395ffe39efaf7dbd7afe08b6302c6e717"


def canonical(value):
    return (json.dumps(value, sort_keys=True, indent=2, ensure_ascii=False) + "\n").encode("utf-8")


def available_destination(path):
    if os.path.lexists(path):
        raise sample.BuildError("Destination already exists. Choose a new filename.")
    if not path.parent.is_dir():
        raise sample.BuildError("The selected output folder does not exist.")


def commit_new(candidate, output, expected):
    """Use the original Modular+ same-volume, no-replacement commit."""
    temporary = None
    try:
        with tempfile.NamedTemporaryFile(dir=output.parent, prefix=".dt2-verified-", delete=False) as handle:
            temporary = Path(handle.name)
            with candidate.open("rb") as source:
                shutil.copyfileobj(source, handle, 1 << 20)
            handle.flush()
            os.fsync(handle.fileno())
        if sample.sha256_file(temporary) != expected:
            raise sample.BuildError("The staged output failed its integrity check.")
        if os.name == "nt":
            os.rename(temporary, output)
        else:
            os.link(temporary, output)
            temporary.unlink()
        temporary = None
    except FileExistsError as error:
        raise sample.BuildError("The output already exists. Choose a new filename.") from error
    finally:
        if temporary is not None:
            temporary.unlink(missing_ok=True)


def read_selection(path):
    selection = json.loads(Path(path).read_bytes())
    if selection not in EDITION_PARENTS.values():
        raise sample.BuildError("Unknown QoL build parent.")
    return selection


def credits_parent(stock, output):
    root, manifest = sample.checked_resources()
    tool = sample.firmware_tool(root)
    with tempfile.TemporaryDirectory(prefix=".dt2-credits-", dir=output.parent) as folder:
        work = Path(folder)
        original = sample.extract(tool, stock, work / "stock")
        sample.verify_sections(original, manifest, "stock")
        main = bytearray(original[sample.MAIN].read_bytes())
        patches = [row for row in manifest["patches"] if row["owner"] in ("loader", "required attribution")]
        if len(patches) != 3:
            raise sample.BuildError("Unexpected loader or attribution manifest.")
        for row in patches:
            start = row["address"] - sample.MAIN_BASE
            end = start + row["bytes"]
            replacement = bytes.fromhex(row["after"])
            if len(replacement) != row["bytes"] or sample.sha(main[start:end]) != row["before_sha256"]:
                raise sample.BuildError("Attribution patch does not match stock OS 1.17.")
            main[start:end] = replacement
        credit, = (row for row in manifest["modules"] if row["name"] == "credits")
        payload = (root / "assets" / credit["file"]).read_bytes()
        if len(payload) != credit["bytes"] or sample.sha(payload) != credit["sha256"]:
            raise sample.BuildError("The known Credits module differs.")
        # Reuse the already published module and legal notices. Only change its title.
        old_title = b"DT2 SAMPLE EDITING\0"
        if payload.count(old_title) != 1:
            raise sample.BuildError("The Credits title location differs.")
        payload = payload.replace(old_title, b"DT2 QOL".ljust(len(old_title), b"\0"))
        main.extend(struct.pack(">III", len(payload), credit["base"], credit["bss"]))
        main.extend(payload + b"\xff" * 4)
        main_path = work / "credits-main.bin"
        main_path.write_bytes(main)
        sample.run_tool(tool, "-i", stock, "-c", "3", main_path, "-l", "0", "-o", output)
        generated = sample.extract(tool, output, work / "validated")
        if generated[sample.MAIN].read_bytes() != main or any(
            sample.sha256_file(generated[name]) != manifest["sections"][name]["stock_sha256"]
            for name in sample.SECTION_FILES - {sample.MAIN}
        ):
            raise sample.BuildError("The attribution parent failed section verification.")
    return {"sha256": sample.sha256_file(output), "modules": ["credits"], "hardware_tested": False}


def build(stock, output, selection, *, startup_profile=None):
    """Select the exact audited parent for the unchanged QoL overlay."""
    if startup_profile is not None:
        raise sample.BuildError("This release builds the LED OFF editions.")
    if selection == "credits":
        return credits_parent(stock, output)
    if selection == "sample-editing":
        return sample.build_firmware(stock, output)
    raise sample.BuildError("Unknown public QoL edition.")


def build_sample_editing_release(stock, output, report):
    stock, output = Path(stock).resolve(), Path(output).resolve()
    report = Path(report).resolve() if report is not None else output.with_suffix(".json")
    if output.suffix.lower() != ".syx":
        raise sample.BuildError("The output filename must end with .syx.")
    if len({stock, output, report}) != 3:
        raise sample.BuildError("Use different files for the stock input, output and receipt.")
    available_destination(output)
    available_destination(report)
    with tempfile.TemporaryDirectory(prefix=".dt2-sample-release-", dir=output.parent) as folder:
        workspace = Path(folder)
        candidate = workspace / "sample-editing.syx"
        result = sample.build_firmware(stock, candidate)
        result["path"] = result["output_file"] = str(output)
        result["output_sha256"] = result["sha256"]
        result["edition"] = "sample-editing"
        receipt = workspace / "receipt.json"
        receipt.write_bytes(canonical(result))
        commit_new(candidate, output, result["output_sha256"])
        commit_new(receipt, report, sample.sha256_file(receipt))
    return result


def build_release(stock, output, edition, report=None):
    if edition == "sample-editing":
        return build_sample_editing_release(stock, output, report)
    if edition not in EDITION_PARENTS:
        raise sample.BuildError("Choose QoL, Sample Editing, or both.")
    path = HERE / QOL_RESOURCE / "manifest.json"
    if not path.is_file() or sample.sha256_file(path) != QOL_MANIFEST_SHA256:
        raise sample.BuildError("The sealed QoL manifest differs. Extract the original package again.")
    manifest = json.loads(path.read_bytes())
    for relative, expected in manifest["resources"].items():
        if sample.sha256_file(HERE / relative) != expected:
            raise sample.BuildError("A sealed QoL resource differs. Extract the original package again.")
    module_name = "sealed_dt2_qol"
    sys.path.insert(0, str(OVERLAY))
    try:
        spec = importlib.util.spec_from_file_location(module_name, OVERLAY / "build.py")
        overlay = importlib.util.module_from_spec(spec)
        sys.modules[module_name] = overlay
        spec.loader.exec_module(overlay)
    finally:
        sys.path.remove(str(OVERLAY))
    return overlay.build(stock, output, overlay.RUNTIME_FEATURES, EDITION_PARENTS[edition],
                         overlay.Runtime.load(path.parent), report_path=report,
                         source_head=manifest["source_head"])
