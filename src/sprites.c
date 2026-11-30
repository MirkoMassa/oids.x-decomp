#include "sprites.h"
#include "datafile.h"
#include "gfx.h"
#include "util.h"

#include <string.h>

#define DESC_SIZE 0x34u

enum { F_BLEND = 1, F_HOT_CENTER = 2, F_HOT_FIXED = 4, F_FAINT = 8 };

typedef struct {
    uint32_t addr;      /* descriptor address of element 0 */
    int      first_id;  /* graphics member id of element 0 */
    int      count;
    int      id_step;   /* id increment per element */
    int      flags;
    int16_t  hx, hy;    /* hotspot when F_HOT_FIXED */
    Sprite  *spr;
} Group;

/* Transcribed from FUN_00038300. */
static Group s_groups[] = {
    { 0x72c08,   1, 16, 3, F_BLEND, 0, 0, 0 },
    { 0x728c8,   2, 16, 3, F_BLEND, 0, 0, 0 },
    { 0x72588,   3, 16, 3, F_BLEND, 0, 0, 0 },
    { 0x72450, 0x31,  6, 1, F_BLEND, 0, 0, 0 },
    { 0x71dd0, 0x38, 32, 1, 0, 0, 0, 0 },
    { 0x71d00, 0x59,  4, 1, 0, 0, 0, 0 },
    { 0x718f0, 0x5d, 20, 1, F_BLEND | F_HOT_FIXED, 2, 9, 0 },
    { 0x7094c, 0x7c, 57, 1, F_BLEND, 0, 0, 0 },
    { 0x70918, 0xb6,  1, 1, 0, 0, 0, 0 },
    { 0x708e4, 0xba,  1, 1, 0, 0, 0, 0 },
    { 0x708b0, 0xbd,  1, 1, 0, 0, 0, 0 },
    { 0x70710, 0x1a4, 8, 1, 0, 0, 0, 0 },
    { 0x706dc, 0xbf,  1, 1, 0, 0, 0, 0 },
    { 0x706a8, 0xc0,  1, 1, 0, 0, 0, 0 },
    { 0x70508, 0x19a, 8, 1, 0, 0, 0, 0 },
    { 0x70438, 0xc1,  4, 1, F_BLEND, 0, 0, 0 },
    { 0x70368, 0xce,  4, 1, 0, 0, 0, 0 },
    { 0x70330, 0xeb,  1, 1, 0, 0, 0, 0 },
    { 0x702fc, 0xec,  1, 1, 0, 0, 0, 0 },
    { 0x702c8, 0xed,  1, 1, 0, 0, 0, 0 },
    { 0x70294, 0xee,  1, 1, 0, 0, 0, 0 },
    { 0x70260, 0xef,  1, 1, 0, 0, 0, 0 },
    { 0x7022c, 0xf0,  1, 1, 0, 0, 0, 0 },
    { 0x701f8, 0xf3,  1, 1, 0, 0, 0, 0 },
    { 0x701c4, 0xf6,  1, 1, 0, 0, 0, 0 },
    { 0x70190, 0xf7,  1, 1, 0, 0, 0, 0 },
    { 0x70058, 0xf8,  6, 1, 0, 0, 0, 0 },
    { 0x6d778, 0xff,  8, 1, 0, 0, 0, 0 },
    { 0x6fff0, 0x112, 2, 1, 0, 0, 0, 0 },
    { 0x6ffb8, 0x114, 1, 1, 0, 0, 0, 0 },
    { 0x6ea30, 0x12a, 106, 1, F_BLEND, 0, 0, 0 },
    { 0x6db88, 0x1ae, 4, 1, 0, 0, 0, 0 },
    { 0x6dab8, 0x1b2, 4, 1, 0, 0, 0, 0 },
    { 0x6d9e8, 0x1b6, 4, 1, 0, 0, 0, 0 },
    { 0x6d918, 0x1ba, 4, 1, 0, 0, 0, 0 },
    { 0x714e0, 0x1c2, 20, 1, F_BLEND | F_HOT_FIXED, 32, 32, 0 },
    { 0x6e858, 500,   9, 1, 0, 0, 0, 0 },
    { 0x6e4b0, 600,  18, 1, 0, 0, 0, 0 },
    { 0x6e240, 700,  12, 1, 0, 0, 0, 0 },
    { 0x6df00, 800,  16, 1, 0, 0, 0, 0 },
    { 0x6dec8, 0x385, 1, 1, 0, 0, 0, 0 },
    { 0x6de94, 0x386, 1, 1, F_BLEND | F_HOT_CENTER | F_FAINT, 0, 0, 0 },
    { 0x6dd28, 0x387, 7, 1, F_BLEND | F_HOT_CENTER, 0, 0, 0 },
    { 0x6dc58, 0x38e, 4, 1, F_BLEND | F_HOT_CENTER, 0, 0, 0 },
    { 0x6d740, 0x384, 1, 1, F_BLEND, 0, 0, 0 },   /* font, FUN_00038d84 */
};
#define NGROUPS ((int)(sizeof s_groups / sizeof s_groups[0]))

static Sprite s_missing;

/* Pixel words are big-endian ARGB. If no pixel carries alpha, black means
 * transparent and everything else is opaque (FUN_00037e5c). */
static void upload(Sprite *s, const DfEntry *e)
{
    const uint8_t *d = e->data;
    if (e->size < 12) return;
    s->w = be16(d + 8);
    s->h = be16(d + 10);
    if (e->size != (uint32_t)(s->w * s->h * 4 + 12)) {
        LOG("sprite %x: size mismatch", s->id);
        return;
    }
    int n = s->w * s->h, has_alpha = 0;
    const uint8_t *px = d + 12;
    for (int i = 0; i < n && !has_alpha; i++) has_alpha = px[4 * i] != 0;
    uint8_t *rgba = (uint8_t *)malloc((size_t)n * 4);
    for (int i = 0; i < n; i++) {
        uint8_t a = px[4 * i], r = px[4 * i + 1], g = px[4 * i + 2], b = px[4 * i + 3];
        if (!has_alpha) a = (r | g | b) ? 0xff : 0;
        rgba[4 * i] = a ? r : 0;
        rgba[4 * i + 1] = a ? g : 0;
        rgba[4 * i + 2] = a ? b : 0;
        rgba[4 * i + 3] = a;
    }
    s->tex = gfx_upload_rgba(rgba, s->w, s->h);
    free(rgba);
    s->loaded = 1;
}

void sprites_load(const char *graphics_path)
{
    Datafile df;
    if (!df_open(&df, graphics_path)) DIE("Cannot open %s", graphics_path);
    for (int g = 0; g < NGROUPS; g++) {
        Group *gr = &s_groups[g];
        gr->spr = (Sprite *)calloc((size_t)gr->count, sizeof(Sprite));
        for (int i = 0; i < gr->count; i++) {
            Sprite *s = &gr->spr[i];
            s->id = gr->first_id + i * gr->id_step;
            for (int c = 0; c < 4; c++) s->color[c] = 0xffff;
            s->alpha_test = 1;
            s->blend = (gr->flags & F_BLEND) ? 1 : 0;
            const DfEntry *e = df_find(&df, "RGBA", s->id);
            if (!e) { LOG("missing sprite RGBA%04X", s->id); continue; }
            upload(s, e);
            if (gr->flags & F_HOT_FIXED) { s->hot_x = gr->hx; s->hot_y = gr->hy; }
            if (gr->flags & F_HOT_CENTER) { s->hot_x = (int16_t)(s->w / 2); s->hot_y = (int16_t)(s->h / 2); }
            if (gr->flags & F_FAINT) s->color[3] = 0x1999;
        }
    }
    df_close(&df);
}

Sprite *spr_addr(uint32_t a)
{
    for (int g = 0; g < NGROUPS; g++) {
        Group *gr = &s_groups[g];
        if (a >= gr->addr && a < gr->addr + DESC_SIZE * (uint32_t)gr->count &&
            (a - gr->addr) % DESC_SIZE == 0)
            return &gr->spr[(a - gr->addr) / DESC_SIZE];
    }
    LOG("spr_addr: unknown descriptor 0x%x", a);
    return &s_missing;
}

Sprite *spr_at(uint32_t group_addr, int index)
{
    return spr_addr(group_addr + DESC_SIZE * (uint32_t)index);
}
