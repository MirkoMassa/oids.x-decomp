/*
 * Port of the OIDS.X object/base AI and collision code. Every function names
 * the original routine it reproduces; control flow follows the decompiled
 * code closely (including its quirks) so behaviour matches the original.
 */
#include "objects.h"
#include "bases.h"
#include "game.h"
#include "gfx.h"
#include "lib.h"
#include "orig.h"
#include "sound.h"
#include "sprites.h"
#include "terrain.h"
#include "weapons.h"
#include "exhaust.h"

#include <string.h>

Obj   g_obj[NUM_OBJ];
EShot g_eshot[NUM_ESHOT];

/* ---- tables from the original __data section ---- */
static int16_t T_sin[32], T_cos[32];       /* 0x5a2d8 / 0x5a318 */
static int16_t T_maxspd[12];               /* 0x5a428 */
static int16_t T_maxcount[12];             /* 0x5a440 */
static int8_t  T_prio[12];                 /* 0x5a458 */
static int8_t  T_score[12];                /* 0x5a464 */
static int8_t  T_oidfr[16];                /* 0x5a470 */
static int16_t T_sprbase[12];              /* 0x5a680 */
static int16_t T_height[12];               /* 0x5a698 */
static int16_t T_sprw[110];                /* 0x5a6b0 */
static int16_t T_bank[12];                 /* 0x5ae28 */
static int16_t T_ad50[32], T_ad90[32], T_add0[12], T_addc[6], T_ade8[32];
static int16_t T_ae40[32], T_ae80[32], T_aec0[32], T_af00[32], T_af40[32];
static int16_t T_af80[32], T_afc0[32], T_b000[32];
static int16_t T_launch[30];               /* 0x5b338 */
static int16_t T_repfr[8];                 /* 0x5b378 */
static int16_t T_homespawn[8];             /* 0x5b388 */
static int16_t T_padoff[4];                /* 0x5b398 */
static int16_t T_dirinc[32], T_dirdec[32]; /* 0x5b2b8 / 0x5b2f8 */
static int16_t T_bheight[24];              /* 0x5a578 */
static int16_t T_bwidth[60];               /* 0x5a5a8 */
static int8_t  T_bscore[24], T_bscore2[24];/* 0x5a620 / 0x5a638 */
static int16_t T_bframe[24];               /* 0x5a548 */
static int8_t  T_bigx1[20], T_bigx2[20];   /* 0x5b040 / 0x5b054 */
static int16_t T_exx[32], T_exy[32];       /* 0x5b0a0 / 0x5b0e0 */
static int8_t  T_exf2[16], T_exf1[16];     /* 0x5b06c / 0x5b07c */

/* ---- collision masks (built from OIDS.LIB) ---- */
static Mask M_ship[16], M_shield, M_photon, M_obj[106], M_base[57];
static Mask M_nova[4], M_novaexp[10];
Nova g_nova;

#define SPR_OBJ      0x6ea30u
#define SPR_EXPL     0x718f0u
#define SPR_BIGEXPL  0x714e0u
#define SPR_MSHIP    0x70508u
#define SPR_ESHOT    0x70918u

void objects_init(void)
{
    orig_s16_array(0x5a2d8, T_sin, 32);
    orig_s16_array(0x5a318, T_cos, 32);
    orig_s16_array(0x5a428, T_maxspd, 12);
    orig_s16_array(0x5a440, T_maxcount, 12);
    for (int i = 0; i < 12; i++) {
        T_prio[i] = (int8_t)orig_u8(0x5a458 + (uint32_t)i);
        T_score[i] = (int8_t)orig_u8(0x5a464 + (uint32_t)i);
    }
    for (int i = 0; i < 16; i++) T_oidfr[i] = (int8_t)orig_u8(0x5a470 + (uint32_t)i);
    orig_s16_array(0x5a680, T_sprbase, 12);
    orig_s16_array(0x5a698, T_height, 12);
    orig_s16_array(0x5a6b0, T_sprw, 110);
    orig_s16_array(0x5ae28, T_bank, 12);
    orig_s16_array(0x5ad50, T_ad50, 32);
    orig_s16_array(0x5ad90, T_ad90, 32);
    orig_s16_array(0x5add0, T_add0, 12);
    orig_s16_array(0x5addc, T_addc, 6);
    orig_s16_array(0x5ade8, T_ade8, 32);
    orig_s16_array(0x5ae40, T_ae40, 32);
    orig_s16_array(0x5ae80, T_ae80, 32);
    orig_s16_array(0x5aec0, T_aec0, 32);
    orig_s16_array(0x5af00, T_af00, 32);
    orig_s16_array(0x5af40, T_af40, 32);
    orig_s16_array(0x5af80, T_af80, 32);
    orig_s16_array(0x5afc0, T_afc0, 32);
    orig_s16_array(0x5b000, T_b000, 32);
    orig_s16_array(0x5b338, T_launch, 30);
    orig_s16_array(0x5b378, T_repfr, 8);
    orig_s16_array(0x5b388, T_homespawn, 8);
    orig_s16_array(0x5b398, T_padoff, 4);
    orig_s16_array(0x5b2b8, T_dirinc, 32);
    orig_s16_array(0x5b2f8, T_dirdec, 32);
    orig_s16_array(0x5a578, T_bheight, 24);
    orig_s16_array(0x5a5a8, T_bwidth, 60);
    orig_s16_array(0x5a548, T_bframe, 24);
    for (int i = 0; i < 24; i++) {
        T_bscore[i] = (int8_t)orig_u8(0x5a620 + (uint32_t)i);
        T_bscore2[i] = (int8_t)orig_u8(0x5a638 + (uint32_t)i);
    }
    orig_s16_array(0x5b0a0, T_exx, 32);
    orig_s16_array(0x5b0e0, T_exy, 32);
    for (int i = 0; i < 16; i++) { T_exf2[i] = (int8_t)orig_u8(0x5b06c + (uint32_t)i); T_exf1[i] = (int8_t)orig_u8(0x5b07c + (uint32_t)i); }
    for (int i = 0; i < 20; i++) {
        T_bigx1[i] = (int8_t)orig_u8(0x5b040 + (uint32_t)i);
        T_bigx2[i] = (int8_t)orig_u8(0x5b054 + (uint32_t)i);
    }

    /* Mask sources (LIB item numbers, see re/NOTES.md). */
    for (int d = 0; d < 16; d++) lib_build_mask(1 + 3 * d, &M_ship[d]);
    lib_build_mask(49, &M_shield);
    lib_build_mask(182, &M_photon);
    for (int k = 0; k < 106; k++) lib_build_mask(0x12a + k, &M_obj[k]);
    for (int k = 0; k < 57; k++) lib_build_mask(124 + k, &M_base[k]);
    for (int k = 0; k < 4; k++) lib_build_mask(193 + k, &M_nova[k]);
    for (int k = 0; k < 10; k++) lib_build_mask(113 + k, &M_novaexp[k]);
}

void objects_reset(void)
{
    memset(g_obj, 0, sizeof g_obj);
    for (int i = 0; i < NUM_OBJ; i++) g_obj[i].type = -1;
    memset(g_eshot, 0, sizeof g_eshot);
    memset(&g_nova, 0, sizeof g_nova);
}

/* ===================================================================== */
/* Geometry helpers                                                       */
/* ===================================================================== */

/* FUN_0002b4e8: vector of Chebyshev length spd from (x1,y1) towards (x2,y2). */
void vec_towards(int32_t x1, int32_t y1, int32_t x2, int32_t y2, int spd, int32_t *ox, int32_t *oy)
{
    int32_t dy = y2 - y1;
    int32_t dx = ((x2 - (x1 - 0x3ffff)) & 0x7ffff) - 0x3ffff;
    if (iabs_(dy) < iabs_(dx)) {
        int16_t q = (int16_t)(dx / spd);
        if (q) dy = dy / iabs_(q);
        *ox = dx < 0 ? -spd : spd;
        *oy = dy;
    } else {
        int16_t q = (int16_t)(dy / spd);
        if (q) dx = dx / iabs_(q);
        *oy = dy < 0 ? -spd : spd;
        *ox = dx;
    }
}

/* FUN_0002b6c8 (+ FUN_0002b5b8): direction 0..31 from (x1,y1) to (x2,y2).
 * The 8 octant tables are contiguous in memory; out-of-range indices read
 * into the next table exactly as the original does. */
int atan32(int32_t x1, int32_t y1, int32_t x2, int32_t y2)
{
    int32_t dx = ((x2 - (x1 - 0x3ffff)) & 0x7ffff) - 0x3ffff;
    int32_t dy = y2 - y1;
    int32_t a, b;
    if (dx == 0 && dy == 0) { a = g.anim ? 15 : -15; b = 0; }
    else if (iabs_(dy) < iabs_(dx)) {
        int16_t s = (int16_t)(dx >> 4);
        if (s) dy = dy / iabs_(s);
        a = dx < 0 ? -15 : 15; b = dy;
    } else {
        int16_t s = (int16_t)(dy >> 4);
        if (s) dx = dx / iabs_(s);
        b = dy < 0 ? -15 : 15; a = dx;
    }
    int16_t sa = (int16_t)a, sb = (int16_t)b;
    uint32_t tab; int idx;
    if (sa < 0) {
        if (sb < 0) { if (sa < sb) { tab = 0x5b278; idx = -sb; } else { tab = 0x5b298; idx = -sa; } }
        else        { if (sb < -sa) { tab = 0x5b238; idx = sb; } else { tab = 0x5b258; idx = -sa; } }
    } else {
        if (sb < 0) { if (-sb < sa) { tab = 0x5b1b8; idx = -sb; } else { tab = 0x5b1d8; idx = sa; } }
        else        { if (sb < sa)  { tab = 0x5b1f8; idx = sb; } else { tab = 0x5b218; idx = sa; } }
    }
    return orig_s16(tab + 2u * (uint32_t)idx) & 31;
}

/* FUN_0002b3b8: velocity of speed spd from (x1,y1,v1) that intercepts a
 * target at (x2,y2) moving with v2 (3 refinement passes). */
static void intercept(int32_t x1, int32_t y1, int32_t vx1, int32_t vy1, int32_t x2, int32_t y2,
                      int32_t vx2, int32_t vy2, int spd, int32_t *ox, int32_t *oy)
{
    int16_t dvx = (int16_t)(vx2 - vx1), dvy = (int16_t)(vy2 - vy1);
    int32_t dxw = ((x2 - (x1 - 0x3ffff)) & 0x7ffff) - 0x3ffff;
    int32_t d = iabs_(y2 - y1);
    if (d < iabs_(dxw)) d = iabs_(dxw);
    int32_t px = x2, py = y2;
    for (int k = 0; k < 3; k++) {
        int16_t t = (int16_t)(d / spd);
        px = x2 + dvx * t;
        py = y2 + dvy * t;
        int32_t ex = ((px - (x1 - 0x3ffff)) & 0x7ffff) - 0x3ffff;
        d = iabs_(py - y1);
        if (d < iabs_(ex)) d = iabs_(ex);
    }
    vec_towards(x1, y1, px, py, spd, ox, oy);
    *ox += vx1;
    *oy += vy1;
}

/* FUN_0002b7f0: steering target direction for an object at (ox,oy). */
int steer(int ox, int oy, int32_t vx, int32_t vy, int tx, int ty)
{
    int d = iabs_(wrapd(ox, tx)), dy = iabs_(oy - ty);
    if (d < dy) d = dy;
    int32_t ax, ay;
    vec_towards((ox & 0xffffff) << 8, (oy & 0xffffff) << 8,
                ((ox + (int16_t)(vx >> 5)) & 0x7ff) << 8, ((oy + (int16_t)(vy >> 5)) & 0xffffff) << 8,
                (d >> 2) | 1, &ax, &ay);
    return atan32(((ox + (int16_t)ax) & 0x7ff) << 8, ((oy + (int16_t)ay) & 0xffffff) << 8,
                  (tx & 0xffffff) << 8, (ty & 0xffffff) << 8);
}

/* One step of turning dir towards tgt (the inline idiom in FUN_000113b0).
 * Returns 1 if dir == tgt afterwards. */
static int turn(int16_t *dir, int tgt)
{
    int d = *dir;
    if ((((tgt - (d - 15)) & 31) - 15) < 0) *dir = (int16_t)((d - 1) & 31);
    else if (d != tgt) *dir = (int16_t)((d + 1) & 31);
    return *dir == tgt;
}

/* FUN_0002b910 */
static void rotate_towards(int16_t *dir, int target)
{
    int d = *dir;
    if (target == d) return;
    if (target < d) *dir = (d - target < 16) ? T_dirdec[d & 31] : T_dirinc[d & 31];
    else            *dir = (target - d < 16) ? T_dirinc[d & 31] : T_dirdec[d & 31];
}

/* FUN_0004021c: terrain look-ahead; steers dir away and returns hit code. */
int avoid(int32_t fx, int32_t fy, int32_t vx, int32_t vy, int16_t *dir)
{
    int h = terrain_hit((int16_t)(fx >> 8) + (int16_t)(vx >> 2), (int16_t)(fy >> 8) + (int16_t)(vy >> 2));
    if (h == 0) return 0;
    rotate_towards(dir, (h == 1 || h == 3) ? 0 : 0x10);
    return h;
}

/* FUN_0002b27c: approximate distance (×16) and direction to a base. */
static int dist_dir(int x1, int y1, int x2, int y2, int *dir)
{
    int16_t dx = (int16_t)(wrapd(x2, x1) << 4), dy = (int16_t)((y2 - y1) << 4);
    int d = atan32(0, 0, dx, dy);
    *dir = d;
    int r;
    if (iabs_(dy) < iabs_(dx)) {
        int s = T_sin[d] >> 1;
        r = s ? dx / s : dx >> 4;
    } else {
        int s = T_cos[d] >> 1;
        r = s ? dy / s : dy >> 4;
    }
    return iabs_((int16_t)r);
}

/* ===================================================================== */
/* Spawning                                                               */
/* ===================================================================== */

/* FUN_00014ba0 */
static void eshot_spawn(int32_t x, int32_t y, int32_t vx, int32_t vy)
{
    for (int s = 0; s < NUM_ESHOT; s++) {
        if (g_eshot[s].on) continue;
        g_eshot[s] = (EShot){ 1, 0, x, y, vx, vy };
        sound_at(x >> 8, y >> 8, SND_ENEMY_FIRING);
        return;
    }
}

/* FUN_00014a68: ground-base shot aimed at the ship. */
static void base_shot(int32_t x, int32_t y)
{
    for (int s = 0; s < NUM_ESHOT; s++) {
        if (g_eshot[s].on) continue;
        EShot *e = &g_eshot[s];
        e->on = 1; e->age = 0; e->x = x; e->y = y;
        intercept(x, y, 0, 0, g.fx + 0x700, g.fy + 0x600, g.vx, g.vy, 0x400, &e->vx, &e->vy);
        sound_at(x >> 8, y >> 8, SND_ENEMY_FIRING);
        return;
    }
}

static void obj_clear(Obj *o)
{
    o->state = o->expl = o->frame = o->dir = o->aim = o->avoid = o->bank = o->timer = 0;
}

/* FUN_00014e48: spawn an enemy of type t (slots 0..29), honouring per-type
 * limits; a negative limit may recycle a lower-priority far-away slot. */
static int obj_spawn(int32_t x, int32_t y, int t)
{
    int counts[13] = { 0 };   /* [0] = free slots, [k+1] = type k */
    for (int i = 0; i < NUM_ENEMY; i++) {
        int ty = g_obj[i].type;
        if (ty >= -1 && ty < 12) counts[ty + 1]++;
    }
    int lim = iabs_(T_maxcount[t]);
    if (counts[t + 1] >= lim) return -1;
    int slot = -1;
    if (counts[0] == 0) {
        if (T_maxcount[t] < 0)
            for (int i = 0; i < NUM_ENEMY && slot < 0; i++) {
                int ty = g_obj[i].type;
                if (ty >= 0 && T_prio[ty] < T_prio[t] &&
                    iabs_(((g_obj[i].x - (g.fx - 0x3ffff)) & 0x7ffff) - 0x3ffff) > 0x12c00)
                    slot = i;
            }
    } else {
        for (int i = 0; i < NUM_ENEMY && slot < 0; i++) if (g_obj[i].type == -1) slot = i;
    }
    if (slot < 0) return -1;
    Obj *o = &g_obj[slot];
    o->x = x; o->y = y; o->type = (int16_t)t;
    vec_towards(x, y, g.fx, g.fy, T_maxspd[t], &o->vx, &o->vy);
    obj_clear(o);
    return slot;
}

/* FUN_00014d3c: four spheres flying out diagonally. */
static void burst(int32_t x, int32_t y)
{
    static const int32_t v[4][2] = { { 0x800, -0x800 }, { 0x800, 0x800 }, { -0x800, 0x800 }, { -0x800, -0x800 } };
    for (int k = 0; k < 4; k++) {
        int s = obj_spawn(x, y, 5);
        if (s < 0) return;
        g_obj[s].vx = v[k][0];
        g_obj[s].vy = v[k][1];
    }
}

/* FUN_00015150: release an OID (slots 30..49). */
static int oid_spawn(int32_t x, int32_t y)
{
    int n = 0;
    for (int i = NUM_ENEMY; i < NUM_OBJ; i++) if (g_obj[i].type == 6) n++;
    if (n >= iabs_(orig_s16(0x5a44c))) return -1;
    int slot = -1;
    for (int i = NUM_ENEMY; i < NUM_OBJ && slot < 0; i++) if (g_obj[i].type == -1) slot = i;
    for (int i = NUM_ENEMY; i < NUM_OBJ && slot < 0; i++)
        if (iabs_(((g_obj[i].x - (g.fx - 0x3ffff)) & 0x7ffff) - 0x3ffff) > 0xc800) slot = i;
    if (slot < 0) return -1;
    Obj *o = &g_obj[slot];
    o->x = x; o->y = y; o->vx = o->vy = 0; o->type = 6;
    obj_clear(o);
    o->bank = 6;
    return slot;
}

/* FUN_00015334: a destroyed jail releases n OIDs. */
static void jail_release(int x, int y, int n)
{
    int32_t fx = (x & 0xffffff) << 8;
    do { oid_spawn(fx, ((y - 7) & 0xffffff) << 8); fx += 0x500; } while (--n > 0);
}

/* FUN_0002e454: the tower bursts into photons and spheres. */
static void tower_burst(int x, int y)
{
    int32_t fx = (x & 0xffffff) << 8, fy = (y & 0xffffff) << 8;
    for (int k = 0; k < 9; k++) {
        eshot_spawn(fx, fy, T_sin[k] << 7, T_cos[k] << 7);
        if (k != 8) eshot_spawn(fx, fy, T_sin[31 - k] << 7, T_cos[31 - k] << 7);
        int s = obj_spawn((fx - 3) & 0x7ffff, (fy - 3) & 0x7ffff, 5);
        if (s >= 0) {
            int d = (8 - 2 * k) & 31;
            g_obj[s].vx = T_sin[d] << 5;
            g_obj[s].vy = T_cos[d] << 5;
        }
    }
}

int oids_remaining(void)
{
    for (int i = 0; i < NUM_BASE_SLOTS; i++)
        if (g_bases[i].type == 10 || g_bases[i].type == 11) return 1;
    for (int i = NUM_ENEMY; i < NUM_OBJ; i++) if (g_obj[i].type == 6) return 1;
    return 0;
}

/* ===================================================================== */
/* Object movement and AI (FUN_000153ac, FUN_000113b0)                    */
/* ===================================================================== */

static void obj_move(Obj *o)
{
    int m = T_maxspd[o->type];
    o->vy += 3;
    if (o->vx > m) o->vx = m; else if (o->vx < -m) o->vx = -m;
    if (o->vy > m) o->vy = m; else if (o->vy < -m) o->vy = -m;
    int32_t ny = o->y + o->vy;
    o->x = (o->x + o->vx) & 0x7ffff;
    o->y = ny;
    if (ny > 0x18f00) { o->type = -1; return; }
    if (o->y < 0) { o->y = 0; o->vy = 0; return; }
    int idx = (int)(o - g_obj);
    if (o->state == 1 || idx >= NUM_ENEMY || o->type > 3) return;
    if (o->type == 0) {     /* missile: smoke behind it */
        int k = (o->dir + 16) & 31;
        exhaust_emit(idx, (o->x + T_exx[k] * 0x20 + 0x800) & 0x7ffff, o->y + T_exy[k] * 0x20 + 0x900,
                     o->vx + T_exx[k] * 0x30, o->vy + T_exy[k] * 0x30);
    } else {
        int k = o->type == 3 ? 0x10 : o->type == 2 ? T_exf2[o->frame & 15] : T_exf1[o->frame & 15];
        k &= 31;
        exhaust_emit(idx, (o->x + (T_sin[k] << 5) + 0x700) & 0x7ffff, o->y + (T_cos[k] << 5) + 0x700,
                     o->vx + T_sin[k] * 0x30, o->vy + T_cos[k] * 0x30);
    }
}

static void accel(Obj *o, int mul)
{
    o->vx += T_sin[o->dir & 31] * mul;
    o->vy += T_cos[o->dir & 31] * mul;
}

static int near_ship(int ox, int oy, int dx, int dy)
{
    return iabs_(wrapd(g.x, ox)) < dx && iabs_(g.y - oy) < dy;
}

static int oid_bias(void) { return g.anim + (g.oids_carried == 8 ? 4 : 0); }

static void obj_ai(int i)
{
    Obj *o = &g_obj[i];
    int sx = g.x, sy = g.y;
    int left64 = sx - 0x3ff;
    int left60 = ((sx + 5) & 0x7ff) - 0x3ff;
    int avoid_a = 0x14 + 4 * i, avoid_b = avoid_a + 10;
    int t = o->type;
    if (i < NUM_ENEMY) exhaust_tick(i);
    if (t < 0) return;
    if (o->state == 1) { if (t != 6) obj_move(o); return; }

    int ox = (int16_t)(o->x >> 8), oy = (int16_t)(o->y >> 8);
    int32_t l8c, l88;

    if (t != 6) {
        int hit;
        if (iabs_(wrapd(sx, ox)) < (g.view_w >> 1) + 0x40) {
            int a = 1, b = 1, x2 = 12, y2 = oy;
            hit = 1;
            if (terrain_hit(ox + 4, oy) == 0) {
                x2 = T_sprw[T_sprbase[t]] - 4;
                if (terrain_hit(ox + x2, oy) == 0) b = 0;
            }
            if (!b) { y2 = oy + T_height[t] - 4; if (terrain_hit(ox + x2, y2) == 0) a = 0; }
            if (!a && terrain_hit(ox + 4, y2) == 0) hit = 0;
        } else {
            hit = terrain_hit(ox + 8, oy + 8);
        }
        if (hit) {
            sound_at(ox, oy, SND_EXPLODE4);
            o->state = 1; o->expl = 0;
            if (t == 7) {
                o->vx = -o->vx;
                if (g.c18 == 2) o->vx <<= 1;
                if (!g.anim) o->vy = -o->vy;
            } else { o->vx >>= 4; o->vy >>= 4; }
            obj_move(o);
            if (o->type < 0) return;
        }
    }

    switch (t) {
    case 0: {   /* missile: homing */
        if (o->state == 0) { o->state = 2; o->vx = 0; o->vy = -0x200; }
        int tg = steer(ox, oy, o->vx, o->vy, sx, sy);
        turn(&o->dir, tg);
        accel(o, turn(&o->dir, tg) ? 8 : 4);
        o->frame = o->dir >> 1;
        obj_move(o);
        break;
    }
    case 1: {   /* hell jet / saucer A */
        if (((ox - left64) & 0x7ff) - 0x3ff < 0) {
            if (o->bank < 0xb) o->bank++;
        } else if (o->bank > 0) o->bank--;
        switch (o->state) {
        case 0: o->state = 2; o->vy = -0x200; /* fall through */
        case 2:
            o->state = 3;
            o->aim = (!g.near_ground || !g.anim) ? (int16_t)(((rnd() >> 8) & 0xff) - 0x7f) : 0;
            /* fall through */
        case 3:
            if (o->aim == 0) {
                turn(&o->dir, steer(ox, oy, o->vx, o->vy, sx, sy - (iabs_(sx - ox) >> 2) + 0x10));
            } else if (avoid(o->x + 0x800, o->y + 0x1000, o->vx >> 1, o->vy >> 1, &o->dir)) {
                o->avoid = 0x28;
            } else if (avoid(o->x + 0x800, o->y + 0x1000, o->vx, o->vy, &o->dir)) {
                o->avoid = 0x1e;
            } else if (o->avoid == 0) {
                turn(&o->dir, steer(ox, oy, o->vx, o->vy, sx + o->aim, sy));
            } else o->avoid--;
            accel(o, 1);
            obj_move(o);
            o->frame = T_bank[o->bank] + T_ad50[o->dir];
            if (o->aim && near_ship(ox, oy, 0xa0, 0x38)) { o->state = 4; o->timer = 0xf; }
            break;
        case 4: {
            int tg = atan32(o->vx, o->vy, g.vx, g.vy);
            if (turn(&o->dir, tg)) accel(o, 4);
            obj_move(o);
            o->frame = T_bank[o->bank] + T_ad50[o->dir];
            if (--o->timer < 1 ||
                avoid(o->x + 0x800, o->y + 0x1000, o->vx >> 1, o->vy >> 1, &o->dir) ||
                ((g.vx >> 6) == (o->vx >> 6) && (g.vy >> 6) == (o->vy >> 6))) {
                o->state = 5;
                o->dir = T_add0[T_ad50[o->dir]];
                o->timer = 0x12;
            }
            break;
        }
        case 5: {
            intercept(o->x, o->y, o->vx, o->vy, g.fx, g.fy, g.vx, g.vy, 0x400, &l8c, &l88);
            int tg = atan32(0, 0, l8c, l88);
            if (turn(&o->dir, tg)) {
                int k = o->dir;
                o->timer--;
                if (T_ade8[k] && (rnd() >> 9) < (uint32_t)g.aggr)
                    eshot_spawn(o->x + T_sin[k] * 0x20 + 0x700, o->y + T_cos[k] * 0x20 + 0x500, l8c, l88);
            }
            obj_move(o);
            int f = T_ad90[o->dir];
            o->frame = T_bank[o->bank] + f;
            if (o->timer < 1) { o->state = 6; o->dir = T_addc[f]; o->timer = 0x19; }
            break;
        }
        case 6:
            if (avoid(o->x + 0x800, o->y + 0x1400, o->vx >> 1, o->vy >> 1, &o->dir)) o->avoid = 0x1e;
            else if (avoid(o->x + 0x800, o->y + 0x600, o->vx, o->vy, &o->dir)) o->avoid = 0xf;
            else if (o->avoid == 0) turn(&o->dir, atan32(g.fx, o->y + o->vy, o->x, o->y));
            else o->avoid--;
            accel(o, 1);
            obj_move(o);
            o->frame = T_bank[o->bank] + T_ad50[o->dir];
            if (--o->timer < 1) o->state = 2;
            break;
        }
        break;
    }
    case 2: {   /* hell jet / saucer B */
        int st = o->state;
        if (st == 0 || st == 2) {
            if (st == 0) { o->vy = -0x200; o->state = 2; }
            if (!g.near_ground || g.anim) { o->aim = (int16_t)((rnd() >> 0x1a) - 0x20); o->state = 3; }
            else o->aim = 0;
            o->avoid = 0;
            st = 3;
        }
        if (st == 3) {
            if (o->aim == 0) {
                turn(&o->dir, steer(ox, oy, o->vx, o->vy, sx, sy - (iabs_(sx - ox) >> 2) + 0x10));
            } else if (avoid(o->x + 0x800, o->y + 0x1400, o->vx >> 1, o->vy >> 1, &o->dir)) {
                o->avoid = (int16_t)avoid_b;
            } else if (avoid(o->x + 0x800, o->y + 0x600, o->vx, o->vy, &o->dir)) {
                o->avoid = (int16_t)avoid_a;
            } else if (o->avoid == 0) {
                turn(&o->dir, steer(ox, oy, o->vx, o->vy, sx, sy + o->aim));
            } else o->avoid--;
            accel(o, 1);
            obj_move(o);
            o->frame = T_ae40[o->dir];
            if (o->aim && iabs_(wrapd(sx, ox)) < 0xa0 && iabs_(sy - (oy - 0x19)) < 100) {
                o->state = 4;
                o->bank = (int16_t)(T_ae40[o->dir] << 1);
                o->timer = 0x19;
                o->avoid = (o->y > g.fy + 0x1800) ? 0 : 1;
            }
        } else if (st == 5) {
            if (avoid(o->x + 0x800, o->y + 0x1400, o->vx >> 1, o->vy >> 1, &o->dir)) o->avoid = 0x1e;
            else if (avoid(o->x + 0x800, o->y + 0x600, o->vx, o->vy, &o->dir)) o->avoid = 0xf;
            else if (o->avoid == 0) turn(&o->dir, atan32(g.fx, o->y + o->vy, o->x, o->y));
            else o->avoid--;
            accel(o, 1);
            obj_move(o);
            o->frame = T_ae40[o->dir];
            if (--o->timer < 1) o->state = 2;
        } else if (st == 4) {
            intercept(o->x, o->y, o->vx, o->vy, g.fx, g.fy + 0x300, g.vx, g.vy, 0x400, &l8c, &l88);
            int k = atan32(0, 0, l8c, l88);
            int target = (o->avoid == 0 ? T_ae80[k] : T_aec0[k]) << 1;
            int fire_ok = 1;
            if (o->bank != target) {
                o->bank += o->bank < target ? 1 : -1;
                if (o->bank != target) fire_ok = 0;
            }
            if (fire_ok && (o->avoid == 0 ? T_af00[k] : T_af40[k]) && (rnd() >> 9) < (uint32_t)g.aggr)
                eshot_spawn(o->x + T_sin[k] * 0x20 + 0x700, o->y + T_cos[k] * 0x20 + 0x400, l8c, l88);
            obj_move(o);
            o->frame = o->bank >> 1;
            int16_t tmp = 0;
            if (avoid(o->x, o->y, o->vx >> 1, o->vy >> 1, &tmp) || --o->timer < 1) {
                o->state = 5;
                o->dir = 0;
                o->bank >>= 1;
                while (o->bank != T_ae40[o->dir & 31] && o->dir < 32) o->dir++;
                o->dir &= 31;
                o->bank <<= 1;
                o->timer = 0x23;
            }
        }
        break;
    }
    case 3: {   /* guard */
        int st = o->state;
        if (st == 0) { o->vy = -0x200; o->state = (int16_t)(g.anim + 2); st = 2; }
        if (st == 2) {
            o->dir = terrain_hit((ox - 0x10) & 0x7ff, oy + (int16_t)(o->vy >> 5) + 0x30) ? 0x1e : 0x18;
            accel(o, 1);
            obj_move(o);
            if (near_ship(ox, oy, 0x78, 0x20)) o->state = 4;
        } else if (st == 3) {
            o->dir = terrain_hit((ox + 0x20) & 0x7ff, oy + (int16_t)(o->vy >> 5) + 0x2d) ? 2 : 8;
            accel(o, 1);
            obj_move(o);
            if (near_ship(ox, oy, 0x78, 0x20)) o->state = 4;
        } else if (st == 4) {
            intercept(o->x + 0x700, o->y + 0x700, o->vx, o->vy, g.fx + 0x700, g.fy + 0x700, g.vx, g.vy,
                      0x400, &l8c, &l88);
            int k = atan32(0, 0, l8c, l88);
            if (T_af80[k] && (rnd() >> 9) < (uint32_t)g.aggr)
                eshot_spawn(o->x + T_sin[k] * 0x10 + 0x700, o->y + T_cos[k] * 0x10 + 0x700, l8c, l88);
            o->dir = (((ox - left64) & 0x7ff) - 0x3ff < 0) ? 0x1e : 2;
            accel(o, 1);
            obj_move(o);
            if (iabs_(wrapd(sx, ox)) > 0xa0 || iabs_(sy - oy) > 0x40) o->state = (int16_t)(g.anim + 2);
        }
        break;
    }
    case 4: {   /* burst-orb */
        int st = o->state;
        if (st == 0) {
            o->aim = (int16_t)(((rnd() >> 8) & 0xff) + 0x30);
            o->state = (int16_t)(g.anim + 2);
            o->vy = -0x200;
            st = 2;
        }
        if (st == 2 || st == 3) {
            int h = terrain_hit(ox + 7, oy + o->aim);
            o->dir = (st == 2) ? (h ? 0x1e : 0x18) : (h ? 2 : 8);
            accel(o, 1);
            obj_move(o);
            if (near_ship(ox, oy, 0x3c, 0x32)) {
                burst(o->x + 2, o->y + 2);
                o->state = 1;
                sound_at(ox, oy, SND_EXPLODE3);
            }
        }
        break;
    }
    case 5:     /* sphere */
        if (o->state == 0 || o->state == 2) {
            o->state = 2;
            if (((ox - left64) & 0x7ff) - 0x3ff < 0) o->dir = oy < sy ? 0xc : 4;
            else o->dir = oy < sy ? 0x14 : 0x1c;
            accel(o, 4);
            obj_move(o);
        }
        break;
    case 6: {   /* OID */
        uint32_t r80 = 0;
        if (o->bank > 0) o->bank--;
        if (o->dir != 0) o->dir--;
        if (g.phase == 0x37) {
            if (o->state == 2) o->state = 3;
        } else if (g.oids_carried < 8) {
            if (!g.landed && g.near_ground) r80 = rnd() >> 8;
            if (g.landed || (g.near_ground && (r80 & 0x1f) == 5)) {
                o->state = (((ox - left64) & 0x7ff) - 0x3ff < 2) ? 3 : 2;
                if (game_ms() < g.oid_scared_until) o->state = o->state == 3 ? 2 : 3;
            }
        }
        int nearx = 0;
        if (g.near_ground && g.phase != 0x17 && (!g.landed || g.oids_carried == 8)) {
            if (iabs_(((ox - left60) & 0x7ff) - 0x3ff) < 0x14) {
                nearx = 1;
                o->state = (((ox - left64) & 0x7ff) - 0x3ff < 0) ? 2 : 3;
            }
        }
        int st = o->state;
        if (st == 3 || st == 2) {
            int right = st == 3;
            o->vx = right ? 0x100 : -0x100;
            int gnd = terrain_ground_below((ox + (right ? 4 : 2)) & 0x7ff, oy + 7);
            int stop = 0;
            if (gnd == 0) o->vy = -3;
            else {
                int ag = iabs_(gnd);
                if (ag > 2) {
                    r80 = rnd() >> 8;
                    if ((r80 & 7) != 1 || g.landed + 3 < ag) {
                        o->vy = -3; o->vx = 0;
                        o->state = nearx ? 4 : (right ? 2 : 3);
                        if (right) o->frame = 0;
                        stop = 1;
                    }
                }
                if (!stop) o->vy = gnd * 0x100 - 3;
            }
            obj_move(o);
            if (++o->aim > 3) o->aim = 0;
            o->frame = (int16_t)(o->aim + (right ? 4 : 0));
            if ((int)((rnd() >> 8) & 0x7f) <= oid_bias()) o->state = 4;
        } else if (st == 0) {
            o->state = (int16_t)((i & 1) + 2);
            o->vx = 0;
            int yy = oy + 7, xx = (ox + 3) & 0x7ff;
            o->vy = -3;
            int gnd = terrain_ground_below(xx, yy);
            if (iabs_(gnd) > 4) o->type = -1;
            o->y += gnd * 0x100;
            o->dir = 5;
        } else if (st == 5) {
            o->vx = 0;
            int gnd = terrain_ground_below((ox + 3) & 0x7ff, oy + 7);
            o->vy = gnd * 0x100 - 3;
            if (++o->aim > 3) o->aim = 0;
            if (o->aim == 1 && (i & 3) == 1) o->vy = -0x100;
            o->frame = (int16_t)(o->aim + 8);
            obj_move(o);
            if (++o->avoid > 8 && ((rnd() >> 8) & 0xf) == 5) { o->avoid = 0; o->state = (int16_t)(g.anim + 2); }
        } else if (st == 4) {
            o->avoid = 0;
            o->state = 5;
            if (!g.landed) sound_at(ox, oy, SND_OID_PLEA);
        }
        break;
    }
    case 7: {   /* Biocrete mother ship */
        int st = o->state;
        if (st == 0) {
            if (iabs_(((g.fx - (o->x - 0x3ffff)) & 0x7ffff) - 0x3ffff) > 0xc7ff || iabs_(g.fy - o->y) > 0xc7ff) {
                o->state = 2; o->vx = 0; o->vy = 0x200; o->dir = 0x10; o->aim = 0x2ff;
                st = 2;
            } else { o->type = -1; break; }
        }
        if (st == 2 || st == 3) {
            if ((rnd() >> 8) < (uint32_t)g.aggr) {
                intercept(o->x + 0x2000, o->y + 0x1400, o->vx, o->vy, g.fx + 0x700, g.fy + 0x700, g.vx, g.vy,
                          0x400, &l8c, &l88);
                if (T_afc0[atan32(0, 0, l8c, l88)]) eshot_spawn(o->x + 0x2000, o->y + 0x1400, l8c, l88);
            }
            if (((rnd() >> 6) & 0x3fffffc) < (uint32_t)g.aggr) {
                int s = obj_spawn(o->x + 0x1d00, o->y, 5);
                if (s >= 0) { g_obj[s].vx = 0; g_obj[s].vy = -0x1400; }
            }
            if (o->state == 3) {
                accel(o, 8);
                obj_move(o);
                if (--o->avoid == 0) o->state = 2;
            } else {
                if (!avoid(o->x + 0x2000, o->y + 0x900, o->vx >> 1, o->vy >> 1, &o->dir) &&
                    terrain_ground_below((ox - 0x10) & 0x7ff, oy) > 0x30 &&
                    terrain_ground_below((ox + 0x40) & 0x7ff, oy) > 0x30) {
                    int tg = atan32(o->x + 0x2000, o->y + 0x900, g.fx, g.fy);
                    turn(&o->dir, tg);
                    turn(&o->dir, tg);
                } else {
                    int32_t vx = o->vx, vy = o->vy;
                    o->avoid = (int16_t)(((rnd() >> 8) & 0xf) + 0x14);
                    o->state = 3;
                    o->dir = (int16_t)atan32(0, 0, -vx, -vy);
                }
                accel(o, 4);
                obj_move(o);
            }
        }
        break;
    }
    case 9: {   /* inducer */
        int st = o->state;
        if (st == 0) { o->vy = -0x200; o->state = (int16_t)(g.anim + 2); st = 2; }
        if (st == 2 || st == 3) {
            int gnd = terrain_ground_below(st == 2 ? (ox - 0x10) & 0x7ff : (ox + 0x20) & 0x7ff, oy);
            if (gnd < 0x21) o->state = st == 2 ? 3 : 2;
            else if (gnd < 0x40) o->dir = st == 2 ? 0x1e : 2;
            else o->dir = st == 2 ? 0x18 : 8;
            accel(o, 1);
            obj_move(o);
            if (near_ship(ox, oy, 0x30, 0x50)) o->state = 4;
        } else if (st == 4) {
            if ((rnd() >> 10) < (uint32_t)g.aggr) {
                intercept(o->x + 0x700, o->y + 0x700, o->vx, o->vy, g.fx + 0x700, g.fy + 0x700, g.vx, g.vy,
                          0x400, &l8c, &l88);
                int k = atan32(0, 0, l8c, l88);
                if (T_b000[k])
                    eshot_spawn(o->x + T_sin[k] * 0x10 + 0x700, o->y + T_cos[k] * 0x10 + 0x700, l8c, l88);
            }
            o->dir = (((ox - left64) & 0x7ff) - 0x3ff < 0) ? 2 : 0x1e;
            accel(o, 1);
            obj_move(o);
            if (iabs_(wrapd(sx, ox)) > 0x50 || iabs_(sy - oy) > 0x50) o->state = (int16_t)(g.anim + 2);
        }
        break;
    }
    case 10: {  /* reaper */
        int st = o->state;
        if (st == 0) {
            o->aim = (int16_t)(((rnd() >> 8) & 0xff) + 0x30);
            o->state = (int16_t)(g.anim + 2);
            o->vy = -0x200;
            st = 2;
        }
        if (st == 2 || st == 3) {
            int gnd = terrain_ground_below(st == 2 ? ox : (ox + 0x10) & 0x7ff, oy);
            if (gnd < 0x31) o->state = st == 2 ? 3 : 2;
            else if (gnd < o->aim) o->dir = st == 2 ? 0x1c : 4;
            else o->dir = st == 2 ? 0x18 : 8;
            accel(o, 1);
            obj_move(o);
            if (near_ship(ox, oy, 0x3c, 0x32)) o->state = 4;
        } else if (st == 4) {
            if (o->avoid == 0) {
                burst((o->x + 5) & 0x7ffff, o->y + 5);
                o->avoid = 0x20;
                sound_at(ox, oy, SND_ENEMY_FIRING);
            } else o->avoid--;
            o->dir = (int16_t)atan32(o->x, o->y, g.fx, g.fy);
            accel(o, 1);
            obj_move(o);
            if (iabs_(wrapd(sx, ox)) > 0x46 && iabs_(sy - oy) > 0x3c) o->state = (int16_t)(g.anim + 2);
        }
        break;
    }
    default:
        break;
    }
}

/* ===================================================================== */
/* Base AI (FUN_0002c434) and per-frame base logic from FUN_0002db78      */
/* ===================================================================== */

static void base_ai(void)
{
    int humm = 0;
    for (int i = 0; i < NUM_BASE_SLOTS; i++) {
        Base *b = &g_bases[i];
        int t = b->type;
        if (t < 0) continue;

        if (t == 0xe && b->state == 1 && b->hp != 1 && ((rnd() >> 8) & 3) == 0) {
            int xx = (b->x + 0x10) - (int)(((rnd() >> 8) & 7) - 4);
            int32_t fx = (xx & 0x7ff) << 8;
            int s = obj_spawn(fx, ((b->y - 6) & 0xffffff) << 8, 0);
            if (s >= 0) {
                uint32_t r1 = rnd(), r2 = rnd();
                vec_towards(fx, (b->y & 0xffffff) << 8, ((xx - (int)(((r1 >> 8) & 0xf) - 8)) & 0x7ff) << 8,
                            ((b->y - 4) & 0xffffff) << 8, (int)(((r2 >> 8) & 7) + 1) * 0x80,
                            &g_obj[s].vx, &g_obj[s].vy);
                g_obj[s].state = 1; g_obj[s].expl = 0;
                sound_at(b->x, b->y, SND_HOMEBASE_EXPLODE);
            }
            continue;
        }
        if (t == 8 && b->state == 1 && b->param < 0x1555) {
            int go = 0; uint32_t v = (rnd() >> 8) & 3;
            if (v) { v = (rnd() >> 8) % (uint32_t)(b->param + 1); go = 1; }
            if (go && v < 0x2aa) {
                int xx = b->x + 6;
                int32_t fx = (xx & 0x7ff) << 8;
                int s = obj_spawn(fx, (b->y & 0xffffff) << 8, 0);
                if (s >= 0) {
                    uint32_t r1 = rnd(), r2 = rnd();
                    vec_towards(fx, (b->y & 0xffffff) << 8, ((xx - (int)(((r1 >> 8) & 0xf) - 8)) & 0x7ff) << 8,
                                ((b->y - 0x10) & 0xffffff) << 8, (int)(((r2 >> 8) & 0xf) + 1) * 0x20,
                                &g_obj[s].vx, &g_obj[s].vy);
                    g_obj[s].state = 1; g_obj[s].expl = 0;
                    if (((rnd() >> 8) & 1) == 0) { if ((rnd() >> 8) & 2) sound_at(b->x, b->y, SND_EXPLODE4); }
                    else sound_at(b->x, b->y, SND_EXPLODE2);
                    if (b->param < 0x1555) b->param += 0x80;
                }
                continue;
            }
            if (go) continue;
        }
        if (b->state == 1 || t >= 0x18) continue;

        switch (t) {
        case 1: if ((rnd() >> 8) < (uint32_t)g.aggr) base_shot(((b->x + 6) & 0x7ff) << 8, ((b->y + 7) & 0xffffff) << 8); break;
        case 2: if ((rnd() >> 8) < (uint32_t)(g.aggr >> 2)) base_shot(((b->x + 6) & 0x7ff) << 8, ((b->y - 1) & 0xffffff) << 8); break;
        case 3: if ((rnd() >> 8) < (uint32_t)(g.aggr >> 2)) base_shot(((b->x + 6) & 0x7ff) << 8, ((b->y + 5) & 0xffffff) << 8); break;
        case 7: if ((rnd() >> 8) < (uint32_t)g.aggr) base_shot(((b->x + 6) & 0x7ff) << 8, ((b->y - 1) & 0xffffff) << 8); break;
        case 4:     /* missile launcher */
            if (b->state == 2) {
                b->hp++;
                b->frame = T_launch[b->hp < 30 ? b->hp : 29];
                if (b->hp == 0xc) obj_spawn((b->x & 0xffffff) << 8, ((b->y - 5) & 0xffffff) << 8, 0);
                else if (b->hp > 0x1b) b->state = 0;
            } else {
                b->frame = 0; b->hp = 0;
                int th = (iabs_(wrapd(b->x, g.x)) < 0x96 && iabs_(b->y - g.y) < 0x96) ? g.aggr << 4 : g.aggr;
                if ((rnd() >> 8) < (uint32_t)((th >> 3) - (th >> 5))) b->state = 2;
            }
            break;
        case 8: {   /* automatic fuel depot */
            b->frame = 0;
            int fuel = (int16_t)g.fuel;
            if (b->state == 0) {
                b->hp = 0;
                if (g.landed && g.fuel < 0x3fff && g.y < b->y && b->y - 8 < g.y) {
                    int d = wrapd(b->x, g.x);
                    if (d < 1 || d > 0x18) {
                        int d2 = wrapd(g.x, b->x);
                        if (d2 > 0 && d2 < 0x19) { b->state = 3; b->hp = 1; }
                    } else { b->state = 2; b->hp = 1; }
                }
            } else if (b->state == 2 || b->state == 3) {
                int match = b->state == 2 ? (((g.x + 3) & 0x7ff) == ((b->x - b->hp) & 0x7ff))
                                          : (((g.x + 0xb) & 0x7ff) == ((b->x + b->hp + 0x10) & 0x7ff));
                if (!g.landed || g.fuel > 0x3ffe) {
                    if (--b->hp == 0) b->state = 0;
                } else if (match) {
                    b->param += 0x40;
                    if (b->param < 0x1555) { g.fuel = fuel + 0x40; if (g.fuel > 0x3ffe) g.fuel = 0x3fff; }
                    else b->state = b->state == 2 ? 4 : 5;
                } else if (++b->hp > 0xf) b->hp = 0xf;
            } else if (b->state == 4 || b->state == 5) {
                if (b->hp) b->hp--;
                b->frame = 1;
            }
            break;
        }
        case 9: case 0x11: {    /* gravity base / repulser */
            if (b->state == 2) {
                humm = 1;
                if (!g.landed && !g.bounce_timer && !g.dead) {
                    int d, dist = dist_dir(g.x, g.y, b->x, b->y, &d);
                    if (t == 9) {
                        int s = (int16_t)(dist >> 6), k = (int16_t)(s * s + 1);
                        g.vx += (T_sin[d] << 1) / k;
                        g.vy += (T_cos[d] << 1) / k;
                    } else {
                        int s = (int16_t)(dist << 1) >> 6, k = (int16_t)(s * s + 1);
                        g.vy -= (T_cos[d] << 3) / k;
                        g.vx -= (T_sin[d] << 3) / k;
                    }
                }
                if (t == 9) { if (++b->hp > 5) b->hp = 1; b->frame = b->hp; }
                else { if (++b->hp > 7) b->hp = 0; b->frame = T_repfr[b->hp]; }
                if (b->frame == 1 && (iabs_(wrapd(b->x, g.x)) > 0x78 || iabs_(b->y - g.y) > 100)) {
                    b->state = 0; b->frame = 0;
                }
            } else if (iabs_(wrapd(b->x, g.x)) < 0x78 && iabs_(b->y - g.y) < 100) {
                b->state = 2; humm = 1; b->frame = 0;
            }
            break;
        }
        case 0xd: {     /* Biocrete home base */
            int bx = (b->x + 0x10) & 0x7ff;
            if (iabs_(wrapd(g.x, bx)) < 0x96 && iabs_(g.y - (b->y - 0x32)) < 0x96) {
                if (g.c12 == 0 && ((rnd() >> 8) & 0xf) < 5)
                    obj_spawn(bx << 8, ((b->y - 8) & 0xffffff) << 8, 0);
                else if ((rnd() >> 8) < (uint32_t)g.aggr)
                    base_shot(((b->x + 0x16) & 0x7ff) << 8, ((b->y + 2) & 0xffffff) << 8);
            }
            if ((rnd() >> 8) < (uint32_t)(g.aggr >> 1)) {
                int s = (int)((rnd() >> 8) & 7) - 1, tries = 0xc;
                do { if (++s > 7) s = 0; } while (!g.settings[T_homespawn[s]] && --tries);
                if (tries) obj_spawn(bx << 8, ((b->y - 8) & 0xffffff) << 8, T_homespawn[s]);
            }
            break;
        }
        case 0xf: if (b->state == 0) { b->state = 2; b->hp = 0xff; } break;
        case 0x10:  /* tower */
            if (b->param == 0) {
                if (iabs_(wrapd(g.x, b->x)) < 0x32 && iabs_(g.y - b->y) < 0x3c) {
                    b->state = 3;
                    if (++b->hp > 0x10) { b->hp = 0; b->param = 1; b->state = 2; }
                } else { b->hp = 0; b->state = 2; }
            } else {
                if (++b->hp > 0x14) {
                    b->state = 1; b->flag = 1;
                    sound_play(SND_HOMEBASE_EXPLODE);
                    tower_burst((b->x + 7) & 0x7ff, b->y + 8);
                }
                b->frame = b->hp >> 1 > 7 ? 7 : b->hp >> 1;
            }
            break;
        case 0x12: if ((rnd() >> 8) < (uint32_t)(g.aggr >> 1)) {
                int s = obj_spawn(((b->x + 6) & 0x7ff) << 8, ((b->y - 2) & 0xffffff) << 8, 5);
                if (s >= 0) { g_obj[s].vy = -0x800; g_obj[s].vx = 0; sound_at(b->x, b->y, SND_MECHANICAL); }
            }
            break;
        case 0x17:  /* mothership landing pad: OIDs walking in are taken aboard */
            for (int k = NUM_ENEMY; k < NUM_OBJ; k++) {
                if (g_obj[k].type < 0) continue;
                for (int j = 0; j < 4; j++)
                    if (T_padoff[j] + b->x == (int16_t)(g_obj[k].x >> 8) && (((rnd() >> 8) & 4) == 4 || j == 3)) {
                        g_obj[k].type = -1;
                        break;
                    }
            }
            break;
        default: break;
        }
    }
    if (humm && !g.humm_on) { sound_play(SND_HUMM); g.humm_on = 1; }
    if (!humm && g.humm_on) { sound_stop(SND_HUMM); g.humm_on = 0; }
}

/* Logic the original runs inside the base renderer (FUN_0002db78). */
static void base_frame_logic(void)
{
    for (int i = 0; i < NUM_BASE_SLOTS; i++) {
        Base *b = &g_bases[i];
        switch (b->type) {
        case 13: if (b->state == 1) b->type = 0xe; break;   /* ruined home base */
        case 14: if (b->hp != 0) b->state = 0; break;
        case 15:    /* shield generator: loses strength per hit */
            if (b->state == 1) {
                b->state = 2;
                int dmg = g.shield_dmg >> 3;
                if (dmg == 0 && g.shield_dmg != 0) dmg = 1;
                b->hp = (int16_t)(b->hp - dmg);
                if (b->hp < 0) { b->type = -1; break; }
            } else b->flag = 0;
            b->frame = b->hp >> 6 > 2 ? 2 : b->hp >> 6;
            break;
        case 16:    /* tower scoring by height when destroyed */
            if (b->state == 1) {
                if (b->param == 0) { b->state = 2; b->param = 1; b->hp = 0; }
                else if (b->flag == 0) { b->flag = 1; score_add((b->hp >> 2) + 1, 4); }
            }
            break;
        default: break;
        }
    }
}

/* FUN_0002e314 / FUN_000149d8 / FUN_0002e630 */
void objects_timers_tick(void)
{
    for (int i = 0; i < NUM_BASE_SLOTS; i++) {
        Base *b = &g_bases[i];
        if (b->type >= 0 && b->state == 1 && ++b->flag > 0x13) {
            if (b->type == 0xe) { b->hp = 1; b->state = 0; }
            else b->type = -1;
        }
    }
    for (int i = 0; i < NUM_OBJ; i++)
        if (g_obj[i].type >= 0 && g_obj[i].state == 1 && ++g_obj[i].expl > 0x13) g_obj[i].type = -1;
}

/* FUN_0002e630 */
void eshots_tick(void)
{
    for (int i = 0; i < NUM_ESHOT; i++) {
        EShot *e = &g_eshot[i];
        if (!e->on) continue;
        if (e->age++ >= 'P') { e->on = 0; continue; }
        e->y += e->vy;
        e->x += e->vx;
        if (e->y > 0x18f00) { e->y = 0x18f00; e->on = 0; }
        else if (terrain_hit((int16_t)(e->x >> 8) + 1, (int16_t)(e->y >> 8) + 1)) e->on = 0;
    }
}

void objects_tick(void)
{
    base_ai();
    /* Random Biocrete mother ship arrival (head of FUN_000113b0). */
    if (g.c10 == 0x3c && !g.docked && g.settings[7]) {
        uint32_t lim = (uint32_t)(g.spawn_rate & 0x1fffff) << 11, l80 = 0;
        if ((rnd() >> 9) < lim) {
            int homes = 0;
            for (int i = 0; i < NUM_BASE_SLOTS; i++) if (g_bases[i].type == 0xd) homes++;
            if (homes == 0) l80 = rnd() >> 8;
            uint32_t r = rnd() >> 8;
            if ((homes == 0 && (l80 >> 3) < lim) ||
                r < (((uint32_t)(g.spawn_rate - homes * 0x80) & 0x1fffff) << 11))
                obj_spawn(0x3ffff, 0, 7);
        }
    }
    g.near_ground = !(!g.landed && terrain_ground_below((g.x + 0x10) & 0x7ff, g.y) > 0x27 &&
                      terrain_ground_below(g.x, g.y) > 0x27);
    for (int i = 0; i < NUM_OBJ; i++) obj_ai(i);
}

/* ===================================================================== */
/* Collisions & scoring                                                   */
/* ===================================================================== */

static int coarse(int ax, int ay, int ah, int bx, int by, int bh)
{
    int dx = wrapd(bx, ax);
    return dx < 0x41 && dx > -0x41 && by <= ay + ah && ay <= by + bh;
}

static const Mask *obj_mask(const Obj *o)
{
    int k = o->frame + T_sprbase[o->type];
    return (k >= 0 && k < 106) ? &M_obj[k] : &M_obj[0];
}

static const Mask *base_mask(const Base *b)
{
    int k = T_bframe[b->type] + b->frame;
    return (k >= 0 && k < 57) ? &M_base[k] : &M_base[0];
}

/* FUN_00017c88: ship touches an OID. */
static void oid_touch(int i)
{
    Obj *o = &g_obj[i];
    if (!g.landed) {
        if (o->bank < 1) { o->state = 1; o->expl = 0; }
    } else if (g.oids_carried < 8) {
        if (iabs_(wrapd(g.x, ((int16_t)(o->x >> 8) - 4) & 0x7ff)) < 5) {
            g.oids_carried++;
            o->type = -1;
            score_add(5, 5);
            sound_play(SND_TONE2);
        }
    }
}

/* FUN_000178fc: teleporters. kind 0 = ship, 1 = photon p. Returns 1 if the
 * object was teleported (or is still cooling down) instead of exploding. */
static int teleport(int bi, int kind, int p)
{
    int t = g_bases[bi].type;
    if (t < 19 || t > 22) return 0;
    int others = 0, dest = bi;
    for (int i = 0; i < NUM_BASE_SLOTS; i++) if (g_bases[i].type == t && i != bi) others++;
    if (others) {
        int skip = (int)((rnd() >> 8) & 0x3f);
        dest = (int16_t)(rnd() >> 8);
        do {
            do { dest = (dest + 1) & 0x3f; } while (g_bases[dest].type != t);
        } while (dest == bi || skip-- > 0);
    }
    uint32_t now = game_ms();
    if (kind == 0) {
        if (now < g.teleport_until) return 1;
        g.x = g_bases[dest].x; g.fx = g.x << 8;
        g.y = (int16_t)(g_bases[dest].y - 0xb); g.fy = g.y << 8;
        g.vy = -g.vy;
        g.teleport_until = now + 200 * 1000 / 60;
        g.landed = 0;
        sound_play(SND_TELEPORT_SHIP);
    } else if (kind == 2) {
        if (now < g_nova.teleport_until) return 1;
        sound_at(g_nova.cx, g_nova.cy, SND_TELEPORT_OTHER);
        g_nova.vy = -g_nova.vy;
        g_nova.teleport_until = now + 200 * 1000 / 60;
        g_nova.cx = (int16_t)(g_bases[dest].x + 8);
        g_nova.x = (g_bases[dest].x + 8) * 0x100;
        g_nova.cy = (int16_t)(g_bases[dest].y - 6);
        g_nova.y = (g_bases[dest].y - 6) * 0x100;
    } else {
        Photon *ph = &g_photons[p];
        sound_at(ph->x >> 8, ph->y >> 8, SND_TELEPORT_OTHER);
        ph->x = (g_bases[dest].x + 8) * 0x100;
        ph->y = (g_bases[dest].y - 3) * 0x100;
        ph->vy = -ph->vy;
    }
    return 1;
}

void collisions_frame(void)
{
    const Mask *ship_m = &M_ship[(g.dir >> 1) & 15];

    /* --- objects vs ship and photons (FUN_000167a8) --- */
    for (int i = 0; i < NUM_OBJ; i++) {
        Obj *o = &g_obj[i];
        if (o->type < 0 || o->state == 1) continue;
        int ox = (int16_t)(o->x >> 8), oy = (int16_t)(o->y >> 8), h = T_height[o->type];
        if (!g.dead) {
            int shielded = g.shield_on || g.docked;
            if (coarse(g.x, g.y, 0xb, ox, oy, h) &&
                mask_collide(g.x, g.y, 0xb, shielded ? &M_shield : ship_m, ox, oy, h, obj_mask(o))) {
                if (!shielded) {
                    if (o->type == 6) oid_touch(i);
                    else { ship_destroyed(1); o->state = 1; o->expl = 0; score_add(1, 7); }
                } else {
                    o->state = 1; o->expl = 0;
                    if (!g.docked) shield_damage(o->type == 5 ? 7 : 0xf);
                    else g.shield_on = 1;
                    score_add(T_score[o->type], 7);
                    sound_at(g.x, g.y, SND_EXPLODE4);
                    int d = atan32(o->x + (T_sprw[T_sprbase[o->type]] << 7), o->y + (h << 7),
                                   g.fx + 0x700, g.fy + 0x600);
                    int sh = o->type == 7 ? 4 : 3;
                    o->vx >>= 1;
                    g.vx = (g.vx - (g.vx >> 3)) + (T_sin[d] << sh);
                    g.vy = (g.vy - (g.vy >> 3)) + (T_cos[d] << sh);
                    o->vy >>= 1;
                }
            }
        }
        if (o->state == 1 || o->type < 0) continue;
        for (int p = 0; p < NUM_PHOTONS; p++) {
            Photon *ph = &g_photons[p];
            if (ph->state != 1 || (o->type == 6 && o->bank >= 1)) continue;
            int px = (int16_t)(ph->x >> 8), py = (int16_t)(ph->y >> 8);
            if (!coarse(px, py, 2, ox, oy, h) || !mask_collide(px, py, 2, &M_photon, ox, oy, h, obj_mask(o)))
                continue;
            o->state = 1; o->expl = 0;
            if (o->type == 7) o->timer = 1;
            ph->state = 2; ph->age = 0x1b;
            score_add(T_score[o->type], 6);
            if (o->type == 6) {
                g.oid_scared_until = game_ms() + 4000;
                sound_at(ox, oy, SND_BULLET_EXPLODE);
            } else sound_at(ox, oy, SND_EXPLODE2);
            break;
        }
    }

    /* --- bases vs ship (FUN_00016fcc, first half) --- */
    if (!g.dead)
        for (int i = 0; i < NUM_BASE_SLOTS; i++) {
            Base *b = &g_bases[i];
            if (b->type < 0 || b->state == 1) continue;
            int bh = T_bheight[b->type];
            int shielded = g.shield_on || g.docked;
            if (!coarse(g.x, g.y, 0xb, b->x, b->y, bh) ||
                !mask_collide(g.x, g.y, 0xb, shielded ? &M_shield : ship_m, b->x, b->y, bh, base_mask(b)))
                continue;
            if (!shielded) {
                if (!teleport(i, 0, 0)) {
                    ship_destroyed(1);
                    if (b->type != 0xd) {
                        b->state = 1; b->flag = 0;
                        score_add(T_bscore[b->type], 7);
                        score_add(T_bscore2[b->type], 6);
                    }
                }
                continue;
            }
            int t = b->type;
            if (t != 0xd && (t < 0x13 || t > 0x16)) {
                b->state = 1; b->flag = 0;
                score_add(T_bscore[t], 6);
                score_add(T_bscore2[t], 5);
                sound_at(g.x, g.y, (t == 5 || t == 6) ? SND_EXPLODE4 : t == 0xe ? SND_EXPLODE1 : SND_EXPLODE2);
            }
            if (!g.docked) { if (!teleport(i, 0, 0)) shield_damage(8); }
            else g.shield_on = 1;
            if (t == 0xd || t == 0xe || t == 0xf) {
                int d = atan32((b->x << 8) + (T_bwidth[T_bframe[t]] << 7), (b->y << 8) + (bh << 7),
                               g.fx + 0x700, g.fy + 0x600);
                g.vx = (g.vx >> 2) + T_sin[d] * 0x20;
                g.vy = (g.vy >> 2) + T_cos[d] * 0x20;
            }
        }

    /* --- photons vs bases (FUN_00016fcc, second half) --- */
    for (int p = 0; p < NUM_PHOTONS; p++) {
        Photon *ph = &g_photons[p];
        if (ph->state != 1) continue;
        int px = (int16_t)(ph->x >> 8), py = (int16_t)(ph->y >> 8);
        for (int i = 0; i < NUM_BASE_SLOTS; i++) {
            Base *b = &g_bases[i];
            int t = b->type;
            if (!((t >= 0 && b->state != 1) || t == 0xf)) continue;
            int bh = T_bheight[t];
            if (!coarse(px, py, 2, b->x, b->y, bh) || !mask_collide(px, py, 2, &M_photon, b->x, b->y, bh, base_mask(b)))
                continue;
            /* A home base sitting under a shield generator cannot be hit. */
            if (t == 0xd && i != 0 && g_bases[i - 1].type == 0xf && g_bases[i - 1].y == b->y - 3 &&
                g_bases[i - 1].x == b->x)
                continue;
            if (teleport(i, 1, p)) continue;
            ph->state = 2; ph->age = 0x1b;
            ph->vx >>= 3; ph->vy >>= 3;
            b->state = 1; b->flag = (t == 0xf) ? 1 : 0;
            score_add(T_bscore[t], 5);
            score_add(T_bscore2[t], 4);
            sound_at(b->x, b->y, (t == 0xe || t == 0xf) ? SND_BULLET_EXPLODE : SND_EXPLODE4);
            if (t == 10) jail_release(b->x + 2, b->y + orig_s16(0x5a58c), 2);
            else if (t == 11) jail_release(b->x, b->y + orig_s16(0x5a58e), 3);
            break;
        }
    }

    /* --- enemy shots vs ship and NovaBomb (FUN_0001564c) --- */
    for (int s = 0; s < NUM_ESHOT; s++) {
        EShot *e = &g_eshot[s];
        if (e->on && g_nova.state) {
            int ex = (int16_t)(e->x >> 8), ey = (int16_t)(e->y >> 8);
            if (coarse(g_nova.cx, g_nova.cy, g_nova.h, ex, ey, 3) &&
                mask_collide(g_nova.cx, g_nova.cy, g_nova.h, g_nova.mask, ex, ey, 3, &M_photon))
                e->on = 0;
        }
        if (!e->on || g.dead) continue;
        int ex = (int16_t)(e->x >> 8), ey = (int16_t)(e->y >> 8);
        int shielded = g.shield_on || g.docked;
        if (!coarse(g.x, g.y, 0xb, ex, ey, 3) ||
            !mask_collide(g.x, g.y, 0xb, shielded ? &M_shield : ship_m, ex, ey, 3, &M_photon))
            continue;
        e->on = 0;
        if (!shielded) ship_destroyed(1);
        else if (!g.docked) shield_damage(5);
        else g.shield_on = 1;
    }

    base_frame_logic();
}

/* ===================================================================== */
/* Drawing                                                                */
/* ===================================================================== */

static void big_explosion(int x, int y, int f)
{
    if (f < 0 || f > 19) return;
    spr_draw(spr_at(SPR_EXPL, f), x + T_bigx1[f], y + 5);
    spr_draw(spr_at(SPR_EXPL, f), x + T_bigx2[f], y + 5);
    spr_draw(spr_at(SPR_BIGEXPL, f), x + 0x1f, y + 10);
}

int base_draw_explosion(int i, int cam_x, int cam_y)
{
    Base *b = &g_bases[i];
    if (b->state != 1) return 0;
    int cam_m = (cam_x - 0x40) & 0x7ff;
    int f = b->flag < 0 ? 0 : b->flag > 19 ? 19 : b->flag;
    int wfull = T_bwidth[T_bframe[b->type] + b->frame], w = wfull >> 1, bh = T_bheight[b->type];
    if (wfull < 0x19) {
        if (bh < 0xf)
            spr_draw(spr_at(SPR_EXPL, f), ((w + b->x - 8 - cam_m) & 0x7ff) - 0x40, (b->y - ((0xd - bh) >> 1)) - cam_y);
        else
            spr_draw(spr_at(SPR_BIGEXPL, f), ((b->x + w - cam_m) & 0x7ff) - 0x40, b->y - cam_y);
    } else {
        big_explosion(((w + b->x - 0x20 - cam_m) & 0x7ff) - 0x40, (b->y - ((0x1a - bh) >> 1)) - cam_y, f);
    }
    return 1;
}

/* FUN_00014524 + FUN_0002e838 */
void objects_draw(int cam_x, int cam_y)
{
    int c = g.anim;
    for (int i = 0; i < NUM_OBJ; i++) {
        Obj *o = &g_obj[i];
        int t = o->type;
        if (t < 0) continue;
        int sx = (int16_t)(o->x >> 8) - cam_x;
        if (sx < -0x40) sx += 0x800;
        if (sx > 0x800 - 0x40) sx -= 0x800;
        int sy = (int16_t)(o->y >> 8) - cam_y;
        if (o->state == 1) {
            if (t == 7) {
                if (o->expl < 10) spr_draw(spr_at(SPR_MSHIP, g.tick & 7), sx, sy);
                if (o->aim == 0) {
                    if (o->expl == 0 || o->expl == 8 || o->expl == 16) sound_play(SND_HOMEBASE_EXPLODE);
                    big_explosion(sx, sy - 1, o->expl);
                } else {
                    o->aim = (int16_t)(o->aim - g.shield_dmg);
                    if (o->aim < 0) { o->aim = 0; if (o->timer == 1) { score_add(5, 4); o->timer = 0; } }
                    o->state = 2; o->expl = -1;
                    spr_draw(spr_at(SPR_OBJ, orig_s16(0x5a690) + (o->aim >> 8)), sx, sy - 2);
                }
            } else if (t == 6) {
                if (o->dir == 0) {
                    o->vx = o->vy = 0;
                    int e = o->expl < 0 ? 0 : o->expl > 15 ? 15 : o->expl;
                    spr_draw(spr_at(SPR_OBJ, T_oidfr[e] + T_sprbase[6] + 12), sx, sy);
                } else { o->dir--; o->state = 2; }
            } else {
                int e = o->expl < 0 ? 0 : o->expl > 19 ? 19 : o->expl;
                spr_draw(spr_at(SPR_EXPL, e), sx - 2, sy - ((0xd - T_height[t]) >> 1));
            }
            continue;
        }
        int f;
        switch (t) {
        case 0: f = (c ? 16 : 0) + o->frame; break;
        case 1: f = (c ? 15 : 0) + o->frame; break;
        case 2: f = (c ? 7 : 0) + o->frame; break;
        case 3: f = c + o->frame; break;
        case 6: f = o->frame; break;
        case 7: spr_draw(spr_at(SPR_MSHIP, g.tick & 7), sx, sy); continue;
        case 4: case 5: case 9: case 10: f = 0; break;
        default: continue;
        }
        int k = f + T_sprbase[t];
        if (k >= 0 && k < 106) spr_draw(spr_at(SPR_OBJ, k), sx, sy);
    }

    int cam_m = (cam_x - 0x40) & 0x7ff;
    for (int s = 0; s < NUM_ESHOT; s++)
        if (g_eshot[s].on)
            spr_draw(spr_at(SPR_ESHOT, 0), (((int16_t)(g_eshot[s].x >> 8) - cam_m) & 0x7ff) - 0x40,
                     (int16_t)(g_eshot[s].y >> 8) - cam_y);
}

const Mask *objects_photon_mask(void) { return &M_photon; }
const Mask *objects_obj_mask(const Obj *o) { return obj_mask(o); }
int objects_height(int type) { return (type >= 0 && type < 12) ? T_height[type] : 0; }

/* Test hook: open every jail as if shot (OIDS_OPEN_JAILS=1). */
void debug_open_jails(void)
{
    for (int i = 0; i < NUM_BASE_SLOTS; i++) {
        Base *b = &g_bases[i];
        if (b->type != 10 && b->type != 11) continue;
        b->state = 1; b->flag = 0;
        if (b->type == 10) jail_release(b->x + 2, b->y + orig_s16(0x5a58c), 2);
        else jail_release(b->x, b->y + orig_s16(0x5a58e), 3);
    }
}

/* ===================================================================== */
/* NovaBomb: FUN_0003f7cc fire, FUN_0003f9e4 move, FUN_0003f938 detonate, */
/* FUN_00016028 damage, FUN_0003fd2c draw                                 */
/* ===================================================================== */

void nova_fire(void)
{
    if (g_nova.state || g.novas == 0 || g.dead) return;
    g_nova.age = 0;
    g.novas--;
    g_nova.vx = g.vx + T_sin[g.dir] * 0x30;
    g_nova.vy = g.vy + T_cos[g.dir] * 0x30;
    g_nova.anim = 0;
    g_nova.state = 1;
    g_nova.x = ((g.fx - g.vx) + T_sin[g.dir] * 0x20 + 0x700) & 0x7ffff;
    g_nova.y = g.fy + (T_cos[g.dir] * 0x20 - g.vy) + 0x600;
    g_nova.teleport_until = 0;
    sound_play(SND_NOVA_BOMB);
}

static void nova_detonate(void)
{
    if (g_nova.state != 1) return;
    g_nova.vx -= g_nova.vx >> 2;
    g_nova.vy -= g_nova.vy >> 2;
    g_nova.frame = 0;
    g_nova.state = 2;
    g_nova.held = 0;
    sound_stop(SND_NOVA_BOMB);
    sound_play(SND_EXPLODE5);
}

void nova_tick(int key_down)
{
    if (g_nova.state == 2) {
        g_nova.vy -= g_nova.vy >> 2;
        g_nova.vx -= g_nova.vx >> 2;
        g_nova.x = (g_nova.x + g_nova.vx) & 0x7ffff;
        g_nova.y += g_nova.vy;
        int bounce = 0;
        if (g_nova.y < 0) { g_nova.y = 0; bounce = 1; }
        else if (g_nova.y > 0x18f00) { g_nova.y = 0x18f00; bounce = 1; }
        if (bounce) g_nova.vy = -g_nova.vy;
    } else if (g_nova.state == 1) {
        g_nova.y += g_nova.vy;
        g_nova.x = (g_nova.x + g_nova.vx) & 0x7ffff;
        if (g_nova.y > 0x18f00) { g_nova.y = 0x18f00; g_nova.vy = -g_nova.vy; }
        int fly = ((g_nova.held == 0 || key_down) && g_nova.age < 0x41);
        if (!fly) { g_nova.held = 0; fly = g_nova.age < 5; }
        if (fly) {
            int nx = (int16_t)(g_nova.x >> 8), ny = (int16_t)(g_nova.y >> 8);
            if (terrain_hit(nx, ny) == 0) {
                g_nova.cy = (int16_t)(ny - 5);
                g_nova.cx = (int16_t)((nx - 8) & 0x7ff);
                g_nova.h = 0xb;
                g_nova.mask = &M_nova[g_nova.anim & 3];
                if (++g_nova.anim >= 4) g_nova.anim = 0;
                g_nova.age++;
                return;
            }
        }
        nova_detonate();
    } else return;
    g_nova.h = 0x1a;
    g_nova.mask = &M_novaexp[(g_nova.frame >> 1) % 10];
    if (g_nova.frame + 1 > 0x13) g_nova.state = 0;
    g_nova.frame++;
    g_nova.cy = (int16_t)((g_nova.y >> 8) - 0xd);
    g_nova.cx = (int16_t)(((g_nova.x >> 8) - 0x10) & 0x7ff);
}

void nova_damage(void)
{
    if (!g_nova.state || !g_nova.mask) return;
    int nx = g_nova.cx, ny = g_nova.cy, nh = g_nova.h;
    for (int i = 0; i < NUM_OBJ; i++) {
        Obj *o = &g_obj[i];
        if (o->type < 0 || o->state == 1) continue;
        int ox = (int16_t)(o->x >> 8), oy = (int16_t)(o->y >> 8), h = T_height[o->type];
        if (!coarse(nx, ny, nh, ox, oy, h) || !mask_collide(nx, ny, nh, g_nova.mask, ox, oy, h, obj_mask(o)))
            continue;
        o->state = 1; o->expl = 0;
        if (o->type == 7) { nova_detonate(); g_nova.vx >>= 1; g_nova.vy >>= 1; }
        score_add(T_score[o->type], 6);
        if (!oids_remaining()) g.all_rescued_msg = 1;
        sound_at(nx, ny, SND_EXPLODE2);
    }
    for (int i = 0; i < NUM_BASE_SLOTS; i++) {
        Base *b = &g_bases[i];
        int t = b->type;
        if (t < 0 || b->state == 1) continue;
        int bh = T_bheight[t];
        if (!coarse(nx, ny, nh, b->x, b->y, bh) || !mask_collide(nx, ny, nh, g_nova.mask, b->x, b->y, bh, base_mask(b)))
            continue;
        if (t == 0xd && i != 0 && g_bases[i - 1].type == 0xf && g_bases[i - 1].y == b->y - 3 &&
            g_bases[i - 1].x == b->x)
            continue;
        if (t == 0xf) { nova_detonate(); g_nova.vx >>= 1; g_nova.vy >>= 1; }
        if (teleport(i, 2, 0)) continue;
        b->flag = 0; b->state = 1;
        score_add(T_bscore[t], 5);
        score_add(T_bscore2[t], 4);
        sound_at(nx, ny, SND_EXPLODE2);
        if (t == 10) jail_release(b->x + 2, b->y + orig_s16(0x5a58c), 2);
        else if (t == 11) jail_release(b->x, b->y + orig_s16(0x5a58e), 3);
    }
}

void nova_draw(int cam_x, int cam_y)
{
    int cam_m = (cam_x - 0x40) & 0x7ff;
    int x = (int16_t)(g_nova.x >> 8), y = (int16_t)(g_nova.y >> 8);
    if (g_nova.state == 2)
        spr_draw(spr_at(SPR_BIGEXPL, g_nova.frame > 19 ? 19 : g_nova.frame), ((x - cam_m) & 0x7ff) - 0x40, y - cam_y);
    else if (g_nova.state == 1)
        spr_draw(spr_at(0x70438u, g_nova.anim & 3), (((x - 8) - cam_m) & 0x7ff) - 0x40, (y - 5) - cam_y);
}
