/* AGPL-3.0-or-later. Stock-palette assignments for the native pad claims. */

#include "runtime_ui.h"

extern volatile Word qol_enabled;
extern int qol_midi_pad(unsigned logical, unsigned stock_color);
extern int native_key_down(unsigned logical);

enum { TRACK_KEY = 16, KEYBOARD_ROW = 0x4005d71c, HELD_TRACK_ROW = 0x40077f86 };

unsigned char pattern_slot[PATTERN_SLOTS] __attribute__((section(".data"))) = {0};
unsigned char track_slot[TRACK_SLOTS] __attribute__((section(".data"))) = {0};
unsigned char device_colors[3] __attribute__((section(".data"))) = {0, 0, 6};

static const unsigned char stock_index[] = {0, 17, 33, 49, 65, 81, 97, 113, 125, 133};
const char *const qol_color_names[] = {
    "STOCK", "RED", "GREEN", "BLUE", "YELLOW", "CYAN", "MAGENTA", "WHITE", "ORANGE", "PIANO",
};
const unsigned qol_color_count = sizeof stock_index / sizeof(*stock_index);

unsigned qol_color_pad_value(unsigned color)
{
    return color < qol_color_count ? stock_index[color] : 0;
}

unsigned qol_color_selection(unsigned feature, unsigned slot)
{
    if (feature == PLOCK_COLORS) return device_colors[2];
    if (feature == PIANO_COLOR || feature == PIANO_C_COLOR)
        return device_colors[feature - PIANO_COLOR];
    if (!qol_project_colors_ready()) return 0;
    if (feature == PATTERN_COLORS && slot < PATTERN_SLOTS) return pattern_slot[slot];
    if (feature == TRACK_COLORS && slot < TRACK_SLOTS) return track_slot[slot];
    return 0;
}

void qol_assign_color(unsigned feature, unsigned slot, unsigned color)
{
    if (color >= qol_color_count) return;
    if (feature == PLOCK_COLORS || feature == PIANO_COLOR || feature == PIANO_C_COLOR) {
        if (feature == PLOCK_COLORS && (color < PLOCK_FIRST_COLOR || color > PLOCK_LAST_COLOR)) return;
        const unsigned setting = feature == PLOCK_COLORS ? 2 : feature - PIANO_COLOR;
        device_colors[setting] = color;
        qol_device_color_changed(setting);
        return;
    }
    if (!qol_project_colors_ready()) return;
    unsigned char *value = 0;
    if (feature == PATTERN_COLORS && slot < PATTERN_SLOTS) value = &pattern_slot[slot];
    if (feature == TRACK_COLORS && slot < TRACK_SLOTS) value = &track_slot[slot];
    if (value) {
        *value = color;
        qol_project_color_changed();
    }
}

unsigned qol_plock_pad(void)
{
    return stock_index[device_colors[2]];
}

unsigned qol_pattern_pad(unsigned index, unsigned native_color)
{
    if (!(qol_enabled & PATTERN_COLORS) || index >= PATTERN_SLOTS || native_color != 113) return 0;
    return stock_index[qol_color_selection(PATTERN_COLORS, index)];
}

unsigned qol_track_pad(unsigned logical, unsigned native_color, Word caller)
{
    const unsigned track = logical - 26;
    const int held = caller == HELD_TRACK_ROW;
    if (track >= TRACK_SLOTS) return 0;

    // The keyboard row also carries stock note presses and dimmed keys. None
    // of its claims should fall through to the track or MIDI palette.
    if (caller == KEYBOARD_ROW) {
        const unsigned color = native_color == 113 ? device_colors[0] :
                               native_color == 132 ? device_colors[1] : 0;
        return stock_index[color];
    }

    // The held chooser may still be collected while it is closing. The track
    // palette belongs to the chooser only as long as TRK is physically down.
    if (held && (!native_key_down(TRACK_KEY) || native_color != 106)) return 0;
    if (qol_midi_pad(logical, native_color)) return 81;
    if (!(qol_enabled & TRACK_COLORS) || (!held && native_color != 17 && native_color != 113)) return 0;
    return stock_index[qol_color_selection(TRACK_COLORS, track)];
}
