/* AGPL-3.0-or-later. Durable device settings and saved-Project colors. */

#include "runtime_ui.h"

enum { DEVICE, PROJECT, READ_DEVICE, READ_PROJECT, WRITE_DEVICE, WRITE_PROJECT };
enum { DEVICE_COLORS = 3, PROJECT_COLORS = PATTERN_SLOTS + TRACK_SLOTS };
enum { SWITCH_VERSION = DEVICE_COLORS, SWITCH_DIGITS = SWITCH_VERSION + 1, SWITCH_DIGIT_COUNT = 11 };
typedef struct { Word id, position, writable, opened; } NativeFile;
typedef struct { Word tag, owner, sequence, check; unsigned char values[PROJECT_COLORS]; } ColorRecord;
typedef struct { Word revision, saved; unsigned char ready, failed; } PaletteState;
typedef struct {
    unsigned mode, slot;
    Word owner, revision;
    ColorRecord record;
} StorageJob;

extern int piano_file_open(const char *path, const char *mode, NativeFile *file);
extern int piano_file_read(void *buffer, Word bytes, NativeFile *file);
extern int piano_file_write(const void *buffer, Word bytes, NativeFile *file);
extern int piano_file_close(NativeFile *file);
extern void *current_project(void);
extern int saved_project_slot(void *project);
extern Word project_identity(void *project);
extern void *storage_manager(void);
extern Word stored_project_identity(void *manager, unsigned slot);
extern void *background_worker(void);
extern unsigned char enqueue_background(void *worker, const char *name,
                                        const Callback *work, const Callback *completion);
extern void invalidate(void *view);
extern void *memcpy(void *dest, const void *source, unsigned bytes);
extern void *memset(void *dest, int value, unsigned bytes);
extern unsigned char device_colors[DEVICE_COLORS];
extern unsigned char pattern_slot[PATTERN_SLOTS], track_slot[TRACK_SLOTS];
extern volatile Word qol_enabled;
extern volatile Word qol_available;

static const Word tag = 0x51434c31; /* QCL1 */
static PaletteState state[2] __attribute__((section(".data"))) = {{0}};
static StorageJob job __attribute__((section(".data"))) = {0};
static unsigned char busy __attribute__((section(".data"))) = 0;
static unsigned char device_edits __attribute__((section(".data"))) = 0;
static Word switch_values __attribute__((section(".data"))) = 0;
static Word switch_edits __attribute__((section(".data"))) = 0;
static int selected_project __attribute__((section(".data"))) = -1;
static Word selected_identity __attribute__((section(".data"))) = 0;
static Word project_epoch __attribute__((section(".data"))) = 0;
static Word resident_epoch __attribute__((section(".data"))) = 0;
static int resident_project __attribute__((section(".data"))) = -1;
static Word resident_owner __attribute__((section(".data"))) = 0;

static int read_file(const char *path, void *buffer, int size)
{
    NativeFile file;
    if (piano_file_open(path, "r", &file)) return 0;
    const int count = piano_file_read(buffer, size, &file);
    unsigned char extra;
    const int tail = count == size ? piano_file_read(&extra, 1, &file) : 0;
    return piano_file_close(&file) || tail != 0 ? -1 : count;
}

static Word checksum(const ColorRecord *record)
{
    Word hash = record->owner ^ record->sequence ^ tag;
    for (unsigned i = 0; i < PROJECT_COLORS; ++i)
        hash = (hash ^ record->values[i]) * 16777619u;
    return hash;
}

/* Only files owned by this format may be replaced. An older project can have used this slot. */
static int read_record(const char *path, ColorRecord *record, Word owner)
{
    const int count = read_file(path, record, sizeof(*record));
    if (!count) return 0;
    if (count < 4 || record->tag != tag) return -1;
    if (count != (int)sizeof(*record) || record->owner != owner || record->check != checksum(record))
        return 0;
    for (unsigned i = 0; i < PROJECT_COLORS; ++i)
        if (record->values[i] > 9) return 0;
    if (!owner && (record->values[2] < PLOCK_FIRST_COLOR || record->values[2] > PLOCK_LAST_COLOR))
        return 0;
    return 1;
}

static void migrate_piano(unsigned char *values)
{
    static const char *const paths[] = {"/.dt2-qol-piano-a", "/.dt2-qol-piano-b"};
    Word sequence = 0;
    int found = 0;
    for (unsigned i = 0; i < 2; ++i) {
        Word old[4];
        if (read_file(paths[i], old, sizeof(old)) == (int)sizeof(old) && old[0] == 0x51504b31
                && old[2] <= 0x99 && (old[2] & 15) <= 9 && old[3] == ~(old[0] ^ old[1] ^ old[2])
                && (!found || (int)(old[1] - sequence) > 0)) {
            found = 1;
            sequence = old[1];
            values[0] = old[2] & 15;
            values[1] = old[2] >> 4;
        }
    }
    values[2] = 6; /* Magenta, the factory QoL P-lock choice. */
}

/* Keep the existing checked record and encode within its 0..9 validation bound.
 * Earlier device records have a zero version and zeroed reserved bytes. */
static Word read_switches(const unsigned char *values)
{
    if (values[SWITCH_VERSION] != 1 || values[SWITCH_DIGITS + SWITCH_DIGIT_COUNT - 1] > 3) return 0;
    Word switches = 0;
    for (unsigned i = SWITCH_DIGIT_COUNT; i > 0; --i) {
        const unsigned digit = values[SWITCH_DIGITS + i - 1];
        if (digit > 7) return 0;
        switches = (switches << 3) | digit;
    }
    return switches;
}

static void write_switches(unsigned char *values, Word switches)
{
    values[SWITCH_VERSION] = 1;
    for (unsigned i = 0; i < SWITCH_DIGIT_COUNT; ++i) {
        values[SWITCH_DIGITS + i] = switches & 7u;
        switches >>= 3;
    }
}

static unsigned char store_colors(const Callback *action)
{
    (void)action;
    const int project = job.mode == READ_PROJECT || job.mode == WRITE_PROJECT;
    const int writing = job.mode == WRITE_DEVICE || job.mode == WRITE_PROJECT;
    char project_path[] = "/.dt2-qol-p000-a";
    char device_path[] = "/.dt2-qol-colors-a";
    char *path = project ? project_path : device_path;
    const unsigned suffix = project ? 15 : 17;
    if (project) {
        void *manager = storage_manager();
        if (!manager) return 0;
        const Word owner = stored_project_identity(manager, job.slot);
        if (!owner || owner == (Word)-1 || (writing && job.owner != owner)) return 0;
        job.owner = owner;
        project_path[11] += job.slot / 100;
        project_path[12] += (job.slot / 10) % 10;
        project_path[13] += job.slot % 10;
    }
    ColorRecord records[2];
    const int first = read_record(path, &records[0], job.owner);
    path[suffix] = 'b';
    const int second = read_record(path, &records[1], job.owner);
    const unsigned newest = second > 0 && (first <= 0 || (int)(records[1].sequence - records[0].sequence) > 0);
    const int valid = newest ? second : first;
    if (!writing) {
        if (valid > 0) job.record = records[newest];
        else if (!project) migrate_piano(job.record.values);
        return 1;
    }
    const unsigned target = valid > 0 ? newest ^ 1u : first < 0;
    if ((target ? second : first) < 0) return 0;
    path[suffix] = 'a' + target;
    job.record.tag = tag;
    job.record.owner = job.owner;
    job.record.sequence = (valid > 0 ? records[newest].sequence : 0) + 1;
    job.record.check = checksum(&job.record);
    NativeFile file;
    if (piano_file_open(path, "w", &file)) return 0;
    const int bytes = piano_file_write(&job.record, sizeof(job.record), &file);
    if (piano_file_close(&file) || bytes != (int)sizeof(job.record)) return 0;
    return read_record(path, &records[target], job.owner) == 1
        && records[target].sequence == job.record.sequence && records[target].check == job.record.check;
}

static void storage_done(const Callback *action, unsigned success)
{
    (void)action;
    const int project = job.mode == READ_PROJECT || job.mode == WRITE_PROJECT;
    PaletteState *s = &state[project];
    busy = 0;
    if (!success) s->failed = 1;
    else if (job.mode == READ_DEVICE) {
        s->ready = 1;
        for (unsigned i = 0; i < DEVICE_COLORS; ++i)
            if (!(device_edits & (1u << i))) device_colors[i] = job.record.values[i];
        switch_values = (switch_values & switch_edits) | (read_switches(job.record.values) & ~switch_edits);
        qol_enabled = switch_values & qol_available;
    } else if (job.mode == READ_PROJECT) {
        s->ready = 1;
        resident_owner = job.owner;
        memcpy(pattern_slot, job.record.values, PATTERN_SLOTS);
        memcpy(track_slot, job.record.values + PATTERN_SLOTS, TRACK_SLOTS);
    } else {
        s->saved = job.revision;
    }
    void *view = *(void *volatile *)0x44f370f0;
    if (view) invalidate(view);
    qol_colors_tick();
}

static unsigned char needs_write(unsigned kind)
{
    const PaletteState *s = &state[kind];
    return s->ready && !s->failed && s->revision != s->saved;
}

static void queue_storage(unsigned mode)
{
    void *worker = background_worker();
    if (!worker) return;
    const Callback task = {{0, 0}, (Word)qol_clone_inline, (Word)store_colors};
    const Callback done = {{0, 0}, (Word)qol_clone_inline, (Word)storage_done};
    job.mode = mode;
    job.slot = resident_project;
    job.owner = mode == WRITE_PROJECT ? resident_owner : 0;
    job.revision = state[mode == WRITE_PROJECT].revision;
    memset(&job.record, 0, sizeof(job.record));
    if (mode == WRITE_DEVICE) {
        memcpy(job.record.values, device_colors, DEVICE_COLORS);
        write_switches(job.record.values, switch_values);
    }
    if (mode == WRITE_PROJECT) {
        memcpy(job.record.values, pattern_slot, PATTERN_SLOTS);
        memcpy(job.record.values + PATTERN_SLOTS, track_slot, TRACK_SLOTS);
    }
    busy = 1;
    if (!enqueue_background(worker, "", &task, &done)) busy = 0;
}

unsigned qol_color_project_epoch(void)
{
    return project_epoch;
}

int qol_project_colors_ready(void)
{
    return resident_epoch == project_epoch && state[PROJECT].ready;
}

void qol_colors_tick(void)
{
    void *project = current_project();
    const int slot = project ? saved_project_slot(project) : -1;
    const Word identity = project ? project_identity(project) : 0;
    if (slot != selected_project || identity != selected_identity) {
        selected_project = slot;
        selected_identity = identity;
        ++project_epoch;
    }
    if (busy || !*(volatile const Word *)0x44f2bd68) return;
    if (!state[DEVICE].ready && !state[DEVICE].failed) queue_storage(READ_DEVICE);
    else if (needs_write(DEVICE)) queue_storage(WRITE_DEVICE);
    else if (needs_write(PROJECT)) queue_storage(WRITE_PROJECT);
    else {
        if (resident_epoch != project_epoch) {
            resident_epoch = project_epoch;
            resident_project = selected_project;
            state[PROJECT] = (PaletteState){0};
        }
        if ((unsigned)resident_project < 128 && !state[PROJECT].ready && !state[PROJECT].failed)
            queue_storage(READ_PROJECT);
    }
}

static void device_settings_changed(void)
{
    state[DEVICE].failed = 0;
    ++state[DEVICE].revision;
    qol_colors_tick();
}

void qol_device_color_changed(unsigned setting)
{
    device_edits |= 1u << setting;
    device_settings_changed();
}

void qol_toggle_feature(Word feature)
{
    feature &= qol_available;
    if (!feature) return;
    switch_edits |= feature;
    switch_values ^= feature;
    qol_enabled = switch_values & qol_available;
    device_settings_changed();
}

const char *qol_switch_status(void)
{
    if (!switch_edits) return 0;
    if (state[DEVICE].failed) return "SETTINGS NOT SAVED";
    return state[DEVICE].revision != state[DEVICE].saved ? "SAVING SETTINGS" : 0;
}

void qol_project_color_changed(void)
{
    state[PROJECT].failed = 0;
    ++state[PROJECT].revision;
    qol_colors_tick();
}

const char *qol_color_status(int project)
{
    if (project && (unsigned)selected_project >= 128) return "SAVE PROJECT FIRST";
    if (state[project].failed) return "COLOR NOT SAVED";
    if (project ? !qol_project_colors_ready() : !state[DEVICE].ready) return "LOADING COLORS";
    if (state[project].revision != state[project].saved) return "SAVING COLORS";
    return 0;
}
