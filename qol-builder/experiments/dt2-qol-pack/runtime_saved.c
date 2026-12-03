/* AGPL-3.0-or-later. Compare the active Pattern and Kit with stock Project storage. */

#include "runtime_ui.h"

extern volatile Word qol_enabled;
extern void *allocate(unsigned size);
extern void *current_project(void);
extern void *transport_model(void);
extern int active_pattern(void *transport);
extern int saved_project_slot(void *project);
extern Word project_identity(void *project);
extern void *storage_manager(void);
extern void *background_worker(void);
extern unsigned char enqueue_background(void *worker, const char *name,
                                        const Callback *work, const Callback *completion);
extern int storage_version(void *manager, unsigned slot);
extern int read_project_record(void *manager, void *out, unsigned slot,
                               unsigned sector, unsigned length);
extern int store_project_record(void *manager, const void *data, unsigned slot,
                                unsigned sector, unsigned length);
extern int store_full_project(void *manager, const void *data, unsigned slot,
                              unsigned flags, void *progress);
extern unsigned char encode_pattern(void *out, const void *pattern, int options);
extern unsigned char decode_pattern(void *out, const void *pattern, unsigned index);
extern unsigned char encode_kit(void *out, const void *kit, int options);
extern unsigned char decode_kit(void *out, const void *kit);
extern void *memset(void *destination, int value, unsigned size);
extern void invalidate(void *view);
extern void fill(Word *bitmap, int x1, int y1, int x2, int y2, int color);
extern void qol_draw_main_with_label(void *view, Word *bitmap);
extern int parameter_word(unsigned code);
extern void *current_track(void *project);

enum {
    DIRTY_PATTERN = 32768, MODIFIED_PARAM = 65536,
    PACKED_PATTERN = 89088, LIVE_PATTERN = 121740,
    PACKED_KIT = 22528, LIVE_KIT = 21876,
    PACKED_KIT_FIRST_FX_WORD = 17808,
    SOUND_OFFSET = 52, SOUND_SIZE = 1104,
    MIDI_OFFSET = 17862, MIDI_SIZE = 246,
    FX_OFFSET = 17716,
    MIRROR_OFFSET = 20, MIRROR_WORDS = 71,
};

typedef struct {
    void *project;
    const void *pattern;
    const unsigned char *kit;
    Word identity;
    Word revision;
    unsigned slot;
    unsigned index;
    unsigned kit_index;
} SavedContext;

typedef Word ComparisonWord __attribute__((may_alias));

typedef struct {
    unsigned char pattern[PACKED_PATTERN];
    unsigned char kit[PACKED_KIT];
    unsigned char saved_kit[LIVE_KIT];
    unsigned char scratch[LIVE_PATTERN];
} SavedBuffers;

static SavedBuffers *buffers __attribute__((section(".data"))) = 0;
static volatile Word store_revision __attribute__((section(".data"))) = 0;
static volatile Word pending __attribute__((section(".data"))) = 0;
static volatile Word loading __attribute__((section(".data"))) = 0;
static Word ready_mask __attribute__((section(".data"))) = 0;
static SavedContext cached __attribute__((section(".data"))) = {0};
static SavedContext target __attribute__((section(".data"))) = {0};
static Word next_tick __attribute__((section(".data"))) = 0;
static Word previous_mark __attribute__((section(".data"))) = 0;
static int dirty __attribute__((section(".data"))) = 0;

static int identify(SavedContext *out)
{
    void *project = current_project();
    void *transport = transport_model();
    if (!project || !transport) return 0;
    const int slot = saved_project_slot(project);
    const unsigned index = active_pattern(transport);
    if (index >= 128 || slot < 0 || slot >= 128) return 0;
    const void *pattern = *(const void *volatile *)0x4316501c;
    const unsigned char *kit = *(const unsigned char *volatile *)0x43165028;
    const unsigned kit_index = kit == (const unsigned char *)0x428fecb8 ? 128 : index;
    if (!pattern || !kit) return 0;
    if (kit != (const unsigned char *)(0x426532b8 + LIVE_KIT * kit_index)) return 0;
    *out = (SavedContext){project, pattern, kit, project_identity(project), store_revision,
                          (unsigned)slot, index, kit_index};
    return 1;
}

static int same_context(const SavedContext *a, const SavedContext *b)
{
    return a->project == b->project && a->identity == b->identity && a->revision == b->revision
        && a->slot == b->slot && a->index == b->index && a->kit_index == b->kit_index
        && a->pattern == b->pattern && a->kit == b->kit;
}

static int changed(const unsigned char *left, const unsigned char *right, unsigned length)
{
    const ComparisonWord *a = (const ComparisonWord *)left;
    const ComparisonWord *b = (const ComparisonWord *)right;
    for (unsigned i = 0; i < length / sizeof(*a); ++i)
        if (a[i] != b[i]) return 1;
    return 0;
}

static Word read_saved(const SavedContext *context)
{
    void *manager = storage_manager();
    if (!manager || storage_version(manager, context->slot) != 5) return 0;
    // Stock's permanent Reload addresses the named slot. Save As can give
    // the slot a distinct media identity, unlike a temporary reload.
    Word result = 0;
    if (!read_project_record(manager, buffers->pattern, context->slot,
                             (512 + PACKED_PATTERN * context->index) >> 9, PACKED_PATTERN)) {
        memset(buffers->scratch, 0, LIVE_PATTERN);
        if (decode_pattern(buffers->scratch, buffers->pattern, context->index)) {
            memset(buffers->pattern, 0, PACKED_PATTERN);
            if (encode_pattern(buffers->pattern, buffers->scratch, 0)) result |= DIRTY_PATTERN;
        }
    }
    if (!read_project_record(manager, buffers->kit, context->slot,
                             (0xae0200 + PACKED_KIT * context->kit_index) >> 9, PACKED_KIT)) {
        const unsigned char fx_hi = buffers->kit[PACKED_KIT_FIRST_FX_WORD];
        const unsigned char fx_lo = buffers->kit[PACKED_KIT_FIRST_FX_WORD + 1];
        memset(buffers->saved_kit, 0, LIVE_KIT);
        if (decode_kit(buffers->saved_kit, buffers->kit)) {
            memset(buffers->kit, 0, PACKED_KIT);
            if (encode_kit(buffers->kit, buffers->saved_kit, 0)) {
                // The legacy FX encoder has several mirror words sharing
                // this destination. Preserve the actual saved word here.
                buffers->kit[PACKED_KIT_FIRST_FX_WORD] = fx_hi;
                buffers->kit[PACKED_KIT_FIRST_FX_WORD + 1] = fx_lo;
                result |= MODIFIED_PARAM;
            }
        }
    }
    return result;
}

static unsigned char refresh_saved(const Callback *action)
{
    const Word required = action->data[0];
    SavedContext current;
    Word valid = 0;
    int edited = 0;
    if (!buffers) buffers = allocate(sizeof(*buffers));
    if (buffers && identify(&current) && same_context(&current, &target)) {
        valid = same_context(&cached, &target) && (ready_mask & required) == required
            ? ready_mask : read_saved(&target);
        if ((required & DIRTY_PATTERN) && valid & DIRTY_PATTERN) {
            memset(buffers->scratch, 0, PACKED_PATTERN);
            valid = encode_pattern(buffers->scratch, target.pattern, 0) ? valid : valid & ~DIRTY_PATTERN;
            edited = (valid & DIRTY_PATTERN) && changed(buffers->scratch, buffers->pattern, PACKED_PATTERN);
        }
        if ((required & DIRTY_PATTERN) && valid & MODIFIED_PARAM) {
            memset(buffers->scratch, 0, PACKED_KIT);
            if (!encode_kit(buffers->scratch, target.kit, 0)) valid &= ~MODIFIED_PARAM;
            else if (changed(buffers->scratch, buffers->kit, PACKED_KIT)) edited = 1;
        }
        if (!identify(&current) || !same_context(&current, &target)) valid = 0;
    }
    cached = target;
    dirty = valid && edited;
    ready_mask = valid;
    loading = 0;
    pending = 0;
    return (valid != 0);
}

static void publish_marker(void *view, const SavedContext *current)
{
    const Word mark = (qol_enabled & DIRTY_PATTERN) && !loading && ready_mask && dirty
        && current && same_context(current, &cached);
    if (mark != previous_mark) {
        previous_mark = mark;
        invalidate(view);
    }
}

static void saved_ready(const Callback *action, unsigned success)
{
    // Resolve the native root at completion. A queued job never dereferences
    // an old view or its controller after the root has been replaced.
    void *view = *(void *volatile *)0x44f370f0;
    if (!view || (Word)view != action->data[0]) return;
    SavedContext current;
    publish_marker(view, success && identify(&current) ? &current : 0);
}

static void request_saved(void *view, int on_demand)
{
    if (!on_demand && !(qol_enabled & (DIRTY_PATTERN | MODIFIED_PARAM))) return;
    const Word clock = *(volatile const Word *)0x47ddec1c;
    if (pending || (!on_demand && ((clock - next_tick) & 4095) >= 2048)) return;
    SavedContext current;
    next_tick = (clock + 25) & 4095;
    if (!identify(&current)) {
        publish_marker(view, 0);
        return;
    }
    const int valid = same_context(&cached, &current);
    publish_marker(view, &current);
    if (valid && !(qol_enabled & DIRTY_PATTERN) && (ready_mask & MODIFIED_PARAM)) return;
    const Word required = MODIFIED_PARAM | (qol_enabled & DIRTY_PATTERN);
    const Callback task = {{required, 0}, (Word)qol_clone_inline, (Word)refresh_saved};
    const Callback completion = {{(Word)view, 0}, (Word)qol_clone_inline, (Word)saved_ready};
    void *worker = background_worker();
    if (!worker) return;
    target = current;
    loading = !valid || (ready_mask & required) != required;
    if (valid && loading) next_tick = (clock + 200) & 4095;
    pending = 1;
    if (!enqueue_background(worker, "", &task, &completion)) {
        loading = 0;
        pending = 0;
    }
}

void qol_saved_tick(void *view)
{
    qol_colors_tick();
    request_saved(view, 0);
}

int qol_compare_start(unsigned short *saved_value, unsigned short *current_value)
{
    SavedContext current;
    if (!identify(&current)) return 0;
    const Word *track = current_track(current.project);
    if (!track || track[15] >= 16) return 0;
    if (*(const unsigned short *)(current.kit + 0x552e) & (1u << track[15])) return 0;
    const unsigned offset = SOUND_OFFSET + SOUND_SIZE * track[15];
    const unsigned char *live = current.kit + offset;
    // Descriptor 206 is STRT on the stock One Shot sample machine.
    if (live[162] || live[163]) return 0;
    if (loading || !(ready_mask & MODIFIED_PARAM) || !same_context(&current, &cached)) {
        request_saved(*(void *volatile *)0x44f370f0, 1);
        return pending ? -1 : 0;
    }
    const unsigned char *saved = buffers->saved_kit + offset;
    const int word = parameter_word(206);
    if (saved[162] || saved[163] || word < 0 || word >= MIRROR_WORDS) return 0;
    *saved_value = ((const unsigned short *)(saved + MIRROR_OFFSET))[word];
    *current_value = ((const unsigned short *)(live + MIRROR_OFFSET))[word];
    return 1;
}

int qol_parameter_modified(const Word *parameters, unsigned code)
{
    if (!(qol_enabled & MODIFIED_PARAM) || loading || !(ready_mask & MODIFIED_PARAM)) return 0;
    SavedContext current;
    if (!identify(&current) || !same_context(&current, &cached)) return 0;
    const int word = parameter_word(code);
    if (word < 0 || word >= MIRROR_WORDS) return 0;
    const int midi = parameters[0] == 0x401f3000;
    const int fx = parameters[0] == 0x401f2ef0;
    if (!midi && !fx && parameters[0] != 0x401f2e68) return 0;
    void *model = (void *)parameters[midi ? 1 : 4];
    if (!model) return 0;
    const Word *table = *(const Word **)model;
    const unsigned char *live = ((const unsigned char *(*)(void *))table[10])(model);
    if (!live) return 0;
    if (fx) {
        if (live != current.kit + FX_OFFSET || word < 25) return 0;
        const unsigned short *saved = (const unsigned short *)(buffers->saved_kit + FX_OFFSET);
        const unsigned char *legacy = buffers->kit + PACKED_KIT_FIRST_FX_WORD;
        const unsigned value = word == 70 ? ((unsigned)legacy[0] << 8) | legacy[1] : saved[word];
        return ((const unsigned short *)live)[word] != value;
    }
    const unsigned begin = midi ? MIDI_OFFSET : SOUND_OFFSET;
    const unsigned stride = midi ? MIDI_SIZE : SOUND_SIZE;
    const unsigned offset = (Word)live - ((Word)current.kit + begin);
    if (offset >= 16 * stride || offset % stride) return 0;
    const unsigned char *saved = buffers->saved_kit + begin + offset;
    if (!midi && (live[162] != saved[162] || live[163] != saved[163])) return 0;
    return ((const unsigned short *)(live + MIRROR_OFFSET))[word]
        != ((const unsigned short *)(saved + MIRROR_OFFSET))[word];
}

void qol_draw_dirty(void *view, Word *bitmap)
{
    qol_draw_main_with_label(view, bitmap);
    if (!(qol_enabled & DIRTY_PATTERN) || loading || !dirty || !ready_mask
            || bitmap[1] != 128 || bitmap[2] != 64) return;
    SavedContext current;
    if (!identify(&current) || !same_context(&current, &cached)) return;
    // Native main title ends at screen row 9 and the SRC pane begins at 14.
    fill(bitmap, 26, 51, 26, 53, 1);
    fill(bitmap, 24, 52, 28, 52, 1);
}

int qol_store_project_record(void *manager, const void *data, unsigned slot,
                             unsigned sector, unsigned length)
{
    const int result = store_project_record(manager, data, slot, sector, length);
    if (!result) ++store_revision;
    return result;
}

int qol_store_full_project(void *manager, const void *data, unsigned slot, unsigned flags, void *progress)
{
    const int result = store_full_project(manager, data, slot, flags, progress);
    if (!result) ++store_revision;
    return result;
}
