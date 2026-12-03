/* AGPL-3.0-or-later. Native UI interfaces for Digitakt II OS 1.17. */

typedef unsigned int Word;
typedef struct { void *view; void *control; } ViewPair;
typedef struct { Word data[2]; Word manager; Word invoke; } Callback;

int qol_clone_inline(Callback *dest, const Callback *source, int operation);

enum { PLOCK_COLORS = 1, PLOCK_FIRST_COLOR = 1, PLOCK_LAST_COLOR = 8 };
/* Picker IDs, outside the individual feature bits and within the callback's word. */
enum { PIANO_COLOR = 0x8001, PIANO_C_COLOR = 0x8002 };
enum { PATTERN_COLORS = 4096, TRACK_COLORS = 8192, PATTERN_SLOTS = 128, TRACK_SLOTS = 16 };

unsigned qol_color_pad_value(unsigned color);
void qol_colors_tick(void);
void qol_device_color_changed(unsigned setting);
void qol_project_color_changed(void);
void qol_toggle_feature(Word feature);
const char *qol_switch_status(void);
unsigned qol_color_project_epoch(void);
int qol_project_colors_ready(void);
const char *qol_color_status(int project);
