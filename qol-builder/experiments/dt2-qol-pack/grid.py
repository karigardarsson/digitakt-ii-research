"""Caller-scoped Digitakt II OS 1.17 Pattern Grid LED overlay."""

from struct import pack, pack_into

BASE = 0x47FDF400
LIMIT = 0x47FE0000
MANAGER = 0x400308E0
MANAGER_TAIL = 0x4003093A
GRID_RETURN = 0x4007038A
PAGE_RETURN = 0x4007004E
WRITER = 0x40134040
WRITER_BODY = 0x40134048
WRITER_ENTRY = bytes.fromhex("4e56 ffec 202e 0008")
KEY_DOWN = 0x4011E150
MICROTIMING = 0x400587BA
PLOCK_COLORS = 1
MICROTIMING_COLORS = 2
PAGE_ACTIVITY = 4
FEATURES = PLOCK_COLORS | MICROTIMING_COLORS | PAGE_ACTIVITY
PLOCK_COLOR = 97
PIANO_COLOR = 133
PAGE_COLOR = 65  # Stock full yellow, visible on the PAGE LEDs in Test Mode.
MIDI_COLOR = 81


def absolute(opcode, address):
    return pack(">HI", opcode, address)


def assemble(features, enabled_address=None, track_pad=None, pattern_pad=None, plock_pad=None):
    """Emit original ColdFire code, with the stock writer ABI at both exits."""
    if features & ~FEATURES or not (features or track_pad or pattern_pad):
        raise ValueError("Select at least one supported QoL feature.")
    code = bytearray()
    labels = {}
    branches = []

    def emit(words):
        code.extend(bytes.fromhex(words))

    def branch(opcode, label):
        branches.append((len(code), label))
        code.extend(pack(">HH", opcode, 0))

    def compare_d0(value):
        code.extend(pack(">HI", 0x0C80, value))

    def call(address):
        code.extend(absolute(0x4EB9, address))

    def set_color(index):
        # ColdFire MOVE.L requires a register between an immediate and d16(SP).
        # D0 is already saved by the adapter and is restored at either exit.
        code.extend(pack(">HIHH", 0x203C, index, 0x2F40, 0x0018))

    def check_switch(bit, skip):
        if enabled_address is not None:
            emit("2039")
            code.extend(pack(">IHH", enabled_address, 0x0800, bit))
            branch(0x6700, skip)

    # The manager has already arbitrated ownership and restored d2–d4/a2.
    # Save the volatile registers before inspecting the renderer's frame.
    emit("4fef fff0 48d7 0303")
    emit("202f 0010")  # native caller
    if pattern_pad is not None:
        compare_d0(0x400F8DD6)  # PatternSelectView, absolute pattern slot in d7
        branch(0x6600, "track")
        emit("2f2f 0018 2f07")  # stock color, then absolute pattern
        call(pattern_pad)
        emit("508f 4a80")
        branch(0x6700, "delegate")
        emit("2f40 0018")
        branch(0x6000, "stock")
        labels["track"] = len(code)
    if track_pad is not None:
        compare_d0(0x4005D71C)  # Piano keyboard row, including stock note overlays
        branch(0x6700, "midi")
        compare_d0(0x4005D8C6)  # ordinary active track
        branch(0x6700, "midi")
        compare_d0(0x40077F86)  # held TRK chooser, 106 for an unselected track
        branch(0x6600, "grid")
        labels["midi"] = len(code)
        emit("2f00 2f2f 001c 2f2f 001c")  # caller, stock color, then logical pad
        call(track_pad)
        emit("4fef 000c 4a80")
        branch(0x6700, "delegate")
        emit("2f40 0018")
        branch(0x6000, "stock")
        labels["grid"] = len(code)
    compare_d0(GRID_RETURN)
    branch(0x6600, "page" if features & PAGE_ACTIVITY else "delegate")
    emit("202f 0018")  # writer palette index
    compare_d0(17)
    branch(0x6600, "delegate")
    emit("4a2f 0058")  # Grid locals +0x30, actual note predicate
    branch(0x6700, "delegate")
    emit("4a2f 0063")  # Grid locals +0x3b, alternate PatternGrid mode
    branch(0x6600, "delegate")
    emit("202f 0014")  # logical LED
    compare_d0(26)
    branch(0x6500, "delegate")
    compare_d0(41)
    branch(0x6200, "delegate")
    emit("5380 2f00")  # subtract one to get the physical key ID
    call(KEY_DOWN)
    emit("588f 4a80")
    branch(0x6600, "delegate")

    if features & MICROTIMING_COLORS:
        check_switch(1, "lock")
        emit("4a8c")  # TrackModel a4
        branch(0x6700, "lock")
        emit("2005")  # d5 is the absolute displayed step, not the pad index
        compare_d0(127)
        branch(0x6200, "lock")
        # Stock 400399f8 resolves PatternModel through TrackModel +0x30,
        # then follows the step's native note index and six-byte note records.
        # A single note needs neither the stock editor's vector nor its sort.
        emit("206c 0030 4a88")
        branch(0x6700, "lock")
        emit("2250 2269 0028 2f08 4e91 588f 4a80")
        branch(0x6700, "lock")
        emit("2040 202c 003c")
        compare_d0(15)
        branch(0x6200, "lock")
        emit("ef88 d085 0680 0000 6000 7370 0a00 4a81")
        branch(0x6B00, "lock")
        emit("0c81 0000 0800")
        branch(0x6400, "lock")
        emit("2001 0680 0000 6800 4a70 0a00")
        branch(0x6A00, "polyphonic")
        emit("2001 d081 d081 d080")  # d0 = index * 6
        emit("7130 0805 0680 0000 0040")  # signed timing to native biased value
        branch(0x6000, "timing_color")
        labels["polyphonic"] = len(code)
        emit("2f05 2f0c")
        call(MICROTIMING)
        emit("508f")
        labels["timing_color"] = len(code)
        emit("0c00 0029")
        branch(0x6500, "lock")
        emit("0c00 0057")
        branch(0x6200, "lock")
        emit("0c00 0040")
        branch(0x6700, "lock")
        set_color(PIANO_COLOR)
        branch(0x6000, "stock")

    labels["lock"] = len(code)
    if features & PLOCK_COLORS:
        check_switch(0, "delegate")
        emit("200b")  # native mode 3 only for a locked note at this site
        compare_d0(3)
        branch(0x6600, "delegate")
        if plock_pad is None:
            set_color(PLOCK_COLOR)
        else:
            call(plock_pad)
            emit("2f40 0018")
        branch(0x6000, "stock")
    else:
        branch(0x6000, "delegate")

    if features & PAGE_ACTIVITY:
        labels["page"] = len(code)
        compare_d0(PAGE_RETURN)
        branch(0x6600, "delegate")
        check_switch(2, "delegate")
        emit("202f 0018")
        compare_d0(10)  # available, non-selected stock PAGE color
        branch(0x6600, "delegate")
        emit("2007 5380 b084")  # d7 is page + 1, d4 is the playing page
        branch(0x6700, "delegate")
        compare_d0(7)
        branch(0x6200, "delegate")
        emit("b0af 0058")  # page count in this exact native renderer frame
        branch(0x6400, "delegate")

        emit("4fef fff0 48d7 041c 2400")
        emit("246f 0094")  # native view at renderer locals +0x5c
        emit("4a8a")
        branch(0x6700, "page_empty")
        emit("2f2a 0080")
        call(0x4004ABB8)  # selected track
        emit("588f 2600")
        compare_d0(15)
        branch(0x6200, "page_empty")
        emit("2f2a 0074")
        call(0x400428EA)  # current live pattern
        emit("588f 2800 4a80")
        branch(0x6700, "page_empty")
        emit("2f03 2f04")
        call(0x4003F304)  # same TrackModel as PatternGrid
        emit("508f 2440")
        emit("2f03 2f04")
        call(0x4003F328)  # shared or per-track pattern length
        emit("508f 2800")
        compare_d0(128)
        branch(0x6200, "page_empty")
        emit("e98a b484")  # start = page * 16
        branch(0x6400, "page_empty")
        emit("2602 0683 0000 0010 b684")
        branch(0x6300, "page_end")
        emit("2604")
        labels["page_end"] = len(code)
        emit("2052 2068 0028 2f0a 4e90 588f 4a80")
        branch(0x6700, "page_empty")
        emit("2040 d1c2 d1c2")
        labels["page_step"] = len(code)
        emit("0828 0000 0001")  # occupied flag shared by note and lock trigs
        branch(0x6600, "page_occupied")
        emit("5488 5282 b483")
        branch(0x6500, "page_step")
        labels["page_empty"] = len(code)
        emit("4cd7 041c 4fef 0010")
        branch(0x6000, "delegate")
        labels["page_occupied"] = len(code)
        emit("4cd7 041c 4fef 0010")
        set_color(PAGE_COLOR)

    # Only changed QoL claims use the stock writer directly. This keeps exact
    # factory color when an optional theme targets the same LEDs.
    labels["stock"] = len(code)
    emit("4cd7 0303 4fef 0010")
    code.extend(WRITER_ENTRY)
    code.extend(absolute(0x4EF9, WRITER_BODY))
    labels["delegate"] = len(code)
    emit("4cd7 0303 4fef 0010")
    code.extend(absolute(0x4EF9, WRITER))

    for offset, label in branches:
        pack_into(">h", code, offset + 2, labels[label] - (offset + 2))
    code.extend(bytes(-len(code) % 4))
    return bytes(code)
