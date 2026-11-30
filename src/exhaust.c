/*
 * Exhaust smoke (C++ class cExhaust in the original: emit FUN_00023e28,
 * update FUN_00023ed4, draw FUN_00024138). 31 emitters (objects 0..29 and
 * the ship) of 32 puffs each, drawn with sprite 0x386.
 */
#include "exhaust.h"
#include "app.h"
#include "game.h"
#include "gfx.h"
#include "sprites.h"
#include "terrain.h"

#include <string.h>

typedef struct {
    int32_t x, y, vx, vy;
    float   scale, alpha, angle;
    int     spin;
    int     on;
} Puff;

static Puff s_puff[EXHAUST_EMITTERS][32];

void exhaust_reset(void) { memset(s_puff, 0, sizeof s_puff); }

void exhaust_emit(int e, int32_t x, int32_t y, int32_t vx, int32_t vy)
{
    for (int i = 0; i < 32; i++) {
        Puff *p = &s_puff[e][i];
        if (p->on) continue;
        p->x = x; p->y = y; p->vx = vx; p->vy = vy;
        p->scale = 0.0625f; p->alpha = 0.35f; p->angle = 0;
        p->spin = (int)((rnd() >> 8) & 0x1f);
        if ((rnd() >> 8) & 1) p->spin = -p->spin;
        p->on = 1;
        return;
    }
}

void exhaust_tick(int e)
{
    for (int i = 0; i < 32; i++) {
        Puff *p = &s_puff[e][i];
        if (!p->on) continue;
        p->alpha -= 0.06f;
        if (p->alpha <= 0) { p->on = 0; continue; }
        if (terrain_hit((int16_t)(p->x >> 8), (int16_t)(p->y >> 8))) p->vx = p->vy = 0;
        p->x = (p->x + p->vx) & 0x7ffff;
        p->y += p->vy;
        p->scale += 0.036f;
        p->vx = (int32_t)(p->vx * 0.75f);
        p->vy = (int32_t)(p->vy * 0.75f);
        p->angle += (float)p->spin;
    }
}

void exhaust_draw(int cam_x, int cam_y)
{
    if (!g_prefs.exhaust) return;
    Sprite s = *spr_addr(0x6de94u);
    int cam_m = (cam_x - 0x40) & 0x7ff;
    for (int e = 0; e < EXHAUST_EMITTERS; e++)
        for (int i = 0; i < 32; i++) {
            Puff *p = &s_puff[e][i];
            if (!p->on) continue;
            s.color[3] = (uint16_t)(65535.0f * p->alpha);
            s.angle = p->angle;
            spr_draw_px(&s, (float)(((((p->x >> 8) - cam_m) & 0x7ff) - 0x40) * 2),
                        (float)(((p->y >> 8) - cam_y) * 2), p->scale);
        }
}
