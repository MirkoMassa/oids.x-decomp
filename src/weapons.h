/*
 * Player photons (10 slots). Original arrays:
 *   state DAT_000619a4 (0 free, 1 flying, 2 exploding)  age DAT_00061998
 *   x DAT_00061a50  y DAT_00061a28 (24.8)  vx DAT_00061a00  vy DAT_000619d8
 * Fire FUN_0003f228, move FUN_0003f3a8, terrain check FUN_0003f55c,
 * draw FUN_0003f66c.
 */
#ifndef OIDS_WEAPONS_H
#define OIDS_WEAPONS_H

#include <stdint.h>

#define NUM_PHOTONS 10

typedef struct {
    int8_t  state, age;
    int32_t x, y, vx, vy;
} Photon;

extern Photon g_photons[NUM_PHOTONS];

void weapons_init(void);
void weapons_reset(void);
void photon_fire(void);
void photons_tick(void);
void photons_draw(int cam_x, int cam_y);

/* Plays sound idx if (x,y) is near the ship (FUN_0003d8fc). */
void sound_at(int x, int y, int idx);
/* FUN_0002c0f8: palette-coloured dot at logical (x,y); big = 2x2. */
void draw_dot(int x, int y, int big, int color);

/* 16-colour palette at 0x5a258 as floats. */
void palette_rgb(int idx, float *r, float *g, float *b);

#endif
