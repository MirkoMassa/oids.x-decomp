#include "weapons.h"
#include "game.h"
#include "gfx.h"
#include "orig.h"
#include "sound.h"
#include "sprites.h"
#include "terrain.h"

#include <SDL_opengl.h>
#include <string.h>

Photon g_photons[NUM_PHOTONS];

static uint16_t s_palette[16][3];   /* 0x5a258: {index, r, g, b} x 16 */
static int16_t  s_fade[8];          /* 0x5b678 */
static int16_t  s_dir_x[32], s_dir_y[32];

#define SPR_PHOTON_HIT 0x71d00u     /* 4 frames, ids 0x59..0x5c */

void weapons_init(void)
{
    for (int i = 0; i < 16; i++)
        for (int c = 0; c < 3; c++) s_palette[i][c] = orig_u16(0x5a258 + 8u * (uint32_t)i + 2u + 2u * (uint32_t)c);
    orig_s16_array(0x5b678, s_fade, 8);
    orig_s16_array(0x5a2d8, s_dir_x, 32);
    orig_s16_array(0x5a318, s_dir_y, 32);
}

void weapons_reset(void) { memset(g_photons, 0, sizeof g_photons); }

void draw_dot(int x, int y, int big, int color)
{
    const uint16_t *c = s_palette[color & 15];
    glColor3us(c[0], c[1], c[2]);
    glPointSize(gfx_dpi());
    glBegin(GL_POINTS);
    float px = (float)(x * 2) + 0.5f, py = (float)(y * 2) + 0.5f;
    glVertex2f(px, py);
    if (big) { glVertex2f(px, py + 1); glVertex2f(px + 1, py); glVertex2f(px + 1, py + 1); }
    glEnd();
}

void sound_at(int x, int y, int idx)
{
    int dx = ((g.x - (x - 0x3ff)) & 0x7ff) - 0x3ff;
    if (dx < 0) dx = -dx;
    int dy = g.y - y;
    if (dy < 0) dy = -dy;
    if (dx < (g.view_w >> 1) + 0x40 && dy < (g.view_h >> 1) + 0x40) sound_play(idx);
}

void photon_fire(void)
{
    int s;
    for (s = 0; s < NUM_PHOTONS && g_photons[s].state; s++) {}
    if (s == NUM_PHOTONS) return;
    Photon *p = &g_photons[s];
    int sx = s_dir_x[g.dir], sy = s_dir_y[g.dir];
    p->state = 1;
    p->age = 0;
    p->vx = g.vx + sx * 0x30;
    p->vy = g.vy + sy * 0x30;
    p->x = ((g.fx - g.vx) + sx * 0x20 + 0x700) & 0x7ffff;
    p->y = g.fy + (sy * 0x20 - g.vy) + 0x700;
    sound_play(SND_LASER);
    g.fuel = g.fuel - 1 < 0 ? 0 : g.fuel - 1;
}

static void explode(Photon *p, int shift)
{
    p->state = 2;
    p->age = 0x1b;
    p->vx >>= shift;
    p->vy >>= shift;
    sound_at(p->x >> 8, p->y >> 8, SND_BULLET_EXPLODE);
}

void photons_tick(void)
{
    for (int i = 0; i < NUM_PHOTONS; i++) {
        Photon *p = &g_photons[i];
        if (!p->state) continue;
        if (p->age++ >= 0x1e) { p->state = 0; continue; }
        p->y += p->vy;
        p->x = (p->x + p->vx) & 0x7ffff;
        if (p->y > 0x18f00) { p->y = 0x18f00; p->state = 0; continue; }
        if (terrain_hit(p->x >> 8, p->y >> 8) && p->state != 2) {
            p->state = 2;
            p->age = 0x1b;
            sound_at(p->x >> 8, p->y >> 8, SND_BULLET_EXPLODE);
        }
        if (p->state == 2) { p->vx >>= 4; p->vy >>= 4; }
    }
}

/* FUN_0003f55c: per-frame terrain check (runs in the draw pass). */
static void photons_frame_check(void)
{
    for (int i = 0; i < NUM_PHOTONS; i++) {
        Photon *p = &g_photons[i];
        if (p->state == 1 && terrain_hit(p->x >> 8, p->y >> 8)) explode(p, 2);
    }
}

void photons_draw(int cam_x, int cam_y)
{
    photons_frame_check();
    int cam_m = (cam_x - 0x40) & 0x7ff;
    for (int i = 0; i < NUM_PHOTONS; i++) {
        Photon *p = &g_photons[i];
        int x = p->x >> 8, y = p->y >> 8;
        if (p->state == 1) {
            int k = p->age - 0x1b;
            int color = k < 0 ? 0 : s_fade[k];
            draw_dot(((x - cam_m) & 0x7ff) - 0x40, y - cam_y, 0, color);
        } else if (p->state == 2) {
            spr_draw(spr_at(SPR_PHOTON_HIT, p->age - 0x1b), (((x - 3) - cam_m) & 0x7ff) - 0x40,
                     (y - 3) - cam_y);
        }
    }
}

void palette_rgb(int idx, float *r, float *g_, float *b)
{
    const uint16_t *c = s_palette[idx & 15];
    *r = c[0] / 65535.0f; *g_ = c[1] / 65535.0f; *b = c[2] / 65535.0f;
}
