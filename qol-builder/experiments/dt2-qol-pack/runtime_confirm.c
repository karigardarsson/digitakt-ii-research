/* AGPL-3.0-or-later. Native confirmation for Digitakt II OS 1.17 edits. */

#include "runtime_ui.h"
typedef void (*Choice)(const Callback *, unsigned yes);

extern void native_confirmation(ViewPair *pair, const char *heading, const char *prompt,
                                const Callback *action);
extern unsigned char view_offer(void *owner, const ViewPair *pair, unsigned flags);
extern void pair_drop(void *control);
extern void *current_project(void);
extern void *current_track(void *project);
extern unsigned char in_grid_record(void *mode);
extern unsigned char native_clear_track(void *view);
extern unsigned char native_paste_track(void *view);
extern void native_clipboard_set(Word *clipboard, const ViewPair *data, unsigned undo);
extern void track_copy_get(ViewPair *pair, Word *clipboard, unsigned undo);
extern void pattern_copy_get(ViewPair *pair);
extern void pattern_undo_get(ViewPair *pair, unsigned kind);
extern void parameter_copy_get(ViewPair *pair, const Word *clipboard, unsigned undo);
extern void *transport_model(void);
extern int active_pattern(void *transport);
extern int native_current_page(void *settings);
extern int native_paste_trigs(void *track, int step);
extern unsigned char native_paste_page(void *track, unsigned history);
extern unsigned char native_paste_parameters(void *project, unsigned page, unsigned history);
extern unsigned char native_paste_fx_setup(void *model, unsigned history);
extern unsigned char native_paste_midi_preset(void *model, unsigned history);
extern unsigned char native_convert_paste_midi(void *view, unsigned track, unsigned history);
extern void *fx_setup_model(void *kit);
extern void *midi_preset_model(void *kit, unsigned track);
extern unsigned char native_is_midi_track(void *kit, unsigned track);
extern unsigned char native_paste_song_row(void *view, unsigned history);
extern void native_copy_song_row(const ViewPair *copy);
extern void *current_song(void *project);
extern int song_rows(void *song);
extern Word project_identity(void *project);
extern int native_sprintf(char *destination, const char *format, ...);
extern volatile Word qol_enabled;
extern void qol_observe_copy(const Word *copy);
extern void qol_observe_song_copy(const Word *copy);

enum { SAFE_CLEAR = 128, SAFE_PASTE = 256 };

static Word clipboard_revision __attribute__((section(".data"))) = 0;
static struct {
    void *owner;
    void *controller;
    void *project;
    void *track;
    Word token;
    Word clipboard;
    Word feature;
} edit __attribute__((section(".data"))) = {0};
static Word next_token = 1;

typedef struct { const int *begin, *end, *capacity; } PatternIndices;
extern unsigned char native_paste_patterns(void *project, const PatternIndices *indices, unsigned history);
extern unsigned char native_clear_patterns(void *project, const PatternIndices *indices,
                                           unsigned history, unsigned selection, unsigned notify);
extern unsigned char native_undo_patterns(void *project, const PatternIndices *indices, unsigned kind);

static struct {
    void *owner;
    void *controller;
    void *project;
    Word token;
    Word clipboard;
    Word feature;
    unsigned flags[3];
    unsigned count;
    int require_active;
    int indices[16];
} patterns __attribute__((section(".data"))) = {0};

static struct {
    void *owner;
    void *project;
    void *track;
    Word token;
    Word clipboard;
    int page;
    int argument;
    int is_page;
} cells __attribute__((section(".data"))) = {0};

static struct {
    void *owner;
    void *project;
    void *track;
    Word token;
    Word clipboard;
    unsigned page;
    unsigned history;
} parameters __attribute__((section(".data"))) = {0};

static struct {
    void *owner;
    void *project;
    void *model;
    const void *record;
    Word token;
    Word clipboard;
    unsigned history;
    unsigned track;
    int is_fx;
    int converts_track;
} setup __attribute__((section(".data"))) = {0};

static Word song_clipboard_revision __attribute__((section(".data"))) = 0;
static struct {
    void *view;
    void *project;
    void *song;
    Word identity;
    Word token;
    Word clipboard;
    unsigned history;
    int row;
} song_paste __attribute__((section(".data"))) = {0};

static int confirm_prompt(void *owner, const char *heading, const char *prompt,
                          Choice invoke, Word first, Word second)
{
    ViewPair pair = {0, 0};
    Callback action = {{first, second}, (Word)qol_clone_inline, (Word)invoke};
    native_confirmation(&pair, heading, prompt, &action);
    int offered = pair.view && view_offer(owner, &pair, 0);
    pair_drop(&pair.control);
    return offered;
}

int qol_confirm(void *owner, const char *heading, Choice invoke, Word first, Word second)
{
    return confirm_prompt(owner, heading, "CONFIRM Y/N", invoke, first, second);
}

extern void qol_paste_source(char *label, const Word *copy, int song);

static int confirm_paste(void *owner, const char *heading, Choice invoke, Word token, int song)
{
    const Word *clipboard = *(const Word **)(song ? 0x44f37210 : 0x44f37148);
    char source_label[24];
    qol_paste_source(source_label, clipboard ? (const Word *)clipboard[1] : 0, song);
    return confirm_prompt(owner, heading, source_label, invoke, (Word)owner, token);
}

void qol_clipboard_set(Word *clipboard, const ViewPair *data, unsigned undo)
{
    native_clipboard_set(clipboard, data, undo);
    ++clipboard_revision;
    if (!undo) qol_observe_copy((const Word *)clipboard[1]);
}

void qol_copy_song_row(const ViewPair *copy)
{
    native_copy_song_row(copy);
    ++song_clipboard_revision;
    const Word *clipboard = *(const Word **)0x44f37210;
    qol_observe_song_copy(clipboard ? (const Word *)clipboard[1] : 0);
}

static int song_row_context(void *view, void **project, void **song, int *row)
{
    const Word *owner = view;
    if (owner[0] != 0x401fbe14 || !owner[11]) return 0;
    *project = current_project();
    if (!*project) return 0;
    *song = current_song(*project);
    *row = owner[29];
    return *song && *row >= 0 && *row < song_rows(*song) && *row < 256;
}

static void song_paste_choice(const Callback *choice, unsigned yes)
{
    void *view = (void *)choice->data[0];
    if (song_paste.view != view || song_paste.token != choice->data[1]) return;
    song_paste.token = 0;
    if (!yes || !(qol_enabled & SAFE_PASTE) || song_paste.clipboard != song_clipboard_revision) return;
    void *project, *song;
    int row;
    if (song_row_context(view, &project, &song, &row) && project == song_paste.project
            && song == song_paste.song && row == song_paste.row
            && project_identity(project) == song_paste.identity)
        native_paste_song_row(view, song_paste.history);
}

unsigned char qol_paste_song_row(void *view, unsigned history)
{
    if (!(qol_enabled & SAFE_PASTE)) return native_paste_song_row(view, history);
    void *project, *song;
    int row;
    if (!song_row_context(view, &project, &song, &row)) return 0;
    const Word *clipboard = *(const Word **)0x44f37210;
    if (!clipboard) return 0;
    const Word *copy = (const Word *)clipboard[1];
    const Word *undo = (const Word *)clipboard[3];
    const int repeats = undo && undo[0] == 0x401fbe04 && undo[1] == (Word)row && clipboard[5] == 2;
    if (!repeats && (!copy || copy[0] != 0x401fbe04)) return 0;
    song_paste.view = view;
    song_paste.project = project;
    song_paste.song = song;
    song_paste.identity = project_identity(project);
    song_paste.clipboard = song_clipboard_revision;
    song_paste.row = row;
    song_paste.history = history;
    song_paste.token = next_token++;
    if (!song_paste.token) song_paste.token = next_token++;
    char label[23];
    native_sprintf(label, repeats ? "UNDO ROW %u PASTE?" : "PASTE TO ROW %u?", row + 1);
    if (!(repeats ? qol_confirm(view, label, song_paste_choice, (Word)view, song_paste.token)
                  : confirm_paste(view, label, song_paste_choice, song_paste.token, 1)))
        song_paste.token = 0;
    return 0;
}

static int track_clipboard_status(unsigned slot, unsigned kind)
{
    Word *clipboard = *(Word **)0x44f37148;
    if (!clipboard) return 0;
    ViewPair copy = {0, 0};
    track_copy_get(&copy, clipboard, slot);
    const Word *table = *(const Word **)clipboard;
    const int present = copy.view && (!slot || ((unsigned (*)(Word *))table[4])(clipboard) == kind);
    pair_drop(&copy.control);
    return present;
}

static int track_context(void *view, void **project, void **target)
{
    void **owner = view;
    if (!owner[11] || !owner[29] || !owner[30] || !in_grid_record(owner[30])) return 0;
    *project = owner[29];
    if (*project != current_project()) return 0;
    *target = current_track(*project);
    return *target != 0;
}

static unsigned char apply_track_edit(Word feature, void *view)
{
    return feature == SAFE_CLEAR ? native_clear_track(view) : native_paste_track(view);
}

static void edit_choice(const Callback *choice, unsigned yes)
{
    void *view = (void *)choice->data[0];
    if (edit.token != choice->data[1] || edit.owner != view) return;
    edit.token = 0;
    if (!yes || !(qol_enabled & edit.feature) || edit.clipboard != clipboard_revision) return;
    void *project, *track;
    if (track_context(view, &project, &track) && project == edit.project
            && track == edit.track && ((void **)view)[11] == edit.controller)
        apply_track_edit(edit.feature, view);
}

static unsigned char guard_track_edit(void *view, Word feature)
{
    if (!(qol_enabled & feature)) return apply_track_edit(feature, view);
    void *project, *track;
    if (!track_context(view, &project, &track)) return 0;
    const int clear = feature == SAFE_CLEAR;
    const int undo = track_clipboard_status(1, clear ? 1 : 2);
    if (!clear && !undo && !track_clipboard_status(0, 0)) return 1;
    const char *heading = clear ? (undo ? "UNDO TRACK CLEAR?" : "CLEAR TRACK?")
                                : (undo ? "UNDO TRACK PASTE?" : "PASTE TO TRACK?");
    edit.owner = view;
    edit.controller = ((void **)view)[11];
    edit.project = project;
    edit.track = track;
    edit.feature = feature;
    edit.token = next_token++;
    if (!edit.token) edit.token = next_token++;
    edit.clipboard = clipboard_revision;
    char destination[21];
    const unsigned track_index = ((const Word *)track)[15];
    if (!clear && !undo && track_index < 16)
        native_sprintf(destination, "PASTE TO T%02u?", track_index + 1);
    else
        native_sprintf(destination, "%s", heading);
    if (!(clear || undo ? qol_confirm(view, destination, edit_choice, (Word)view, edit.token)
                        : confirm_paste(view, destination, edit_choice, edit.token, 0))) edit.token = 0;
    return 1;
}

unsigned char qol_clear_track(void *view)
{
    return guard_track_edit(view, SAFE_CLEAR);
}

unsigned char qol_paste_track(void *view)
{
    return guard_track_edit(view, SAFE_PASTE);
}

unsigned char qol_undo_patterns(void *project, const PatternIndices *indices, unsigned kind)
{
    const Word feature = kind == 1 ? SAFE_CLEAR : SAFE_PASTE;
    if (!(qol_enabled & feature)) return native_undo_patterns(project, indices, kind);
    const Word *clipboard = *(const Word **)0x44f37148;
    if (!clipboard || !clipboard[3]) return 0;
    ViewPair undo = {0, 0};
    pattern_undo_get(&undo, kind);
    int exact = 0;
    if (undo.view) {
        const PatternIndices *saved = (const PatternIndices *)((const char *)undo.view + 28);
        const unsigned count = indices->end - indices->begin;
        exact = count && count <= 16 && count == (unsigned)(saved->end - saved->begin);
        // The native loop validates each ID immediately before writing it.
        // Check the complete vector first so failure cannot restore a prefix.
        for (unsigned i = 0; exact && i < count; ++i)
            exact = (unsigned)indices->begin[i] < 128 && indices->begin[i] == saved->begin[i];
    }
    pair_drop(&undo.control);
    return exact ? native_undo_patterns(project, indices, kind) : 0;
}

static unsigned char apply_pattern_edit(Word feature, void *project, const PatternIndices *indices,
                                        const unsigned *flags)
{
    if (feature == SAFE_CLEAR)
        return native_clear_patterns(project, indices, flags[0], flags[1], flags[2]);
    return native_paste_patterns(project, indices, flags[0]);
}

static void pattern_choice(const Callback *choice, unsigned yes)
{
    void *view = (void *)choice->data[0];
    if (patterns.token != choice->data[1] || patterns.owner != view) return;
    patterns.token = 0;
    if (!yes || !(qol_enabled & patterns.feature) || patterns.clipboard != clipboard_revision
            || patterns.project != current_project() || patterns.controller != ((void **)view)[11]) return;
    if (patterns.require_active && active_pattern(transport_model()) != patterns.indices[0]) return;
    const PatternIndices selection = {patterns.indices, patterns.indices + patterns.count,
                                      patterns.indices + patterns.count};
    apply_pattern_edit(patterns.feature, patterns.project, &selection, patterns.flags);
}

unsigned char qol_edit_patterns(const Word *arguments, void *view, Word origin)
{
    const int clear = origin == 0x400642ba || origin == 0x400f940c;
    const Word feature = clear ? SAFE_CLEAR : SAFE_PASTE;
    void *project = (void *)arguments[0];
    const PatternIndices *indices = (const PatternIndices *)arguments[1];
    const unsigned *flags = arguments + 2;
    if (!(qol_enabled & feature)) return apply_pattern_edit(feature, project, indices, flags);
    if (!view || !((void **)view)[11] || project != current_project()) return 0;
    const unsigned count = indices->end - indices->begin;
    if (!count || count > 16) return 0;
    for (unsigned i = 0; i < count; ++i)
        if ((unsigned)indices->begin[i] >= 128) return 0;
    // The stock copy accessor lazily constructs its singleton. Empty
    // clipboard paste stays read-only by checking ownership first.
    if (!clear) {
        Word *clipboard = *(Word **)0x44f37148;
        if (!clipboard || !clipboard[1]) return 0;
        ViewPair copy = {0, 0};
        pattern_copy_get(&copy);
        const int present = copy.view != 0;
        pair_drop(&copy.control);
        if (!present) return 0;
    }

    patterns.owner = view;
    patterns.controller = ((void **)view)[11];
    patterns.project = project;
    patterns.token = next_token++;
    if (!patterns.token) patterns.token = next_token++;
    patterns.clipboard = clipboard_revision;
    patterns.feature = feature;
    patterns.flags[0] = flags[0];
    if (clear) {
        patterns.flags[1] = flags[1];
        patterns.flags[2] = flags[2];
    }
    patterns.count = count;
    patterns.require_active = origin == 0x4006420a || origin == 0x400642ba;
    for (unsigned i = 0; i < count; ++i) patterns.indices[i] = indices->begin[i];
    char single[] = "PASTE TO A01?";
    const unsigned index = patterns.indices[0];
    const unsigned position = (index & 15) + 1;
    const unsigned label = clear ? 6 : 9;
    if (clear) {
        const char prefix[] = "CLEAR A01?";
        for (unsigned i = 0; i < sizeof prefix; ++i) single[i] = prefix[i];
    }
    single[label] = 'A' + (index >> 4);
    single[label + 1] = '0' + (position > 9);
    single[label + 2] = '0' + (position > 9 ? position - 10 : position);
    char batch[22];
    native_sprintf(batch, "PASTE TO %u PATTERNS?", count);
    const char *heading = count == 1 ? single : (clear ? "CLEAR PATTERNS?" : batch);
    const int offered = clear ? qol_confirm(view, heading, pattern_choice, (Word)view, patterns.token)
                              : confirm_paste(view, heading, pattern_choice, patterns.token, 0);
    if (!offered) patterns.token = 0;
    return offered;
}

static int apply_cell_paste(int is_page, void *track, int argument)
{
    return is_page ? native_paste_page(track, argument) : native_paste_trigs(track, argument);
}

static void cell_paste_choice(const Callback *choice, unsigned yes)
{
    void *view = (void *)choice->data[0];
    if (cells.token != choice->data[1] || cells.owner != view) return;
    cells.token = 0;
    if (!yes || !(qol_enabled & SAFE_PASTE) || cells.clipboard != clipboard_revision) return;
    void *project, *track;
    if (track_context(view, &project, &track) && project == cells.project && track == cells.track
            && native_current_page((char *)project + 48) == cells.page)
        apply_cell_paste(cells.is_page, track, cells.argument);
}

int qol_paste_cells(const Word *arguments, void *view, Word origin)
{
    const int is_page = origin == 0x4007104e;
    void *target = (void *)arguments[0];
    const int argument = arguments[1];
    if (!(qol_enabled & SAFE_PASTE)) return apply_cell_paste(is_page, target, argument);
    const Word *clipboard = *(const Word **)0x44f37148;
    const Word *copy = clipboard ? (const Word *)clipboard[1] : 0;
    if (!copy || copy[0] != (is_page ? 0x401f5edc : 0x401f5efc)) return 0;
    void *project, *track;
    if (!track_context(view, &project, &track) || track != target) return 0;
    if (!is_page && (unsigned)argument >= 128) return 0;

    cells.owner = view;
    cells.project = project;
    cells.track = track;
    cells.clipboard = clipboard_revision;
    cells.page = native_current_page((char *)project + 48);
    cells.argument = argument;
    cells.is_page = is_page;
    cells.token = next_token++;
    if (!cells.token) cells.token = next_token++;
    char destination[24];
    const unsigned track_index = ((const Word *)track)[15];
    if (is_page && (unsigned)cells.page < 8 && track_index < 16)
        native_sprintf(destination, "TO T%02u PAGE %u?", track_index + 1, cells.page + 1);
    else if (!is_page && track_index < 16)
        native_sprintf(destination, "TO T%02u STEP %u?", track_index + 1, argument + 1);
    else
        native_sprintf(destination, "%s", is_page ? "PASTE TO PAGE?" : "PASTE TRIGS?");
    if (!confirm_paste(view, destination, cell_paste_choice, cells.token, 0))
        cells.token = 0;
    // The original gesture uses zero to skip its synchronous success toast.
    return 0;
}

static const void *setup_record(void *model)
{
    const Word *table = *(const Word **)model;
    return ((const void *(*)(void *))table[10])(model);
}

static void *setup_model(void *view, unsigned track, int is_fx)
{
    if (!((void **)view)[11] || !((void **)view)[33]) return 0;
    void *kit = ((void **)view)[33];
    return is_fx ? fx_setup_model(kit) : midi_preset_model(kit, track);
}

static unsigned char apply_setup_paste(void *model, unsigned history, int is_fx)
{
    return is_fx ? native_paste_fx_setup(model, history) : native_paste_midi_preset(model, history);
}

static void setup_paste_choice(const Callback *choice, unsigned yes)
{
    void *view = (void *)choice->data[0];
    if (setup.token != choice->data[1] || setup.owner != view) return;
    setup.token = 0;
    if (!yes || !(qol_enabled & SAFE_PASTE) || setup.clipboard != clipboard_revision
            || setup.project != current_project()) return;
    void *model = setup_model(view, setup.track, setup.is_fx);
    if (model != setup.model || setup_record(model) != setup.record) return;
    if (setup.converts_track) {
        if (!native_is_midi_track(((void **)view)[33], setup.track))
            native_convert_paste_midi(view, setup.track, setup.history);
    } else {
        apply_setup_paste(model, setup.history, setup.is_fx);
    }
}

static unsigned char offer_setup_paste(void *view, void *model, unsigned history,
                                       unsigned track, int is_fx, int converts_track)
{
    const Word *clipboard = *(const Word **)0x44f37148;
    const Word *copy = clipboard ? (const Word *)clipboard[1] : 0;
    if (!copy || copy[0] != (is_fx ? 0x401f1834 : 0x401f2590)) return 0;
    if (!model || track >= 16 || setup_model(view, track, is_fx) != model) return 0;
    const void *record = setup_record(model);
    void *project = current_project();
    if (!record || !project) return 0;

    setup.owner = view;
    setup.project = project;
    setup.model = model;
    setup.record = record;
    setup.clipboard = clipboard_revision;
    setup.history = history;
    setup.track = track;
    setup.is_fx = is_fx;
    setup.converts_track = converts_track;
    setup.token = next_token++;
    if (!setup.token) setup.token = next_token++;
    char destination[22];
    if (is_fx) native_sprintf(destination, "%s", "PASTE TO FX SETUP?");
    else native_sprintf(destination, "MIDI TO T%02u?", track + 1);
    if (!confirm_paste(view, destination, setup_paste_choice, setup.token, 0))
        setup.token = 0;
    return 0;
}

unsigned char qol_paste_setup(const Word *arguments, void *view, Word origin)
{
    const int is_fx = origin == 0x40077c92;
    void *model = (void *)arguments[0];
    const unsigned history = arguments[1];
    if (!(qol_enabled & SAFE_PASTE)) return apply_setup_paste(model, history, is_fx);
    // The Kit getter call leaves its own arguments above the two paste arguments.
    return offer_setup_paste(view, model, history, is_fx ? 0 : arguments[3], is_fx, 0);
}

unsigned char qol_convert_paste_midi(void *view, unsigned track, unsigned history)
{
    if (!(qol_enabled & SAFE_PASTE)) return native_convert_paste_midi(view, track, history);
    if (track >= 16) return 0;
    return offer_setup_paste(view, setup_model(view, track, 0), history, track, 0, 1);
}

static void parameter_paste_choice(const Callback *choice, unsigned yes)
{
    void *view = (void *)choice->data[0];
    if (parameters.token != choice->data[1] || parameters.owner != view) return;
    parameters.token = 0;
    if (!yes || !(qol_enabled & SAFE_PASTE) || parameters.clipboard != clipboard_revision
            || parameters.project != current_project() || parameters.track != current_track(parameters.project)) return;
    native_paste_parameters(parameters.project, parameters.page, parameters.history);
}

unsigned char qol_paste_parameters(void *project, unsigned page, unsigned history, void *view)
{
    if (!(qol_enabled & SAFE_PASTE)) return native_paste_parameters(project, page, history);
    if (!view || !((void **)view)[11] || project != current_project() || page > 32) return 0;
    const Word *clipboard = *(const Word **)0x44f37148;
    if (!clipboard || !clipboard[1]) return 0;
    ViewPair copy = {0, 0};
    parameter_copy_get(&copy, clipboard, 0);
    const int present = copy.view != 0;
    pair_drop(&copy.control);
    if (!present) return 0;

    parameters.owner = view;
    parameters.project = project;
    parameters.track = current_track(project);
    parameters.clipboard = clipboard_revision;
    parameters.page = page;
    parameters.history = history;
    parameters.token = next_token++;
    if (!parameters.token) parameters.token = next_token++;
    char destination[24];
    const unsigned track_index = parameters.track ? ((const Word *)parameters.track)[15] : 16;
    if (page == 7 && track_index < 16) native_sprintf(destination, "TO T%02u SRC?", track_index + 1);
    else native_sprintf(destination, "%s", "PASTE PARAM PAGE?");
    if (!confirm_paste(view, destination, parameter_paste_choice, parameters.token, 0))
        parameters.token = 0;
    return 0;
}
