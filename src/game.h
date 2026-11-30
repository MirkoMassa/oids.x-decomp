/*
 * Core game state and the fixed-rate logic tick.
 *
 * Logic runs at the original rate: one tick every 83 ms (DAT_0005b3d4=0x53),
 * rendering interpolates between the last two ticks like FUN_000308e0.
 */
#ifndef OIDS_GAME_H
#define OIDS_GAME_H

#include "galaxy.h"
#include <stdint.h>

#define TICK_MS 83

enum {
    IN_LEFT = 1 << 0, IN_RIGHT = 1 << 1, IN_THRUST = 1 << 2, IN_FIRE = 1 << 3,
    IN_BOMB = 1 << 4, IN_SHIELD = 1 << 5, IN_RECHARGE = 1 << 6,
};

typedef struct {
    /* Player ship (names = original globals). */
    int32_t fx, fy;        /* DAT_0005a23c / DAT_0005a240: 24.8 fixed */
    int32_t vx, vy;        /* DAT_00062bb4 / DAT_00062bb0 */
    int16_t x, y;          /* DAT_00062bae / DAT_00062bac */
    int16_t dir;           /* DAT_00062b9a: 0..30 even, 0 = up */
    int16_t thrusting;     /* DAT_00062b92 */
    int16_t shield_on;     /* DAT_00062b90 */
    int16_t recharging;    /* DAT_00062b84 */
    int16_t landed;        /* DAT_00062b8c */
    int16_t bounce_timer;  /* DAT_00062b88 */
    int16_t dead;          /* DAT_00062b98 */
    int16_t dead_timer;    /* DAT_00062b96 */
    int32_t fuel;          /* DAT_0005a252, max 0x3fff */
    int16_t shield;        /* DAT_0005a24c, max 0xff */
    int16_t ships;         /* DAT_0005a250 */
    int16_t anim;          /* DAT_00062c1a toggle */
    int     game_over;     /* DAT_0005a228 */

    /* Camera (DAT_00062b76 / DAT_00062b72) and view size in logical units. */
    int16_t cam_x, cam_y;
    int16_t view_w, view_h;

    /* Mission state. */
    int16_t oids_carried;  /* DAT_00062b82 (max 8) */
    int16_t docked;        /* DAT_00062b86 */
    int16_t mship_present; /* DAT_00062b70 */
    int16_t near_ground;   /* DAT_00062bd2: ship within 0x27 of the ground */
    int16_t phase;         /* DAT_00062be0 (0x37 = mission complete) */
    uint8_t score[8];      /* DAT_00062bc8: decimal digits, [7] = ones */
    uint8_t settings[16];  /* DAT_00062c20: planetoid settings (enable object types) */
    uint32_t rng;          /* DAT_0005a230 */
    int32_t aggr;          /* DAT_0005a238: enemy fire/spawn rate, grows each tick */
    int16_t spawn_rate;    /* DAT_0005a226 */
    int16_t shield_dmg;    /* DAT_0005a224 */
    uint32_t oid_scared_until;   /* DAT_00062bd4 (ms) */
    uint32_t teleport_until;     /* DAT_00062ba4 (ms) */
    int16_t c10, c12, c14, c16, c18;   /* FUN_0002e57c tick counters */
    int     humm_on;       /* DAT_00061a78 */
    int16_t novas;         /* DAT_0006197a: NovaBombs on board (max 4) */
    int16_t oids_rescued_mod8;   /* DAT_00062b80: bonus ship every 8 */
    int16_t oids_delivered;      /* DAT_00062b7e: total rescued this galaxy */
    int16_t planetoid_start;     /* DAT_00062be2: first drop of a planetoid */
    int16_t all_rescued_msg;     /* DAT_00062b7a */
    int     planetoid_complete;  /* DAT_0005a22c */
    int     registered;          /* registration state (not ported yet: 0) */
    int     bonus_given;         /* DAT_0006a4a4 */
    int16_t shield_flash;        /* DAT_0005b68c */
    int16_t oid_wave;            /* DAT_0007346e */

    int     tick;
    const Galaxy    *galaxy;
    const Planetoid *planetoid;
    int     planetoid_index;
} Game;

extern Game g;

/* LCG used for all randomness (DAT_0005a230 = x * -0x44bf19d3 + 11). */
static inline uint32_t rnd(void) { g.rng = g.rng * 0xBB40E62Du + 11u; return g.rng; }
/* Signed shortest horizontal distance a - b on the 2048-wide world. */
static inline int wrapd(int a, int b) { return ((a - (b - 0x3ff)) & 0x7ff) - 0x3ff; }
static inline int iabs_(int v) { return v < 0 ? -v : v; }
/* Game clock in ms (stands in for TickCount/UpTime). */
static inline uint32_t game_ms(void) { return (uint32_t)g.tick * TICK_MS; }

void score_add(int amount, int digit);     /* FUN_0003d9e4 */
void ship_destroyed(int play_sound);       /* FUN_00040810 */
void shield_damage(int amount);            /* FUN_000401a4 */

void game_init_tables(void);
void game_start_planetoid(const Galaxy *gal, int index);
void game_tick(unsigned input);
void game_render(float alpha, int win_w, int win_h);

#endif
