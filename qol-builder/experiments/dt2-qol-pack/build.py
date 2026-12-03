"""Private stock-input build for the Digitakt II QoL development checkpoint."""

import argparse
from dataclasses import dataclass
import json
from pathlib import Path
import re
import shutil
from struct import pack, pack_into, unpack_from
import subprocess
import sys
from tempfile import TemporaryDirectory

import grid

CORE = Path(__file__).resolve().parents[2]
BACKEND = CORE if getattr(sys, "frozen", False) else CORE.parent / "sample-editing/source/builder-source"
sys.path[:0] = [str(CORE), str(BACKEND)]
import builder_core as sample
import modular_plus

MAIN_BASE = sample.MAIN_BASE
MAIN_END = 0x4031FF60
LOADER_ENTRY = 0x4000053E
MAIN_STAGE = 0x40400000
NOR_CONTAINER_LIMIT = 0x300000
PERSONALIZE_BUILD_EXIT = 0x4009E2A2
PERSONALIZE_BUILD_EPILOGUE = bytes.fromhex("4cef7c7c00184fef00804e75")
RUNTIME_BASE = 0x47FD8000
HEADER_TITLE_CALL = 0x400637A0
PATTERN_SELECT_DRAW_SLOT = 0x40217310
ENCODER_DELTA_CALL = 0x4006CC62
VALUE_FORMATTER = 0x400C8952
FEATURES = {
    "plock-colors": grid.PLOCK_COLORS,
    "microtiming-colors": grid.MICROTIMING_COLORS,
    "page-activity": grid.PAGE_ACTIVITY,
}
RUNTIME_FEATURES = {
    **FEATURES,
    "next-pattern-name": 8,
    "next-pattern-preview": 16,
    "encoder-fine-mode": 32,
    "midi-activity": 64,
    "safe-clear": 128,
    "safe-paste": 256,
    "real-units": 512,
    "smart-clipboard": 1024,
    "active-lfo": 2048,
    "pattern-colors": 4096,
    "track-colors": 8192,
    "track-labels": 16384,
    "dirty-pattern": 32768,
    "modified-parameter-dot": 65536,
    "direct-pattern-jump": 131072,
}
# The full locked frame, manager, raw writer body, key lookup and timing getter.
RUNTIME_GUARDS = (
    (0x4006FC6E, 0x7D6),
    (grid.MANAGER, 0x6A),
    (grid.WRITER_BODY, 0xA3),
    (grid.KEY_DOWN, 0x32),
    (grid.MICROTIMING, 0xE0),
    (0x400399F8, 0xFA),
    (0x4003F304, 0xAA),
    (0x4004ABB8, 0x2E),
    (0x400428EA, 0x36),
    (0x40133F14, 0x12C),
    (0x40220038, 402 * 3),
)


def read_at(main, address, count):
    start = address - MAIN_BASE
    return main[start:start + count]


def replace(main, address, before, after):
    start = address - MAIN_BASE
    if len(after) != len(before) or read_at(main, address, len(before)) != before:
        raise sample.BuildError(f"Unexpected bytes at 0x{address:08x}.")
    main[start:start + len(after)] = after


def segments(main):
    position = MAIN_END - MAIN_BASE
    rows = []
    while position + 4 <= len(main):
        (size,) = unpack_from(">I", main, position)
        if size == 0xFFFFFFFF and position + 4 == len(main):
            return rows
        if size == 0 or size % 4 or position + 12 + size > len(main):
            break
        address, bss = unpack_from(">II", main, position + 4)
        end = address + size + bss
        if address % 4 or bss % 4 or not 0x47E8B000 <= address < end <= grid.LIMIT:
            raise sample.BuildError(f"Unexpected module range at 0x{address:08x}.")
        if any(address < old + len(data) + other_bss and old < end
               for old, other_bss, data in rows):
            raise sample.BuildError("Overlapping modules in the selected parent.")
        position += 12
        rows.append((address, bss, bytes(main[position:position + size])))
        position += size
    raise sample.BuildError("Unexpected segment chain or trailing data.")


@dataclass(frozen=True)
class Runtime:
    payload: bytes
    symbols: dict
    compiler: str

    @classmethod
    def load(cls, folder):
        folder = Path(folder)
        payload = (folder / "runtime.bin").read_bytes()
        symbols = {}
        for line in (folder / "runtime.symbols").read_text().splitlines():
            fields = line.split()
            if len(fields) == 3:
                address, _, name = fields
                symbols[name] = int(address, 16)
        if (not payload or len(payload) % 4 or len(payload) > grid.BASE - RUNTIME_BASE
                or symbols.get("qol_personalize_finish") != RUNTIME_BASE):
            raise sample.BuildError("Unexpected QoL native module placement.")
        for name, expected in (("qol_enabled", 0), ("qol_available", sum(RUNTIME_FEATURES.values()))):
            data = symbols.get(name, 0) - RUNTIME_BASE
            if (data < 0 or data % 4 or data + 4 > len(payload)
                    or unpack_from(">I", payload, data)[0] != expected):
                raise sample.BuildError("Unexpected QoL native settings layout.")
        sizes = dict((fields[0], int(fields[1]))
                     for line in (folder / "runtime.size").read_text().splitlines()
                     if (fields := line.split()) and fields[0] in (".data", ".bss"))
        if sizes.get(".bss", 0):
            raise sample.BuildError("The native settings module should only use initialized storage.")
        return cls(payload, symbols, (folder / "compiler.txt").read_text().splitlines()[0])

    def for_features(self, mask, formatter_limit):
        payload = bytearray(self.payload)
        pack_into(">I", payload, self.symbols["qol_enabled"] - RUNTIME_BASE, 0)
        pack_into(">I", payload, self.symbols["qol_available"] - RUNTIME_BASE, mask)
        pack_into(">I", payload, self.symbols["qol_formatter_limit"] - RUNTIME_BASE, formatter_limit)
        return bytes(payload)


def patch_main(stock, parent, manifest, mask, runtime=None):
    if sample.sha(stock) != manifest["stock_main_sha256"]:
        raise sample.BuildError("Stock MAIN identity mismatch.")
    for address, size in RUNTIME_GUARDS:
        if read_at(parent, address, size) != read_at(stock, address, size):
            raise sample.BuildError(f"Existing owner changed runtime at 0x{address:08x}.")

    main = bytearray(parent)
    loader = [row for row in manifest["patches"] if row["owner"] == "loader"]
    blob = next(bytes.fromhex(row["after"]) for row in loader if row["address"] != LOADER_ENTRY)
    if len(main) == len(stock):
        if parent != stock:
            raise sample.BuildError("Unrecognized parent without the segment loader.")
        for row in loader:
            address, size = row["address"], row["bytes"]
            original = read_at(main, address, size)
            if sample.sha(original) != row["before_sha256"]:
                raise sample.BuildError("Stock loader guard mismatch.")
            replace(main, address, original, bytes.fromhex(row["after"]))
        main.extend(b"\xff" * 4)
    else:
        hook = read_at(main, LOADER_ENTRY, 8)
        if (hook[:2] != b"\x4e\xb9" or hook[6:] != b"\x4e\x71"
                or read_at(main, unpack_from(">I", hook, 2)[0], len(blob)) != blob):
            raise sample.BuildError("Unrecognized existing reset loader.")
    old = segments(main)
    payload = b""
    additions = []
    midi_enabled = bool(runtime and mask & RUNTIME_FEATURES["midi-activity"])
    pattern_enabled = bool(runtime and mask & RUNTIME_FEATURES["pattern-colors"])
    if mask & grid.FEATURES or runtime:
        payload = grid.assemble(mask & grid.FEATURES,
                                runtime.symbols["qol_enabled"] if runtime else None,
                                runtime.symbols["qol_track_pad"] if runtime else None,
                                runtime.symbols["qol_pattern_pad"] if pattern_enabled else None,
                                runtime.symbols["qol_plock_pad"] if runtime and mask & grid.PLOCK_COLORS else None)
        additions.append((grid.BASE, 0, payload))
        replace(main, grid.MANAGER_TAIL, grid.absolute(0x4EF9, grid.WRITER),
                grid.absolute(0x4EF9, grid.BASE))
    if runtime:
        formatter_limit = 275
        for address, count in ((0x4015860A, 0x48A), (0x4012F16A, 0x64), (0x4021DD90, 80), (0x4011A986, 10)):
            if read_at(main, address, count) != read_at(stock, address, count):
                raise sample.BuildError(f"Existing owner changed a color preference dependency at 0x{address:08x}.")
        for address, count in ((0x4021DE2C, 20), (0x40119FF0, 10), (0x4011A584, 12), (0x4011B15E, 28)):
            if read_at(main, address, count) != read_at(stock, address, count):
                raise sample.BuildError(f"Existing owner changed a color menu LED dependency at 0x{address:08x}.")
        for address, count in ((0x400A618C, 6), (0x400A5A78, 0x42)):
            if read_at(main, address, count) != read_at(stock, address, count):
                raise sample.BuildError(f"Stock Personalize path changed at 0x{address:08x}.")
        replace(main, PERSONALIZE_BUILD_EXIT, PERSONALIZE_BUILD_EPILOGUE,
                grid.absolute(0x4EF9, runtime.symbols["qol_personalize_finish"]) + b"\x4e\x71" * 3)
        if mask & RUNTIME_FEATURES["next-pattern-name"]:
            if read_at(main, 0x4004AEEA, 0x32) != read_at(stock, 0x4004AEEA, 0x32):
                raise sample.BuildError("Existing owner changed the MainView pending Pattern getter.")
            replace(main, HEADER_TITLE_CALL, grid.absolute(0x4EB9, 0x4003F0F8),
                    grid.absolute(0x4EB9, runtime.symbols["qol_header_title_hook"]))
        if mask & RUNTIME_FEATURES["next-pattern-preview"]:
            replace(main, PATTERN_SELECT_DRAW_SLOT, pack(">I", 0x400F9546),
                    pack(">I", runtime.symbols["qol_pattern_preview"]))
        if mask & RUNTIME_FEATURES["direct-pattern-jump"]:
            for address, size in ((0x400D7B92, 0x51E), (0x4002D546, 22), (0x4012C01E, 64),
                                  (0x400D7712, 0xBC), (0x400F8856, 0x158), (0x400F89FA, 0x146),
                                  (0x40138F64, 16), (0x4011EEA8, 0x1E6)):
                if read_at(main, address, size) != read_at(stock, address, size):
                    raise sample.BuildError(f"Existing owner changed the jump scheduler at 0x{address:08x}.")
            for address in (0x400F8912, 0x400F8AE4):
                replace(main, address, grid.absolute(0x4EB9, 0x400D7712),
                        grid.absolute(0x4EB9, runtime.symbols["qol_submit_patterns"]))
            replace(main, 0x400D7C66, bytes.fromhex("4ab943158f84"),
                    grid.absolute(0x4EB9, runtime.symbols["qol_jump_tick_hook"]))
        if mask & RUNTIME_FEATURES["encoder-fine-mode"]:
            for address, size in ((0x4006CC16, 0x56), (0x40111CB2, 0x190)):
                if read_at(main, address, size) != read_at(stock, address, size):
                    raise sample.BuildError(f"Existing owner changed the encoder path at 0x{address:08x}.")
            replace(main, ENCODER_DELTA_CALL, grid.absolute(0x4EB9, 0x40111CDA),
                    grid.absolute(0x4EB9, runtime.symbols["qol_encoder_delta"]))
        if read_at(main, 0x4005D5C8, 0x354) != read_at(stock, 0x4005D5C8, 0x354):
            raise sample.BuildError("Existing owner changed the stock keyboard LED path.")
        if midi_enabled:
            for address, size in ((0x4012BC74, 0x46), (0x4012CD18, 0x138)):
                if read_at(main, address, size) != read_at(stock, address, size):
                    raise sample.BuildError(f"Existing owner changed the MIDI activity path at 0x{address:08x}.")
            for address, previous, opcode, hook in (
                (0x4011DF50, "52b947ddec1c", 0x4EB9, "qol_midi_tick_hook"),
                (0x4012C5BA, "13c044e26650", 0x4EB9, "qol_midi_batch_hook"),
                (0x4012C3AE, "73b944e26650", 0x4EF9, "qol_midi_stage_hook"),
                (0x4012D382, "4ebae8f0508f", 0x4EF9, "qol_midi_flush_hook"),
            ):
                replace(main, address, bytes.fromhex(previous), grid.absolute(opcode, runtime.symbols[hook]))
        if mask & RUNTIME_FEATURES["safe-clear"]:
            replace(main, 0x401F90B0, pack(">I", 0x4006FB8A), pack(">I", runtime.symbols["qol_clear_track"]))
            for address in (0x40064278, 0x400F93E6):
                replace(main, address, grid.absolute(0x4EB9, 0x400442F0),
                        grid.absolute(0x4EB9, runtime.symbols["qol_undo_patterns"]))
            for address in (0x400642B4, 0x400F9406):
                replace(main, address, grid.absolute(0x4EB9, 0x4004A324),
                        grid.absolute(0x4EB9, runtime.symbols["qol_pattern_edit_hook"]))
        if mask & RUNTIME_FEATURES["safe-paste"]:
            replace(main, 0x401F90B4, pack(">I", 0x4006FAA6), pack(">I", runtime.symbols["qol_paste_track"]))
            for address in (0x400641CE, 0x400F94D6):
                replace(main, address, grid.absolute(0x4EB9, 0x400442F0),
                        grid.absolute(0x4EB9, runtime.symbols["qol_undo_patterns"]))
            for address in (0x40064204, 0x400F94EE):
                replace(main, address, grid.absolute(0x4EB9, 0x4004A572),
                        grid.absolute(0x4EB9, runtime.symbols["qol_pattern_edit_hook"]))
            for address, native in ((0x40071048, 0x40057B90), (0x400710D6, 0x4005A1E0)):
                replace(main, address, grid.absolute(0x4EB9, native),
                        grid.absolute(0x4EB9, runtime.symbols["qol_cell_paste_hook"]))
            replace(main, 0x4006C62A, grid.absolute(0x4EB9, 0x400495DC),
                    grid.absolute(0x4EB9, runtime.symbols["qol_parameter_paste_hook"]))
            for address, native in ((0x40077C8C, 0x40035168), (0x40077DC4, 0x4003860E)):
                replace(main, address, grid.absolute(0x4EB9, native),
                        grid.absolute(0x4EB9, runtime.symbols["qol_setup_paste_hook"]))
            replace(main, 0x40077E24, bytes.fromhex("487800012f0b2f0a4ebaf6cc4fef000c"),
                    grid.absolute(0x4EB9, runtime.symbols["qol_convert_paste_hook"]) + bytes.fromhex("4e71") * 5)
            replace(main, 0x40082D38, bytes.fromhex("4e56ff6448d73c7c"),
                    grid.absolute(0x4EF9, runtime.symbols["qol_paste_song_row"]) + bytes.fromhex("4e71"))
        if mask & (RUNTIME_FEATURES["safe-paste"] | RUNTIME_FEATURES["smart-clipboard"]):
            replace(main, 0x40082880, grid.absolute(0x4EB9, 0x401B773E),
                    grid.absolute(0x4EB9, runtime.symbols["qol_copy_song_row"]))
        if mask & (RUNTIME_FEATURES["safe-clear"] | RUNTIME_FEATURES["safe-paste"] | RUNTIME_FEATURES["smart-clipboard"]):
            replace(main, 0x4021CBAC, pack(">I", 0x401102C2), pack(">I", runtime.symbols["qol_clipboard_set"]))
        if mask & RUNTIME_FEATURES["real-units"]:
            for address, size in ((0x4002D744, 8), (0x4002E90A, 28), (0x4013961E, 0x13C),
                                  (0x40045582, 0x8C)):
                if read_at(main, address, size) != read_at(stock, address, size):
                    raise sample.BuildError(f"Existing owner changed the physical-unit input at 0x{address:08x}.")
            stock_formatter = read_at(stock, VALUE_FORMATTER, 0x37)
            parent_formatter = read_at(main, VALUE_FORMATTER, 0x37)
            formatter_limit = unpack_from(">I", parent_formatter, 6)[0]
            table = unpack_from(">I", parent_formatter, 24)[0]
            expected = bytearray(stock_formatter)
            pack_into(">I", expected, 6, formatter_limit)
            pack_into(">I", expected, 24, table)
            if parent_formatter != expected or (formatter_limit, table) not in (
                    (275, 0x4020F59C), (280, 0x47E8C82C)):
                raise sample.BuildError("Existing formatter has an unsupported native dispatch layout.")
            table_data = None
            if table != 0x4020F59C:
                for start, _, payload_bytes in old:
                    if start <= table and table + formatter_limit * 60 <= start + len(payload_bytes):
                        table_data = payload_bytes[table - start:table - start + formatter_limit * 60]
                        break
                if table_data is None:
                    raise sample.BuildError("Extended formatter descriptor table is outside the installed modules.")
            for code in (202, 212, 221, 230, 239, 248):
                offset = code * 60 + 0x34
                callback = (read_at(main, table + offset, 4) if table_data is None
                            else table_data[offset:offset + 4])
                if callback != pack(">I", 0x400E177C):
                    raise sample.BuildError(f"Existing owner changed the native sample tune formatter for ID {code}.")
            replace(main, VALUE_FORMATTER, parent_formatter[:10],
                    grid.absolute(0x4EF9, runtime.symbols["qol_format_value"]) + bytes.fromhex("4e714e71"))
        saved_features = RUNTIME_FEATURES["dirty-pattern"] | RUNTIME_FEATURES["modified-parameter-dot"]
        if mask & (RUNTIME_FEATURES["active-lfo"] | RUNTIME_FEATURES["modified-parameter-dot"]):
            for table, native in ((0x401EDC98, 0x40016EAC), (0x401F879C, 0x4006B0B0), (0x401F9824, 0x4007480A),
                                  (0x401F9680, 0x40073896), (0x401F9988, 0x40074EC4),
                                  (0x401F81F0, 0x4006833A), (0x401F9C8C, 0x400763AC)):
                replace(main, table + 16, pack(">I", native), pack(">I", runtime.symbols["qol_draw_parameters"]))
        replace(main, 0x401F7AEC, pack(">I", 0x4011AFD2), pack(">I", runtime.symbols["qol_saved_tick"]))
        if mask & saved_features:
            for address, original, hook in (
                    (0x4004386A, 0x40130800, "qol_store_project_record"),
                    (0x40047FAC, 0x40130800, "qol_store_project_record"),
                    (0x400F4DD0, 0x40130BAE, "qol_store_full_project")):
                replace(main, address, grid.absolute(0x4EB9, original),
                        grid.absolute(0x4EB9, runtime.symbols[hook]))
        if mask & (RUNTIME_FEATURES["dirty-pattern"] | RUNTIME_FEATURES["track-labels"]):
            replace(main, 0x401F7AD0, pack(">I", 0x4006318A), pack(">I", runtime.symbols["qol_draw_dirty"]))
        if pattern_enabled and read_at(main, 0x400F8B40, 0x2AA) != read_at(stock, 0x400F8B40, 0x2AA):
            raise sample.BuildError("Existing owner changed the PatternSelectView LED caller.")
        if read_at(main, 0x40077F4A, 0x46) != read_at(stock, 0x40077F4A, 0x46):
            raise sample.BuildError("Existing owner changed the held TRK selector LED caller.")
        if mask & RUNTIME_FEATURES["track-labels"]:
            replace(main, 0x40063596, grid.absolute(0x4EB9, 0x40113DC8),
                    grid.absolute(0x4EB9, runtime.symbols["qol_draw_track_name"]))
        additions.append((RUNTIME_BASE, 0, runtime.for_features(mask, formatter_limit)))
    main[-4:] = b"".join(pack(">III", len(data), address, bss) + data
                         for address, bss, data in additions) + b"\xff" * 4
    if segments(main) != old + additions:
        raise sample.BuildError("The new segment chain changed an existing module.")
    return bytes(main), payload


def build(stock, output, feature_names, selection=None, runtime=None, *, startup_profile=None,
          report_path=None, source_head=None, plan=None):
    stock, output = Path(stock).resolve(), Path(output).absolute()
    report = Path(report_path).absolute() if report_path is not None else output.with_suffix(".json")
    if output == report:
        raise sample.BuildError("Report and firmware need separate output paths.")
    output.parent.mkdir(parents=True, exist_ok=True)
    modular_plus.available_destination(output)
    modular_plus.available_destination(report)
    if stock.suffix.lower() != ".syx" or output.suffix.lower() != ".syx":
        raise sample.BuildError("Use .syx paths for stock input and firmware output.")
    if sample.sha256_file(stock) != sample.STOCK_SHA256:
        raise sample.BuildError("The input must be exact stock Digitakt II OS 1.17.")
    feature_names = tuple(dict.fromkeys(feature_names))
    choices = RUNTIME_FEATURES if runtime else FEATURES
    if not feature_names or any(name not in choices for name in feature_names):
        raise sample.BuildError("Select features supported by the selected runtime.")
    mask = sum(choices[name] for name in feature_names)
    root, manifest = sample.checked_resources()
    tool = sample.firmware_tool(root)

    with TemporaryDirectory(prefix=".dt2-qol-", dir=output.parent) as tmp:
        workspace = Path(tmp)
        frozen = workspace / "stock.syx"
        shutil.copyfile(stock, frozen)
        if sample.sha256_file(frozen) != sample.STOCK_SHA256:
            raise sample.BuildError("Stock input changed while being read.")
        original = sample.extract(tool, frozen, workspace / "stock")
        sample.verify_sections(original, manifest, "stock")
        parent = frozen
        parent_report = None
        if selection is not None:
            parent = workspace / "modular-plus.syx"
            parent_report = modular_plus.build(frozen, parent, selection, startup_profile=startup_profile)
        parent_parts = original if parent == frozen else sample.extract(tool, parent, workspace / "parent")
        parent_main = parent_parts[sample.MAIN].read_bytes()
        modified, payload = patch_main(original[sample.MAIN].read_bytes(), parent_main, manifest, mask, runtime)
        main_path = workspace / "main.bin"
        main_path.write_bytes(modified)
        candidate = workspace / "qol.syx"
        sample.run_tool(tool, "-i", parent, "-c", "3", main_path, "-l", "0", "-o", candidate)
        summary = sample.run_tool(tool, "-i", candidate)
        if not all(term in summary for term in (
                "device    : Digitakt II (0x14)", "version   : 1.17",
                "container : ELE3", "checksums : ok")):
            raise sample.BuildError("Output container failed integrity validation.")
        container_size = re.search(r"container\s*:\s*ELE3,\s*(\d+)\s*B", summary)
        if not container_size or int(container_size[1]) > NOR_CONTAINER_LIMIT:
            raise sample.BuildError("Output exceeds or could not verify the NOR container limit.")
        final = sample.extract(tool, candidate, workspace / "final")
        if final[sample.MAIN].read_bytes() != modified:
            raise sample.BuildError("Repacked MAIN differs.")
        if any(final[name].read_bytes() != parent_parts[name].read_bytes()
               for name in sample.SECTION_FILES - {sample.MAIN}):
            raise sample.BuildError("A non-MAIN section changed unexpectedly.")
        clearance = MAIN_STAGE - MAIN_BASE - len(modified)
        if clearance < 0:
            raise sample.BuildError("MAIN exceeds the documented disjoint boot staging window.")
        head = source_head or subprocess.check_output(
            ["git", "-C", str(CORE), "rev-parse", "HEAD"], text=True).strip()
        receipt = dict(
            status=("18-feature QoL image, hardware untested"
                    if runtime and set(feature_names) == set(RUNTIME_FEATURES)
                    else "selected QoL features, hardware untested"),
            source_head=head, source_is_local_overlay=True,
            source_sha256={name: sample.sha256_file(Path(__file__).with_name(name))
                           for name in ("build.py", "grid.py")},
            output_file=str(output), output_sha256=sample.sha256_file(candidate),
            stock_sha256=sample.STOCK_SHA256, parent_sha256=sample.sha256_file(parent),
            composer_version=modular_plus.CORE_VERSION, parent_build=parent_report,
            main_sha256=sample.sha(modified), native_module_sha256=sample.sha(payload),
            native_module_base=grid.BASE, native_module_bytes=len(payload), native_bss_bytes=0,
            nor_container_bytes=int(container_size[1]), main_stage_clearance_bytes=clearance,
            five_other_sections_exact_parent=True,
            features=feature_names, hardware_tested=False,
        )
        if runtime:
            installed = next(data for address, _, data in segments(modified) if address == RUNTIME_BASE)
            receipt["runtime_options"] = dict(
                initialized_bytes=len(installed), bss_bytes=0,
                symbols=runtime.symbols, compiler=runtime.compiler,
                payload_sha256=sample.sha(installed),
                formatter_descriptors=unpack_from(">I", installed,
                    runtime.symbols["qol_formatter_limit"] - RUNTIME_BASE)[0],
                initial_enabled_mask=0,
                sources={name: sample.sha256_file(Path(__file__).with_name(name))
                         for name in ("runtime_menu.c", "runtime_midi.c", "runtime_confirm.c", "runtime_clipboard.c", "runtime_marks.c",
                                      "runtime_colors.c", "runtime_names.c", "runtime_saved.c", "runtime_jump.c",
                                      "runtime_palette.c", "runtime_ui.h", "runtime_hooks.S", "runtime.ld", "compile_runtime.sh")},
                writes_settings_to_device_storage=["feature-switches", "piano-color", "piano-c-color", "plock-color", "pattern-colors", "track-colors"],
            )
        if plan is not None:
            receipt["plan"] = plan
        staged_report = workspace / "receipt.json"
        staged_report.write_bytes(modular_plus.canonical(receipt))
        modular_plus.commit_new(candidate, output, receipt["output_sha256"])
        modular_plus.commit_new(staged_report, report, sample.sha256_file(staged_report))
        return receipt


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--stock", required=True, type=Path)
    parser.add_argument("--output", required=True, type=Path)
    parser.add_argument("--selection", type=Path)
    parser.add_argument("--runtime", type=Path, help="Compiled native settings module directory")
    parser.add_argument("--feature", action="append", choices=RUNTIME_FEATURES)
    args = parser.parse_args()
    choice = modular_plus.read_selection(args.selection) if args.selection else None
    result = build(args.stock, args.output, args.feature or (RUNTIME_FEATURES if args.runtime else FEATURES), choice,
                   Runtime.load(args.runtime) if args.runtime else None)
    print(result["output_sha256"], result["output_file"], flush=True)
