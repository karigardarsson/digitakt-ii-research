/* AGPL-3.0-or-later. Native Digitakt II OS 1.17 MIDI activity. */

typedef unsigned int Word;

extern volatile Word qol_enabled;
extern void midi_send(unsigned length, const unsigned char *buffer);

enum { MIDI_ACTIVITY = 64, TRACKS = 16, PULSE_TICKS = 18, INVALID_BATCH = 0x10000 };

/* The stock worker owns the batch. Aligned 32-bit reads and writes are
   shared with the 100 Hz panel callback and the foreground LED renderer. */
volatile Word qol_midi_clock = 1;
Word qol_midi_pending __attribute__((section(".data"))) = 0;
static volatile Word last_note[TRACKS] __attribute__((section(".data"))) = {0};

void qol_midi_stage(Word return_pc, unsigned length, const unsigned char *bytes, unsigned track)
{
    unsigned offset = *(volatile unsigned char *)0x44e26650;
    // The stock length field wraps after 255. Do not attribute a truncated batch.
    if (length > 255 - offset) {
        qol_midi_pending = INVALID_BATCH;
    } else if (return_pc == 0x4012ce48 && length == 3 && track < TRACKS
               && (bytes[0] & 0xf0) == 0x90 && bytes[2] && !(bytes[2] & 0x80)) {
        qol_midi_pending |= 1u << track;
    }
}

void qol_midi_flush(unsigned length, const unsigned char *bytes)
{
    const Word pending = qol_midi_pending;
    if (!(qol_enabled & MIDI_ACTIVITY) || !pending || pending & INVALID_BATCH) {
        midi_send(length, bytes);
        return;
    }
    const Word ports = *(volatile Word *)0x44e3b9e0;
    const Word usb_before = *(volatile Word *)0x409659e0;
    midi_send(length, bytes);
    // DIN waits for ring capacity. USB only moves the ring writer after
    // packet admission and can return early when its endpoint is unavailable.
    if ((ports & 1) || ((ports & 2) && usb_before != *(volatile Word *)0x409659e0)) {
        const Word now = qol_midi_clock;
        for (unsigned track = 0; track < TRACKS; ++track)
            if (pending & (1u << track)) last_note[track] = now;
    }
}

int qol_midi_pad(unsigned logical, unsigned color)
{
    const unsigned track = logical - 26;
    if (track >= TRACKS || color <= 1 || !(qol_enabled & MIDI_ACTIVITY)) return 0;
    const Word started = last_note[track];
    return started && qol_midi_clock - started < PULSE_TICKS;
}
