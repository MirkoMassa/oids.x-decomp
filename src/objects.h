/*
 * Flying objects (enemies, debris, OIDs), enemy shots, base AI and the
 * collision/scoring passes.
 *
 * Objects: 50 slots; 0..29 enemies/debris, 30..49 OIDs. Original arrays:
 *   type DAT_0005a3c4 (-1 free)  state 613c0 (1 = exploding)  frame 612f8
 *   dir 61294  expl 6135c  aim 61230  avoid 611cc  bank 61168  timer 61104
 *   x 61680 y 615b8 (24.8)  vx 614f0 vy 61428
 * Object types (matched to the manual's score table by points/behaviour):
 *   0 missile, 1/2 hell jet & saucer, 3 guard, 4 burst-orb, 5 sphere,
 *   6 OID, 7 Biocrete mother ship, 9 inducer, 10 reaper.
 * AI: FUN_000113b0. Shots: 30 slots at DAT_00061768 (FUN_00014ba0/14a68,
 * move FUN_0002e630, draw FUN_0002e838). Base AI: FUN_0002c434.
 * Collisions: FUN_000167a8 (objects), FUN_00016fcc (bases), FUN_0001564c
 * (shots vs ship).
 */
#ifndef OIDS_OBJECTS_H
#define OIDS_OBJECTS_H

#include <stdint.h>

#define NUM_OBJ    50
#define NUM_ENEMY  30
#define NUM_ESHOT  30

typedef struct {
    int16_t type, state, frame, dir, expl, aim, avoid, bank, timer;
    int32_t x, y, vx, vy;
} Obj;

typedef struct {
    int8_t  on, age;
    int32_t x, y, vx, vy;
} EShot;

extern Obj   g_obj[NUM_OBJ];
extern EShot g_eshot[NUM_ESHOT];

void objects_init(void);          /* tables + collision masks (after lib_open) */
void objects_reset(void);
int  oids_remaining(void);        /* FUN_00034a0c */

void objects_tick(void);          /* base AI (FUN_0002c434) + object AI (FUN_000113b0) */
void eshots_tick(void);           /* FUN_0002e630 */
void objects_timers_tick(void);   /* FUN_000149d8 + FUN_0002e314: explosion timers */
void collisions_frame(void);      /* collision/scoring passes */
void objects_draw(int cam_x, int cam_y);
int  base_draw_explosion(int i, int cam_x, int cam_y);   /* FUN_0002e170 */

/* Shared geometry helpers (see objects.c for the original routines). */
void vec_towards(int32_t x1, int32_t y1, int32_t x2, int32_t y2, int spd, int32_t *ox, int32_t *oy);
int  atan32(int32_t x1, int32_t y1, int32_t x2, int32_t y2);
int  steer(int ox, int oy, int32_t vx, int32_t vy, int tx, int ty);
int  avoid(int32_t fx, int32_t fy, int32_t vx, int32_t vy, int16_t *dir);

void debug_open_jails(void);

/* NovaBomb (DAT_00061982 state 0 none/1 flying/2 fireball, 61980 age,
 * 61978 anim, 6197e held, 6197c fireball frame, 61994/61990 pos,
 * 61988/61984 velocity, 6198e/6198c collision origin). */
struct Mask;
typedef struct {
    int16_t state, age, anim, held, frame, cx, cy, h;
    int32_t x, y, vx, vy;
    uint32_t teleport_until;
    const struct Mask *mask;
} Nova;
extern Nova g_nova;
void nova_fire(void);
void nova_tick(int key_down);
void nova_damage(void);
void nova_draw(int cam_x, int cam_y);

#endif
