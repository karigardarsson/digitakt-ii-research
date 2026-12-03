/* AGPL-3.0-or-later. Native menu glue adapted from the local Credits module.
 * Derived firmware: digikit by Em D. Retain the existing NOTICE. */

#include "runtime_ui.h"
typedef struct { Word words[7]; } Bitmap;

extern void *allocate(Word bytes);
extern void string_make(void *str, const char *text, void *allocator);
extern void string_drop(void *str);
extern void menu_make(void *menu, const char *id, int column, void *title, void *owner, int flags);
extern void item_make(void *item, const char *name, Callback *action, const Bitmap *icon,
                      Callback *draw);
extern void menu_append(void *menu, void *item);
extern void adopt_view(void *parent, void *view, ViewPair *pair);
extern int menu_show(void *parent, ViewPair *pair);
extern void pair_drop(void *control);
extern void fill(Bitmap *bitmap, int x1, int y1, int x2, int y2, int color);
extern int draw_text(Bitmap *bitmap, void *font, int x, int y, int color, const char *fmt, ...);
extern void invalidate(void *view);
extern void invalidate_lights(void *view);
extern int native_key_down(unsigned key);
extern void *native_light_manager(void);
extern void native_claim_light(void *manager, unsigned logical, unsigned priority, unsigned palette);
extern void native_menu_lights(void *light_view, const Word *available, Word *claimed);
extern void *current_project(void);
extern void *pattern_at(void *project, int index);
extern void *pattern_settings(void *pattern);
extern void native_pattern_title(const char **title, void *settings);
extern void *transport_model(void);
extern int displayed_next_pattern(void *settings);
extern int active_pattern(void *transport);
extern unsigned selected_track(void *settings);
extern int playing(void);
extern unsigned char song_strategy(void);
extern void pattern_select_draw(void *view, Bitmap *bitmap);
extern int encoder_delta(char *state, unsigned encoder, int delta, Word *profile, unsigned coarse);
extern Word native_format_value(unsigned code, int raw);
extern void qol_clipboard_label(char *label);
extern const char *const qol_color_names[];
extern const unsigned qol_color_count;
extern unsigned qol_color_selection(unsigned feature, unsigned slot);
extern void qol_assign_color(unsigned feature, unsigned slot, unsigned color);
extern int native_sprintf(char *dest, const char *format, ...);
extern unsigned effective_tempo_rate(void);
extern unsigned qol_lfo_multiplier(unsigned code);
extern const char *qol_current_track_label(void);
extern void qol_open_track_name(Callback *action);
extern int qol_compare_start(unsigned short *saved, unsigned short *current);
extern void native_confirmation(ViewPair *pair, const char *heading, const char *prompt,
                                const Callback *choice);
extern unsigned char view_offer(void *owner, const ViewPair *pair, unsigned flags);

enum { NEXT_NAME = 8, NEXT_PREVIEW = 16, ENCODER_FINE = 32, SMART_CLIPBOARD = 1024,
       TRACK_LABELS = 16384, DIRECT_JUMP = 131072 };
volatile Word qol_enabled __attribute__((section(".data"))) = 0;
volatile Word qol_available = 262143;
volatile Word qol_formatter_limit = 275;

enum { TOGGLE, COLOR_PICKER, TRACK_NAME, COMPARE_START };
static const struct {
    const char *label;
    Word bit;
    unsigned char action;
} option_rows[] = {
    {"SMART CLIPBOARD", SMART_CLIPBOARD, TOGGLE},
    {"SAFE PASTE", 256, TOGGLE}, {"SAFE CLEAR", 128, TOGGLE},
    {"PATTERN PREVIEW", NEXT_PREVIEW, TOGGLE}, {"NEXT PATTERN NAME", NEXT_NAME, TOGGLE},
    {"DIRECT PTN JUMP", DIRECT_JUMP, TOGGLE}, {"DIRTY PATTERN", 32768, TOGGLE},
    {"PATTERN COLORS", PATTERN_COLORS, TOGGLE}, {"SET PATTERN COLOR", PATTERN_COLORS, COLOR_PICKER},
    {"TRACK COLORS", TRACK_COLORS, TOGGLE}, {"SET TRACK COLOR", TRACK_COLORS, COLOR_PICKER},
    {"TRACK LABELS", TRACK_LABELS, TOGGLE}, {"SET TRACK LABEL", TRACK_LABELS, TRACK_NAME},
    {"P-LOCK COLORS", PLOCK_COLORS, TOGGLE}, {"SET P-LOCK COLOR", PLOCK_COLORS, COLOR_PICKER},
    {"MICROTIMING COLORS", 2, TOGGLE},
    {"SET PIANO COLOR", PIANO_COLOR, COLOR_PICKER},
    {"SET PIANO C COLOR", PIANO_C_COLOR, COLOR_PICKER},
    {"PAGE ACTIVITY", 4, TOGGLE},
    {"MIDI ACTIVITY", 64, TOGGLE}, {"ACTIVE LFO", 2048, TOGGLE},
    {"MODIFIED PARAM DOT", 65536, TOGGLE}, {"COMPARE STRT BASE", 65536, COMPARE_START},
    {"REAL UNITS", 512, TOGGLE},
    {"ENCODER FINE MODE", ENCODER_FINE, TOGGLE},
};
static const Bitmap no_icon;
static const char screen_id[] = "DT2QoL";

static void close_compare(const Callback *action, unsigned answer)
{
    (void)action;
    (void)answer;
}

static void open_compare(Callback *action)
{
    unsigned short saved, current;
    const int state = qol_compare_start(&saved, &current);
    char heading[24], body[24];
    if (state > 0) {
        native_sprintf(heading, "STRT SAVED %s", (const char *)native_format_value(206, (short)saved));
        native_sprintf(body, "NOW %s / BASE", (const char *)native_format_value(206, (short)current));
    } else {
        native_sprintf(heading, "%s", "STRT BASE VALUES");
        native_sprintf(body, "%s", state < 0 ? "LOADING. OPEN AGAIN" : "NEED SAVED ONE SHOT");
    }
    ViewPair pair = {0, 0};
    const Callback dismiss = {{0, 0}, (Word)qol_clone_inline, (Word)close_compare};
    native_confirmation(&pair, heading, body, &dismiss);
    if (pair.view) view_offer((char *)action->data[0] + 56, &pair, 0);
    pair_drop(&pair.control);
}

int qol_lfo_hundredths(int raw, unsigned multiplier, unsigned tempo)
{
    if (raw < 0 || raw > 32767 || multiplier >= 24 || tempo < 3600 || tempo > 36000) return 0;
    if (multiplier >= 12) {
        tempo = 14400;
        multiplier -= 12;
    }
    // Native phase increment per 32-sample frame, period 1382400000 at 1500 frames/s.
    const int increment = ((raw - 16384) * 2 * (int)tempo) >> (11 - multiplier);
    const unsigned magnitude = increment < 0 ? (unsigned)-increment : (unsigned)increment;
    const int hz100 = (int)((magnitude / 921600) * 100 + ((magnitude % 921600) * 100 + 460800) / 921600);
    return increment < 0 ? -hz100 : hz100;
}

Word qol_format_value(unsigned code, int raw)
{
    const Word result = native_format_value(code, raw);
    if (!(qol_enabled & 512)) return result;
    char *text = (char *)result;
    if (code == 113 && raw >= 0 && raw <= 32512) {
        const unsigned tempo = effective_tempo_rate();
        if (tempo >= 3600 && tempo <= 36000) {
            // Stock Delay TIME is in 128th notes. The native rate is 120 units/BPM.
            const unsigned units = (unsigned)raw + 256;
            const unsigned numerator = (units >> 8) * 225000 + ((units & 255) * 225000 + 128) / 256;
            const unsigned ms = (numerator + tempo / 2) / tempo;
            if (ms < 1000) native_sprintf(text, "%ums", ms);
            else {
                const unsigned hundredths = (ms + 5) / 10;
                native_sprintf(text, "%u.%02us", hundredths / 100, hundredths % 100);
            }
        }
        return result;
    }
    if (code == 75 || code == 85 || code == 95) {
        const unsigned multiplier = qol_lfo_multiplier(code);
        const unsigned tempo = effective_tempo_rate();
        if (multiplier < 24 && tempo >= 3600 && tempo <= 36000 && raw >= 0 && raw <= 32767) {
            const int rate = qol_lfo_hundredths(raw, multiplier, tempo);
            const unsigned magnitude = rate < 0 ? (unsigned)-rate : (unsigned)rate;
            const char *sign = rate < 0 ? "-" : "";
            if (magnitude >= 10000) native_sprintf(text, "%s%uHz", sign, (magnitude + 50) / 100);
            else if (magnitude >= 1000) {
                const unsigned tenths = (magnitude + 5) / 10;
                native_sprintf(text, "%s%u.%uHz", sign, tenths / 10, tenths % 10);
            } else native_sprintf(text, "%s%u.%02uHz", sign, magnitude / 100, magnitude % 100);
        }
        return result;
    }
    // Sample TUNE is signed Q8 semitones, centered on the stock raw value 16384.
    switch (code) {
    case 202: case 212: case 221: case 230: case 239: case 248: {
        unsigned length = 0;
        while (length < 7 && text[length]) ++length;
        if (length < 7) {
            text[length] = 's';
            text[length + 1] = 't';
            text[length + 2] = '\0';
        }
        break;
    }
    }
    return result;
}

int qol_clone_inline(Callback *dest, const Callback *source, int operation)
{
    if (operation == 2) {
        dest->data[0] = source->data[0];
        dest->data[1] = source->data[1];
    }
    return 0;
}

static void add_item(void *menu, const char *name, void (*invoke)(Callback *), Word a, Word b)
{
    Callback action = {{a, b}, (Word)qol_clone_inline, (Word)invoke};
    Callback native_draw = {{0, 0}, 0, 0};
    void *item = allocate(84);
    if (item) {
        item_make(item, name, &action, &no_icon, &native_draw);
        menu_append(menu, item);
    }
}

static void toggle(Callback *action)
{
    qol_toggle_feature(action->data[0]);
    invalidate((void *)action->data[1]);
}

static const char *global_color_name(unsigned feature)
{
    if (feature == PLOCK_COLORS) return "P-LOCK";
    if (feature == PIANO_COLOR) return "PIANO";
    if (feature == PIANO_C_COLOR) return "PIANO C";
    return 0;
}

static int option_available(unsigned feature, Word available)
{
    if (feature == PIANO_COLOR || feature == PIANO_C_COLOR) return available != 0;
    return (available & feature) != 0;
}

static unsigned color_slot(unsigned feature)
{
    if (global_color_name(feature)) return 0;
    void *context = feature == PATTERN_COLORS ? transport_model() : current_project();
    if (!context) return 255;
    return feature == PATTERN_COLORS ? (unsigned)active_pattern(context) : selected_track((char *)context + 48);
}

typedef struct {
    Word feature, slot, owner, choice;
} ColorTarget;

extern unsigned char native_menu_event(void *view, const Word *event);

enum {
    MENU_BYTES = 428, MENU_VIEW_OFFSET = 56, MENU_LIGHT_VIEW_OFFSET = 132,
    MENU_VIEW_TABLE_WORDS = 20, MENU_LIGHT_TABLE_WORDS = 5,
    COLOR_TARGET_OFFSET = MENU_BYTES + MENU_VIEW_TABLE_WORDS * sizeof(Word),
    COLOR_LIGHT_TABLE_OFFSET = COLOR_TARGET_OFFSET + sizeof(ColorTarget),
    COLOR_MENU_BYTES = COLOR_LIGHT_TABLE_OFFSET + MENU_LIGHT_TABLE_WORDS * sizeof(Word),
};

enum {
    PANEL_YES = 10, PANEL_UP = 11, PANEL_NO = 12, PANEL_LEFT = 13, PANEL_DOWN = 14, PANEL_RIGHT = 15,
    PANEL_TRK = 16, PANEL_PTN = 23, PANEL_TRIG_1 = 25, PANEL_TRIG_16 = 40,
    PANEL_PRESS = 1, PANEL_REPEAT = 8,
};

static ColorTarget *color_target(void *view)
{
    return (ColorTarget *)((char *)view - MENU_VIEW_OFFSET + COLOR_TARGET_OFFSET);
}

static Word *custom_menu_view(void *menu)
{
    Word *table = (Word *)((char *)menu + MENU_BYTES);
    const Word *native = (const Word *)0x4021dd90;
    for (unsigned i = 0; i < MENU_VIEW_TABLE_WORDS; ++i) table[i] = native[i];
    *(Word **)((char *)menu + MENU_VIEW_OFFSET) = table + 2;
    return table;
}

static unsigned color_target_choice(const ColorTarget *target)
{
    return target->choice < qol_color_count ? target->choice
                                          : qol_color_selection(target->feature, target->slot);
}

static void draw_color_lights(void *light_view, const Word *available, Word *claimed)
{
    native_menu_lights(light_view, available, claimed);

    char *menu = (char *)light_view - MENU_LIGHT_VIEW_OFFSET;
    char *view = menu + MENU_VIEW_OFFSET;
    const ColorTarget *target = color_target(view);
    const unsigned modifier = target->feature == PATTERN_COLORS ? PANEL_PTN : PANEL_TRK;
    // The explicit editor previews independently of the normal chooser switch.
    if (!native_key_down(modifier) || target->owner != qol_color_project_epoch()) return;

    // The stock Layer traverses newest to oldest. The editor owns pads
    // only when its View is the foreground entry.
    const char *layer = *(const char *const *)(view + 0x2c);
    if (!layer) return;
    const char *front = *(const char *const *)(layer + 0x18);
    if (!front || front == layer + 0x14 || *(void *const *)(front + 8) != view) return;

    void *manager = native_light_manager();
    if (!manager) return;
    const unsigned bank = target->slot & ~15u;
    for (unsigned pad = 0; pad < 16; ++pad) {
        const unsigned logical = 26 + pad;
        const unsigned word = logical >> 5;
        const Word bit = 1u << (logical & 31);
        if (!(available[word] & bit)) continue;
        const unsigned slot = bank + pad;
        const int selected = slot == target->slot;
        const unsigned choice = selected ? color_target_choice(target)
                                         : qol_color_selection(target->feature, slot);
        const unsigned value = qol_color_pad_value(choice);
        native_claim_light(manager, logical, 2, value ? value : selected ? 17 : 106);
        claimed[word] |= bit;
    }
}

static void install_color_lights(void *menu)
{
    Word **vtable = (Word **)((char *)menu + MENU_LIGHT_VIEW_OFFSET);
    const Word *native = *vtable - 2;
    Word *table = (Word *)((char *)menu + COLOR_LIGHT_TABLE_OFFSET);
    for (unsigned i = 0; i < MENU_LIGHT_TABLE_WORDS; ++i) table[i] = native[i];
    table[4] = (Word)draw_color_lights;
    *vtable = table + 2;
}

static unsigned menu_selection(void *view)
{
    void *menu = (char *)view - 56;
    const Word *table = *(const Word **)menu;
    return ((unsigned (*)(void *))table[9])(menu);
}

static void slot_title(char *label, unsigned feature, unsigned slot)
{
    if (feature == PATTERN_COLORS)
        native_sprintf(label, "PTN %c%02u", 'A' + (slot >> 4), 1 + (slot & 15));
    else
        native_sprintf(label, "TRACK T%02u", 1 + slot);
}

static unsigned char color_target_event(void *view, const Word *event)
{
    const unsigned key = event[3], flags = event[4];
    const int trig = key >= PANEL_TRIG_1 && key <= PANEL_TRIG_16;
    const int bank = key == PANEL_LEFT || key == PANEL_RIGHT;
    const int color = key == PANEL_UP || key == PANEL_DOWN;
    if (key == PANEL_PTN || key == PANEL_TRK) {
        invalidate_lights(view);
        return 1;
    }
    if (key == PANEL_NO) invalidate_lights(view);
    if (!trig && !bank && !color && key != PANEL_YES) return native_menu_event(view, event);
    if (!(flags & PANEL_PRESS) || (flags & PANEL_REPEAT)) return 1;

    ColorTarget *target = color_target(view);
    if (trig) {
        target->slot = (target->slot & ~15u) + key - PANEL_TRIG_1;
    } else if (target->feature == PATTERN_COLORS && bank) {
        const unsigned offset = key == PANEL_RIGHT ? 16 : PATTERN_SLOTS - 16;
        target->slot = (target->slot + offset) & (PATTERN_SLOTS - 1);
    } else if (color) {
        const unsigned offset = key == PANEL_UP ? qol_color_count - 1 : 1;
        target->choice = (color_target_choice(target) + offset) % qol_color_count;
    } else if (key == PANEL_YES) {
        qol_colors_tick();
        if (target->owner == qol_color_project_epoch() && qol_project_colors_ready()) {
            if (target->choice >= qol_color_count)
                target->choice = qol_color_selection(target->feature, target->slot);
            qol_assign_color(target->feature, target->slot, target->choice);
        }
    }
    invalidate(view);
    invalidate_lights(view);
    return 1;
}

static unsigned first_color(unsigned feature)
{
    return feature == PLOCK_COLORS ? PLOCK_FIRST_COLOR : 0;
}

static unsigned color_end(unsigned feature)
{
    return feature == PLOCK_COLORS ? PLOCK_LAST_COLOR + 1 : qol_color_count;
}

static const char *device_picker_title(unsigned feature)
{
    if (feature == PLOCK_COLORS) return "SET P-LOCK COLOR";
    if (feature == PIANO_COLOR) return "SET PIANO COLOR";
    return "SET PIANO C COLOR";
}

static void draw_color_target(void *view, Bitmap *bitmap)
{
    const ColorTarget *target = color_target(view);
    const unsigned feature = target->feature;
    const int device = global_color_name(feature) != 0;
    const int pattern = feature == PATTERN_COLORS;
    const unsigned start = first_color(feature), end = color_end(feature);
    unsigned current = device ? start + menu_selection(view) : color_target_choice(target);
    if (current >= end) current = start;
    const unsigned first = current >= start + 3 ? current - 2 : start;
    const char *status = qol_color_status(!device);
    char title[16], assignment[24];

    if (!device && target->owner != qol_color_project_epoch()) status = "PROJECT CHANGED";
    if (!status) {
        const unsigned saved = qol_color_selection(feature, target->slot);
        native_sprintf(assignment, current == saved ? "SAVED %s" : "PREVIEW / SAVED %s",
                       qol_color_names[saved]);
        status = assignment;
    }
    if (!device) slot_title(title, feature, target->slot);

    // Separate the native font and inverted row from both divider rules.
    void *font = (void *)0x44d2e70c;
    fill(bitmap, 0, 0, 127, 63, 0);
    draw_text(bitmap, font, 3, 56, 0, "%s", device ? device_picker_title(feature) : title);
    if (!device)
        draw_text(bitmap, font, pattern ? 60 : 73, 56, 0, "%s", pattern ? "TRIG  <> BANK" : "TRIG TRACK");
    fill(bitmap, 3, 52, 124, 52, 1);
    for (unsigned i = first; i < end && i < first + 3; ++i) {
        const int y = 41 - 10 * (int)(i - first);
        draw_text(bitmap, font, 5, y, 0, "%s", qol_color_names[i]);
        if (i == current) fill(bitmap, 2, y - 2, 123, y + 7, -1);
    }
    fill(bitmap, 3, 17, 124, 17, 1);
    draw_text(bitmap, font, 3, 10, 0, "%s", "UP/DN  YES SAVE  NO BACK");
    draw_text(bitmap, font, 3, 1, 0, "%s", status);
}

static void choose_color(Callback *action)
{
    const Word key = action->data[0];
    const Word feature = key >> 16;
    if (!global_color_name(feature) || !option_available(feature, qol_available)) return;
    qol_assign_color(feature, 0, (key >> 8) & 255);
    invalidate((void *)action->data[1]);
}

static void open_color_picker(Callback *action)
{
    void *parent = (void *)action->data[0];
    const Word feature = action->data[1];
    const unsigned slot = color_slot(feature);
    if (slot >= (feature == PATTERN_COLORS ? 128u : 16u)) return;
    const char *global = global_color_name(feature);
    qol_colors_tick();
    void *menu = allocate(COLOR_MENU_BYTES);
    if (!menu) return;
    void *view = (char *)menu + MENU_VIEW_OFFSET;
    Word title = 0;
    char allocator = 0;
    ViewPair child = {0, 0};
    string_make(&title, "", &allocator);
    menu_make(menu, "QoLColors", 1, &title, 0, 1);
    string_drop(&title);
    *color_target(view) = (ColorTarget){feature, slot, qol_color_project_epoch(), qol_color_count};
    Word *table = custom_menu_view(menu);
    table[6] = (Word)draw_color_target;
    if (!global) {
        table[4] = (Word)color_target_event;
        install_color_lights(menu);
    }
    // Keep stock device-color selection and the native dismissal path.
    for (unsigned color = first_color(feature); color < color_end(feature); ++color)
        add_item(menu, qol_color_names[color], choose_color,
                 (feature << 16) | (color << 8), (Word)view);
    adopt_view(parent, view, &child);
    menu_show(parent, &child);
    pair_drop(&child.control);
}

static void draw_checkbox(Bitmap *bitmap, int x, int y, int checked)
{
    fill(bitmap, x, y, x + 6, y + 6, 1);
    fill(bitmap, x + 1, y + 1, x + 5, y + 5, 0);
    if (checked) {
        // Seven-pixel Personalize checkbox from the native panel replay.
        fill(bitmap, x + 5, y + 5, x + 5, y + 5, 1);
        fill(bitmap, x + 4, y + 4, x + 5, y + 4, 1);
        fill(bitmap, x + 1, y + 3, x + 2, y + 3, 1);
        fill(bitmap, x + 4, y + 3, x + 4, y + 3, 1);
        fill(bitmap, x + 2, y + 2, x + 4, y + 2, 1);
        fill(bitmap, x + 3, y + 1, x + 3, y + 1, 1);
    }
}

static void draw_options(void *view, Bitmap *bitmap)
{
    unsigned current = menu_selection(view);
    Word available = qol_available;
    Word active = qol_enabled;
    void *font = (void *)0x44d2e70c;
    unsigned row = 0;
    unsigned first = current > 3 ? current - 3 : 0;
    const char *footer = "YES TO TOGGLE";
    const char *switch_status = qol_switch_status();
    char clipboard[32];
    char assignment[24];

    fill(bitmap, 0, 0, 127, 63, 0);
    draw_text(bitmap, font, 3, 56, 0, "%s", "QOL OPTIONS");
    fill(bitmap, 3, 53, 124, 53, 1);
    for (unsigned i = 0; i < sizeof(option_rows) / sizeof(*option_rows); ++i) {
        const Word bit = option_rows[i].bit;
        const unsigned action = option_rows[i].action;
        if (!option_available(bit, available)) continue;
        if (row >= first && row < first + 4) {
            const int y = 43 - 10 * (int)(row - first);
            const int selected = row == current;
            draw_text(bitmap, font, 5, y, 0, "%s", option_rows[i].label);
            if (action == TOGGLE)
                draw_checkbox(bitmap, 114, y, (active & bit) != 0);
            else
                draw_text(bitmap, font, 114, y, 0, "%s", ">");
            // Native fill inverts the full row, including its label and icon.
            if (selected) fill(bitmap, 2, y - 2, 123, y + 7, -1);
        }
        if (row == current) {
            if (action == COMPARE_START) {
                footer = "YES FOR SAVED / NOW";
            } else if (action != TOGGLE) {
                const unsigned slot = color_slot(bit);
                const char *value = action == TRACK_NAME ? qol_current_track_label()
                    : qol_color_names[qol_color_selection(bit, slot)];
                if (slot >= (bit == PATTERN_COLORS ? 128u : 16u)) footer = "SELECT A SLOT";
                else {
                    const char *global = global_color_name(bit);
                    if (global)
                        native_sprintf(assignment, "%s  %s", global, value);
                    else if (bit == PATTERN_COLORS)
                        native_sprintf(assignment, "%c%02u  %s", 'A' + (slot >> 4), 1 + (slot & 15), value);
                    else
                        native_sprintf(assignment, "T%02u  %s", 1 + slot, *value ? value : "YES TO EDIT");
                    footer = assignment;
                    if (action == COLOR_PICKER) {
                        const char *status = qol_color_status(!global);
                        if (status) footer = status;
                    }
                }
            } else if (switch_status) {
                footer = switch_status;
            } else if (bit == SMART_CLIPBOARD && (active & bit)) {
                qol_clipboard_label(clipboard);
                footer = clipboard;
            } else if (bit == DIRECT_JUMP && (active & bit)) {
                footer = "SINGLE PTN, INT CLOCK";
            }
        }
        ++row;
    }
    if (row > 4) {
        const unsigned height = 160 / row;
        const int top = 50 - (int)(first * (40 - height) / (row - 4));
        fill(bitmap, 127, 11, 127, 50, 1);
        fill(bitmap, 125, top - (int)height + 1, 127, top, 1);
    }
    fill(bitmap, 3, 9, 124, 9, 1);
    draw_text(bitmap, font, 3, 2, 0, "%s", footer);
}

static void open_options(Callback *action)
{
    qol_colors_tick();
    void *parent = (void *)action->data[0];
    void *menu = allocate(508);
    if (!menu) return;
    void *view = (char *)menu + 56;
    Word title = 0;
    char allocator = 0;
    ViewPair child = {0, 0};
    string_make(&title, "", &allocator);
    menu_make(menu, screen_id, 1, &title, 0, 1);
    string_drop(&title);
    Word *view_vtable = custom_menu_view(menu);
    view_vtable[6] = (Word)draw_options;

    for (unsigned i = 0; i < sizeof(option_rows) / sizeof(*option_rows); ++i) {
        const Word bit = option_rows[i].bit;
        if (!option_available(bit, qol_available)) continue;
        const unsigned action = option_rows[i].action;
        if (action == TOGGLE)
            add_item(menu, option_rows[i].label, toggle, bit, (Word)view);
        else
            add_item(menu, option_rows[i].label,
                     action == COMPARE_START ? open_compare : action == TRACK_NAME ? qol_open_track_name : open_color_picker,
                     (Word)menu, bit);
    }
    adopt_view(parent, view, &child);
    menu_show(parent, &child);
    pair_drop(&child.control);
}

void qol_add_personalize_item(void *menu)
{
    if (menu && qol_available) add_item(menu, "QOL OPTIONS", open_options, (Word)menu, 0);
}

static int valid_pattern(int index)
{
    return (unsigned)index < 128;
}

const char **qol_header_title(const char **title, void *settings, const char *view)
{
    /* Read the same two view owners used by the ordinary A01–02 indicator.
       Keep the name visible while the stock Pattern number alternates. */
    if ((qol_enabled & NEXT_NAME) && playing() && !song_strategy()) {
        void *model = *(void *const *)(view + 160);
        void *selection = *(void *const *)(view + 164);
        void *project = *(void *const *)(view + 152);
        if (model && selection && project) {
            int index = displayed_next_pattern(selection);
            if (valid_pattern(index) && index != active_pattern(model))
                settings = pattern_settings(pattern_at(project, index));
        }
    }
    native_pattern_title(title, settings);
    return title;
}

void qol_pattern_preview(void *opaque, Bitmap *bitmap)
{
    const unsigned char *view = opaque;
    pattern_select_draw(opaque, bitmap);
    if (!(qol_enabled & NEXT_PREVIEW) || !view[144] || !view[137] || view[145])
        return;
    const int index = *(const int *)(view + 140);
    void *project = current_project();
    if (!project || !valid_pattern(index)) return;
    const char *title;
    native_pattern_title(&title, pattern_settings(pattern_at(project, index)));
    /* The pattern dialog ends at y=50. Give the read-only preview its own
       band and leave the dialog's bank, chain and cancellation labels intact. */
    char label[21];
    label[0] = 'A' + (index >> 4);
    unsigned position = (index & 15) + 1;
    label[1] = position > 9 ? '1' : '0';
    label[2] = '0' + (position > 9 ? position - 10 : position);
    label[3] = ' ';
    unsigned length = 4;
    while (length < 20 && title[length - 4]) {
        label[length] = title[length - 4];
        ++length;
    }
    label[length] = 0;
    fill(bitmap, 1, 51, 126, 63, 0);
    draw_text(bitmap, (void *)0x44d2e70c, 5, 54, 0, "%s", label);
    string_drop(&title);
}

int qol_encoder_delta(char *state, unsigned encoder, int delta, Word *profile, unsigned coarse)
{
    /* The stock parameter view already copied the profile into its own frame.
       Match OS 1.17's fractional profile, whose ordinary increment is 1 in
       Q8. The other five profiles quantize or use special stepping. */
    if ((qol_enabled & ENCODER_FINE) && !coarse && encoder < 10
            && profile[0] == 0x01000100 && profile[1] == 18
            && profile[2] == 1 && profile[3] == 1) {
        /* The normal profile multiplier is 18. Keep native tracking, with a
           lower acceleration gain as the encoder continues turning. */
        const Word original = profile[1];
        profile[1] = original / 2;
        int result = encoder_delta(state, encoder, delta, profile, coarse);
        profile[1] = original;
        return result;
    }
    return encoder_delta(state, encoder, delta, profile, coarse);
}
