/* AGPL-3.0-or-later. Private track labels using the stock NameView. */

#include "runtime_ui.h"

extern volatile Word qol_enabled;
extern volatile Word qol_available;
extern void *current_project(void);
extern unsigned selected_track(void *settings);
extern void *allocate(Word bytes);
extern void string_make(void *str, const char *text, void *allocator);
extern void string_drop(void *str);
extern void pair_drop(void *control);
extern unsigned char view_offer(void *owner, const ViewPair *pair, unsigned flags);
extern void native_name_view(void *view, const Word *heading, const Word *initial, unsigned slot,
                             unsigned length, unsigned show_slot, const Word *footer, const Callback *action);
extern int draw_text(void *bitmap, void *font, int x, int y, int color, const char *format, ...);
extern void fill(Word *bitmap, int x1, int y1, int x2, int y2, int color);
extern void draw_main(void *view, Word *bitmap);
extern int native_key_down(unsigned key);
extern int native_sprintf(char *dest, const char *format, ...);

enum { TRACK_LABELS = 16384, TRACKS = 16, LABEL_LENGTH = 5 };
static char track_labels[TRACKS][LABEL_LENGTH + 1] __attribute__((section(".data"))) = {{0}};
static const char *native_kind = (const char *)~0u;

static unsigned current_slot(void)
{
    void *project = current_project();
    return project ? selected_track((char *)project + 48) : TRACKS;
}

const char *qol_current_track_label(void)
{
    const unsigned slot = current_slot();
    return slot < TRACKS ? track_labels[slot] : "";
}

static void keep_name(const Callback *action, const char *const *incoming)
{
    const unsigned slot = action->data[0];
    if (slot >= TRACKS || slot != current_slot() || !(qol_available & TRACK_LABELS)
            || (void *)action->data[1] != current_project() || !incoming || !*incoming) return;
    const char *name = *incoming;
    unsigned i = 0;
    for (; i < LABEL_LENGTH && (unsigned char)name[i] >= 32 && (unsigned char)name[i] <= 126; ++i)
        track_labels[slot][i] = name[i];
    for (; i <= LABEL_LENGTH; ++i) track_labels[slot][i] = 0;
}

void qol_open_track_name(Callback *action)
{
    const unsigned slot = current_slot();
    if (slot >= TRACKS) return;
    void *owner = (void *)(action->data[0] + 56);
    Word *control = allocate(176);
    if (!control) return;
    void *view = control + 4;
    *control = 0x401ef190;
    control[1] = control[2] = 1;
    control[3] = (Word)view;
    char title[24];
    native_sprintf(title, "NAME TRACK T%02u", slot + 1);
    Word heading = 0, initial = 0, footer = 0;
    char allocator = 0;
    string_make(&heading, title, &allocator);
    string_make(&initial, track_labels[slot], &allocator);
    string_make(&footer, "", &allocator);
    const Callback save = {{slot, (Word)current_project()}, (Word)qol_clone_inline, (Word)keep_name};
    native_name_view(view, &heading, &initial, slot, LABEL_LENGTH, 0, &footer, &save);
    string_drop(&footer);
    string_drop(&initial);
    string_drop(&heading);
    ViewPair child = {view, control};
    view_offer(owner, &child, 0);
    pair_drop(&child.control);
}

int qol_draw_track_name(void *bitmap, void *font, int x, int y, int color, const char *kind)
{
    if (native_kind != (const char *)~0u) native_kind = kind;
    return draw_text(bitmap, font, x, y, color, kind);
}

void qol_draw_main_with_label(void *view, Word *bitmap)
{
    const char *label = "";
    unsigned slot = TRACKS;
    if ((qol_enabled & TRACK_LABELS) && bitmap[1] == 128 && bitmap[2] == 64 && !native_key_down(16)) {
        slot = current_slot();
        if (slot < TRACKS) label = track_labels[slot];
    }
    const char *previous = native_kind;
    native_kind = *label ? 0 : (const char *)~0u;
    draw_main(view, bitmap);
    const char *kind = native_kind;
    native_kind = previous;
    if (!*label || !kind || kind == (const char *)~0u) return;

    // The strip ends before the first parameter. Keep the track kind and number on one row.
    void *font = (void *)0x44d2e6cc;
    fill(bitmap, 0, 27, 21, 50, 0);
    fill(bitmap, 1, 50, 20, 50, 1);
    fill(bitmap, 1, 27, 20, 27, 1);
    fill(bitmap, 0, 28, 0, 49, 1);
    fill(bitmap, 21, 28, 21, 49, 1);
    draw_text(bitmap, font, 2, 42, 0, "%s", kind);
    draw_text(bitmap, font, slot < 9 ? 16 : 13, 42, 0, "%u", slot + 1);
    draw_text(bitmap, font, 1, 32, 0, "%s", label);
}
