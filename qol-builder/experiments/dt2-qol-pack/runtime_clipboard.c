/* AGPL-3.0-or-later. Observe installed stock copy slots without owning them. */

#include "runtime_ui.h"

extern void *current_project(void);
extern void *current_track(void *project);
extern void *transport_model(void);
extern int active_pattern(void *transport);
extern int native_sprintf(char *dest, const char *format, ...);
extern volatile Word qol_available;

enum { SMART_CLIPBOARD = 1024 };

static struct {
    const Word *copy;
    const char *type;
    int pattern;
    int track;
    int page;
} source __attribute__((section(".data"))) = {0};

static const Word *song_copy __attribute__((section(".data"))) = 0;
static unsigned song_row __attribute__((section(".data"))) = 0;

void qol_paste_source(char *label, const Word *copy, int song)
{
    if (song && copy && copy == song_copy) {
        native_sprintf(label, "FROM ROW %u", song_row + 1);
        return;
    }
    if (song || !copy || copy != source.copy || !source.type) {
        native_sprintf(label, "FROM CLIPBOARD");
        return;
    }
    const unsigned slot = source.pattern;
    const unsigned track = source.track;
    const unsigned page = source.page;
    if (slot < 128 && track < 16 && page < 8)
        native_sprintf(label, "FROM %c%02u T%02u P%u", 'A' + (slot >> 4), 1 + (slot & 15), track + 1, page + 1);
    else if (slot < 128 && track < 16)
        native_sprintf(label, "FROM %c%02u T%02u", 'A' + (slot >> 4), 1 + (slot & 15), track + 1);
    else if (slot < 128)
        native_sprintf(label, "FROM %c%02u", 'A' + (slot >> 4), 1 + (slot & 15));
    else
        native_sprintf(label, "FROM %s", source.type);
}

void qol_observe_song_copy(const Word *copy)
{
    if (!(qol_available & SMART_CLIPBOARD)) return;
    if (copy && copy[0] == 0x401fbe04 && copy[1] < 256) {
        song_copy = copy;
        song_row = copy[1];
    }
}

void qol_observe_copy(const Word *copy)
{
    if (!(qol_available & SMART_CLIPBOARD)) return;
    if (copy) song_copy = 0;
    source.copy = copy;
    source.type = 0;
    source.pattern = source.track = source.page = -1;
    if (!copy) return;
    switch (copy[0]) {
    case 0x401f4588:
        source.type = "PATTERN";
        source.pattern = copy[0x23104 / 4];
        return;
    case 0x401f4598: source.type = "PATTERNS"; return;
    case 0x401f5ecc:
        source.type = "TRACK";
        source.track = copy[0x177bc / 4];
        break;
    case 0x401f5edc:
        source.type = "PAGE";
        source.track = copy[0x177bc / 4];
        source.page = copy[0x177c0 / 4];
        break;
    case 0x401f5efc:
        source.type = "TRIGS";
        {
            void *project = current_project();
            const Word *track = project ? current_track(project) : 0;
            if (track) source.track = track[15];
        }
        break;
    case 0x401f5eec: source.type = "STEP MASK"; return;
    case 0x401f45a8:
        source.type = copy[1] == 7 ? "SRC PAGE" : "PARAM PAGE";
        {
            void *project = current_project();
            const Word *track = project ? current_track(project) : 0;
            if (track) source.track = track[15];
        }
        break;
    case 0x401f45c8: case 0x401f45d8: source.type = "PARAM PAGE"; return;
    case 0x401f45b8: source.type = "MASTER PAGE"; return;
    case 0x401f54cc: source.type = "SOUND"; return;
    case 0x40216e18: source.type = "KIT"; return;
    case 0x401f2590: source.type = "MIDI PRESET"; return;
    case 0x401f1834: source.type = "FX SETUP"; return;
    case 0x402166c8: source.type = "MODULATION"; return;
    case 0x40216c34: source.type = "PROJECT"; return;
    case 0x4021d59c: source.type = "NAME"; return;
    default: return;
    }
    void *transport = transport_model();
    if (transport) source.pattern = active_pattern(transport);
}

void qol_clipboard_label(char *label)
{
    const Word *song = *(const Word **)0x44f37210;
    if (song_copy && song && song_copy == (const Word *)song[1]) {
        native_sprintf(label, "SONG ROW R%02u", song_row + 1);
        return;
    }
    const Word *clipboard = *(const Word **)0x44f37148;
    const Word *copy = clipboard ? (const Word *)clipboard[1] : 0;
    if (!copy) {
        native_sprintf(label, "%s", "CLIPBOARD EMPTY");
        return;
    }
    if (copy != source.copy || !source.type) {
        native_sprintf(label, "%s", "CLIPBOARD IN USE");
        return;
    }
    const unsigned index = source.pattern;
    const unsigned track = source.track;
    const unsigned page = source.page;
    const char bank = 'A' + (index >> 4);
    const unsigned position = 1 + (index & 15);
    if (index < 128 && track < 16 && page < 8)
        native_sprintf(label, "%s %c%02u T%02u P%u", source.type, bank, position, track + 1, page + 1);
    else if (index < 128 && track < 16)
        native_sprintf(label, "%s %c%02u T%02u", source.type, bank, position, track + 1);
    else if (index < 128)
        native_sprintf(label, "%s %c%02u", source.type, bank, position);
    else
        native_sprintf(label, "%s IN CLIPBOARD", source.type);
}
