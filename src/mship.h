/*
 * The player's mothership: drops the ship at the start of each life, comes
 * back to pick up a full load of OIDs (or when none remain), refuels the
 * docked ship and finishes the planetoid.
 *
 * Original globals:
 *   present DAT_00062b70  state DAT_00062b4a (0 pick-up, 1 leave/release,
 *   2 arrive, 3/4 home-planetoid landing)  x/y DAT_00062b6c/62b68 (24.8)
 *   vx/vy DAT_00062b60/62b5c  clamp DAT_00062b50  chute DAT_00062b4e/62b4c
 *   avoid timer/target DAT_00062b58/62b56/62b54  hit flash DAT_00062b52
 * Logic FUN_00032864, spawn FUN_00032748, integrate FUN_00033c44/33b78,
 * dock position FUN_00033840, draw FUN_00033934, collisions FUN_00015a78,
 * new life FUN_00033e5c.
 */
#ifndef OIDS_MSHIP_H
#define OIDS_MSHIP_H

#include <stdint.h>

typedef struct {
    int16_t present, state, clamp, chute, chute_anim;
    int16_t avoid_timer, avoid_tx, avoid_ty, flash;
    int16_t ix, iy;
    int32_t x, y, vx, vy;
} Mothership;

extern Mothership g_ms;

void mship_init(void);          /* builds the hull collision mask */
void mship_new_life(void);      /* FUN_00033e5c: ship docked in an arriving mothership */
void mship_tick(void);          /* FUN_00032864 */
void mship_collisions(void);    /* FUN_00015a78 */
void mship_draw(int cam_x, int cam_y);

#endif
