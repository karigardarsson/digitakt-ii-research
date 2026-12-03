/* AGPL-3.0-or-later. Decorations for the native eight-encoder page. */

#include "runtime_ui.h"

extern void fill(Word *bitmap, int x1, int y1, int x2, int y2, int color);
extern int qol_parameter_modified(const Word *parameters, unsigned code);
extern volatile Word qol_enabled;
extern void *current_project(void);
extern const Word *resolve_parameter_set(void *project, unsigned code, int track);

enum { ACTIVE_LFO = 2048, MODIFIED_PARAM = 65536 };

typedef void (*DrawParameters)(void *, Word *);
static const struct {
    Word table;
    DrawParameters draw;
} pages[] = {
    {0x401edc98, (DrawParameters)0x40016eac},  // SRC
    {0x401f879c, (DrawParameters)0x4006b0b0},  // ordinary parameter page
    {0x401f9824, (DrawParameters)0x4007480a},  // FLTR
    {0x401f9680, (DrawParameters)0x40073896},  // AMP
    {0x401f9988, (DrawParameters)0x40074ec4},  // FX
    {0x401f81f0, (DrawParameters)0x4006833a},  // MIDI parameter pages
    {0x401f9c8c, (DrawParameters)0x400763ac},  // modulation control page
};

static const unsigned short *parameter_mirror(const Word *parameters)
{
    const Word type = parameters[0];
    void *owner = (void *)parameters[type == 0x401f3000 ? 1 : 4];
    if (!owner) return 0;
    const Word *table = *(const Word **)owner;
    const unsigned short *raw = ((const unsigned short *(*)(void *))table[10])(owner);
    return raw ? raw + (type == 0x401f2ef0 ? 0 : 10) : 0;
}

unsigned qol_lfo_multiplier(unsigned code)
{
    void *project = current_project();
    if (!project) return 255;
    // ParameterPageView uses this resolver for the selected track's value popup.
    const Word *parameters = resolve_parameter_set(project, code, -1);
    if (!parameters || parameters[0] != 0x401f2e68) return 255;
    const unsigned short *mirror = parameter_mirror(parameters);
    if (!mirror) return 255;
    return mirror[2 + (code - 75) / 10 * 8] >> 8;
}

int qol_audio_lfo_target(const Word *parameters, unsigned code)
{
    const Word type = parameters[0];
    if ((type != 0x401f2e68 && type != 0x401f3000 && type != 0x401f2ef0) || !code) return 0;
    // Read the actual owner and use the stock typed destination lookup,
    // including the currently installed machine/filter dispatcher.
    const unsigned short *mirror = parameter_mirror(parameters);
    if (!mirror) return 0;
    int (*destination_code)(const Word *, unsigned) = (void *)((const Word *)type)[20];
    const unsigned last = type == 0x401f3000 ? 12 : 20;
    for (unsigned slot = 4; slot <= last; slot += 8) {
        const unsigned destination = mirror[slot] >> 8;
        if (mirror[slot + 4] != 16384 && destination_code(parameters, destination) == (int)code)
            return 1;
    }
    return 0;
}

void qol_draw_parameters(void *view, Word *bitmap)
{
    const Word *table = *(const Word **)view;
    DrawParameters native = 0;
    for (unsigned i = 0; i < sizeof pages / sizeof(*pages); ++i) {
        if (pages[i].table == (Word)table) {
            native = pages[i].draw;
            break;
        }
    }
    if (!native) return;
    native(view, bitmap);
    if (!(qol_enabled & (ACTIVE_LFO | MODIFIED_PARAM)) || bitmap[1] != 128 || bitmap[2] != 64) return;
    // Ask the actual page for its displayed code and current parameter owner.
    unsigned (*code_at)(void *, unsigned) = (void *)table[47];
    const Word *(*parameters_for)(void *, unsigned, int) = (void *)table[49];
    static const unsigned char wave[5] = {1, 2, 1, 0, 1};
    for (unsigned control = 0; control < 8; ++control) {
        const unsigned code = code_at(view, control);
        if (!code) continue;
        const Word *parameters = parameters_for(view, code, -1);
        if (!parameters) continue;
        const int x = 42 + (int)(control & 3) * 26;
        // The labels have a gutter beside them. Keep both glyphs clear of the knob artwork.
        const int y = control < 4 ? 28 : 2;
        const int lfo = (qol_enabled & ACTIVE_LFO) && qol_audio_lfo_target(parameters, code);
        if (lfo) {
            for (unsigned i = 0; i < sizeof wave; ++i) {
                int dx = x + (int)i;
                int dy = y + wave[i];
                fill(bitmap, dx, dy, dx, dy, 1);
            }
        }
        if ((qol_enabled & MODIFIED_PARAM) && qol_parameter_modified(parameters, code)) {
            const int dot = x + (lfo ? 5 : 1);
            fill(bitmap, dot, y + 1, dot + 1, y + 2, 1);
        }
    }
}
