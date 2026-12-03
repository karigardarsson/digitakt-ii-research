/* AGPL-3.0-or-later. Submit through the native pattern queue and adopt on its sequencer tick. */

#include "runtime_ui.h"

extern volatile Word qol_enabled;
extern void native_submit_patterns(const Word *descriptors, int count);
extern void native_audio_cleanup(void);
extern void native_midi_cleanup(void);

enum { DIRECT_JUMP = 1u << 17, NO_PENDING = -1 };
volatile int qol_pending_jump = NO_PENDING;

#define NATIVE_WORD(address) (*(volatile Word *)(address))

static int direct_allowed(void)
{
    return (qol_enabled & DIRECT_JUMP) && NATIVE_WORD(0x43164f94) == 1 &&
        NATIVE_WORD(0x4316513c) == 0x402a1bf8 && NATIVE_WORD(0x43165140) == 0x402a1bf8 &&
        NATIVE_WORD(0x402b6800) == 1 &&
        !NATIVE_WORD(0x429368c2) && !NATIVE_WORD(0x429368c6) &&
        !(NATIVE_WORD(0x4293692e) & 1) &&
        !NATIVE_WORD(0x431650e0) && !NATIVE_WORD(0x431650dc) && !NATIVE_WORD(0x43165128);
}

static int native_descriptor(const Word *descriptor)
{
    const Word pattern = descriptor[0];
    if (pattern < 0x41776cb8 || pattern >= 0x426532b8) return NO_PENDING;
    const Word offset = pattern - 0x41776cb8;
    const Word slot = offset / 0x1db8c;
    if (offset != slot * 0x1db8c || descriptor[1] != 0x426532b8 + 0x5574 * slot ||
        NATIVE_WORD(pattern + 0x1db88) != slot) return NO_PENDING;
    return (int)slot;
}

void qol_submit_patterns(const Word *descriptors, int count)
{
    qol_pending_jump = NO_PENDING;
    native_submit_patterns(descriptors, count);
    if (count == 1 && direct_allowed() && NATIVE_WORD(0x43158f90) == 1 &&
        NATIVE_WORD(0x43158f8c) == (Word)NO_PENDING && descriptors[0] != NATIVE_WORD(0x4316501c))
        qol_pending_jump = native_descriptor(descriptors);
}

void qol_try_pattern_jump(void)
{
    const int slot = qol_pending_jump;
    qol_pending_jump = NO_PENDING;
    if (slot == NO_PENDING || !direct_allowed() || NATIVE_WORD(0x43158f90) != 1 ||
        NATIVE_WORD(0x43158f8c) != (Word)NO_PENDING) return;
    const Word pattern = NATIVE_WORD(0x43158f94);
    const Word kit = NATIVE_WORD(0x43158f98);
    if (pattern != 0x41776cb8 + 0x1db8c * (Word)slot ||
        kit != 0x426532b8 + 0x5574 * (Word)slot || pattern == NATIVE_WORD(0x4316501c)) return;
    native_audio_cleanup();
    native_midi_cleanup();
    NATIVE_WORD(0x43158f8c) = 0;
    NATIVE_WORD(0x431650d0) = pattern;
    NATIVE_WORD(0x431650d4) = kit;
    NATIVE_WORD(0x431650d8) = 1;
    NATIVE_WORD(0x431650dc) = 1;
}
