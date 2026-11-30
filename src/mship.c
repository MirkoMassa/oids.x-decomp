#include "mship.h"
#include "game.h"
#include "gfx.h"
#include "lib.h"
#include "objects.h"
#include "orig.h"
#include "sound.h"
#include "sprites.h"
#include "terrain.h"
#include "weapons.h"

#include <string.h>

Mothership g_ms;

static int16_t T_sin[32], T_cos[32];
static Mask    M_hull, M_ship[16];

#define SPR_MS_HULL   0x70710u   /* 8 animation frames */
#define SPR_MS_CLAMP  0x706dcu
#define SPR_MS_CLAMPD 0x706a8u   /* clamp holding the ship */
#define SPR_MS_CHUTE  0x70368u   /* 4 frames */
#define SPR_OBJ       0x6ea30u

void mship_init(void)
{
    orig_s16_array(0x5a2d8, T_sin, 32);
    orig_s16_array(0x5a318, T_cos, 32);
    lib_build_mask(190, &M_hull);
    for (int d = 0; d < 16; d++) lib_build_mask(1 + 3 * d, &M_ship[d]);
}

/* FUN_00032748 */
static void spawn(int x, int y, int vx, int vy, int clamp, int state)
{
    memset(&g_ms, 0, sizeof g_ms);
    g_ms.present = 1;
    g_ms.x = x << 8;
    g_ms.y = y * 0x100;
    g_ms.vx = vx << 8;
    g_ms.vy = vy << 8;
    g_ms.clamp = (int16_t)clamp;
    g_ms.state = (int16_t)state;
    g_ms.ix = (int16_t)x;
    g_ms.iy = (int16_t)y;
}

/* FUN_00033af4 */
static void leave(void)
{
    memset(&g_ms, 0, sizeof g_ms);
    g_ms.state = 2;
}

/* FUN_00033c44 + FUN_00033b78: move with gravity, speed cap `cap`.
 * Returns 0 when clamped at the top or bottom of the universe. */
static int integrate(int cap)
{
    int off = (g_ms.state != 0 || g.docked) ? 0x1400 : 0;
    g_ms.y += off;
    int ok = 1;
    g_ms.vy += 3;
    if (g_ms.vx > cap) g_ms.vx = cap; else if (g_ms.vx < -cap) g_ms.vx = -cap;
    if (g_ms.vy > cap) g_ms.vy = cap; else if (g_ms.vy < -cap) g_ms.vy = -cap;
    g_ms.x = (g_ms.x + g_ms.vx) & 0x7ffff;
    g_ms.y += g_ms.vy;
    if (g_ms.y > 0x18f00) { g_ms.y = 0x18f00; g_ms.vy = 0; ok = 0; }
    else if (g_ms.y < 0) { g_ms.y = 0; g_ms.vy = 0; ok = 0; }
    g_ms.y -= off;
    return ok;
}

/* FUN_00033840: a docked ship rides in the clamp. */
static void dock_position(void)
{
    if (!g.docked) return;
    if (g_ms.state < 4) {
        g.fy = g_ms.y + 0x1100 + g_ms.clamp * 0x100;
        if (g_ms.state != 1) g.vy = 0;
    } else {
        g.vy = 0;
        g.fy = g_ms.y + 0x300;
    }
    g.fx = (g_ms.x + 0x1900) & 0x7ffff;
    g.x = (int16_t)(g.fx >> 8);
    g.vx = 0;
    g.y = (int16_t)(g.fy >> 8);
}

/* One OID moves from the ship into the mothership. */
static void unload_one(void)
{
    g.oids_carried--;
    g.oids_rescued_mod8++;
    g.oids_delivered++;
    score_add(5, 5);
}

/* FUN_00033e5c: start of a life — the ship sits docked in a mothership
 * descending from the top of the screen; enemies and shots are cleared. */
void mship_new_life(void)
{
    g.docked = 1;
    spawn(0x3ff, -20, 0, 3, -10, g.phase == 0x37 ? 3 : 2);
    g.aggr -= 0x20000;
    if (g.aggr < 0) g.aggr = 0;
    g.fx = g_ms.x + 0x1400;
    g.fy = g_ms.y;
    g.x = (int16_t)(g.fx >> 8);
    g.y = (int16_t)(g.fy >> 8);
    g.cam_x = g.cam_y = 0;
    g.oids_carried = 0;
    g.all_rescued_msg = 0;
    g.dir = 0;
    g.novas = 4;
    g.vx = g.vy = 0;
    g.dead = g.dead_timer = 0;
    g.thrusting = g.shield_on = 0;
    g.shield = 0xff;
    g.fuel = 0x3fff;
    g.landed = g.recharging = g.bounce_timer = 0;
    g.teleport_until = 0;
    g.shield_flash = 1;
    sound_stop(SND_THRUSTER);
    weapons_reset();
    memset(g_eshot, 0, sizeof g_eshot);
    for (int i = 0; i < NUM_ENEMY; i++) g_obj[i].type = -1;
}

static int ship_under_clamp(int k)
{
    return g.y <= g_ms.clamp + g_ms.iy + 0x13 && g_ms.iy <= g.y &&
           g_ms.ix + 0x1f <= g.x + k && g.x + k <= g_ms.ix + 0x21;
}

void mship_tick(void)
{
    if (!g_ms.present) {
        if (g.c12 != 9) return;
        int remain = oids_remaining();
        if (remain && g.oids_carried != 8) return;
        if (!remain && !g.planetoid_start) g.all_rescued_msg = 1;
        spawn(0x3ff, -20, 0, 1, 0, 0);
    }

    /* A bonus ship for every 8 OIDs rescued — every time when registered,
     * only the first time in the unregistered version. */
    if (g.oids_rescued_mod8 > 7) {
        g.oids_rescued_mod8 -= 8;
        if (g.registered) { g.ships++; sound_play(SND_BONUS); }
        else if (!g.bonus_given) { g.bonus_given = 1; g.ships++; sound_play(SND_BONUS); }
    }

    g_ms.ix = (int16_t)(g_ms.x >> 8);
    g_ms.iy = (int16_t)(g_ms.y >> 8);
    int ix = g_ms.ix, iy = g_ms.iy;

    /* Terrain avoidance while flying free. */
    if (!g.docked && g_ms.state != 1) {
        if (g_ms.avoid_timer == 0) {
            int16_t dummy = 0;
            if (avoid(g_ms.x, g_ms.y, g_ms.vx, g_ms.vy, &dummy) ||
                avoid(g_ms.x, g_ms.y, g_ms.vx >> 1, g_ms.vy >> 1, &dummy)) {
                g_ms.avoid_tx = (int16_t)ix;
                g_ms.avoid_ty = (int16_t)iy;
                g_ms.avoid_timer = (int16_t)(((rnd() >> 8) & 0xf) + 0xf);
            }
            int left = 0;
            if (terrain_hit((ix - 4) & 0x7ff, iy + 6)) { left = 1; g_ms.vx += 31 * 4; }
            if (terrain_hit((ix + 0x44) & 0x7ff, iy + 6)) {
                g_ms.vx -= 31 * 4;
                if (left) {
                    g_ms.avoid_timer = (int16_t)(((rnd() >> 8) & 0xf) + 100);
                    g_ms.avoid_tx = 0x3ff;
                    g_ms.avoid_ty = 0;
                }
            }
        } else {
            g_ms.avoid_timer--;
            int d = steer(ix, iy, g_ms.vx, g_ms.vy, g_ms.avoid_tx, g_ms.avoid_ty);
            g_ms.vx += T_sin[d] * 8;
            g_ms.vy += T_cos[d] * 8;
        }
    }

    switch (g_ms.state) {
    case 2:     /* arriving: descend to y = 80, then release */
        if (!oids_remaining() && !g.planetoid_start) {
            g.planetoid_complete = 1;
        } else {
            integrate(0x200);
            if (g_ms.y == 0x5000) g_ms.state = 1;
            dock_position();
        }
        break;

    case 0:     /* coming to pick the ship up */
        if (!g.dead) {
            if (!g.docked) {
                if (g_ms.clamp != 0 && !g.landed &&
                    ((g.dir == 0 && ship_under_clamp(7)) || (g.dir == 0x1e && ship_under_clamp(5)) ||
                     (g.dir == 2 && ship_under_clamp(9)))) {
                    g.docked = 1;
                    g.thrusting = 0;
                    sound_stop(SND_THRUSTER);
                    g.dir = 0;
                    dock_position();
                }
                if (!g.near_ground || g.y < 0x29) {
                    int d = iabs_(wrapd((ix + 0x18) & 0x7ff, g.x));
                    if (d <= g_ms.clamp * 4 + 0x30 && iabs_(iy + 0x28 - g.y) <= g_ms.clamp * 4 + 0x28) {
                        if (!g.docked && ++g_ms.clamp > 5) g_ms.clamp = 5;
                        vec_towards(g_ms.x + 0x1900, g_ms.y + 0x1500, g.fx + g.vx, g.fy + g.vy, 0x200,
                                    &g_ms.vx, &g_ms.vy);
                        integrate(0x200);
                        break;
                    }
                }
                if (g_ms.clamp > 0) g_ms.clamp--;
                int d = steer(ix, iy, g_ms.vx, g_ms.vy, g.x - 0x19, g.y - 0x32);
                g_ms.vx += T_sin[d];
                g_ms.vy += T_cos[d];
                if (terrain_height_above(ix, iy) < 0xaa) { g_ms.vx += T_sin[7] * 2; g_ms.vy += T_cos[0] * 2; }
                if (terrain_height_above(ix + 0x40, iy) < 0xaa) { g_ms.vx += T_sin[0x17] * 2; g_ms.vy += T_cos[0] * 2; }
                integrate(0x200);
            } else {    /* docked: refuel, recharge and unload */
                g.fuel += 300;
                if (g.fuel > 0x3ffe) g.fuel = 0x3fff;
                g.shield += 0x14;
                if (g.shield > 0xff) g.shield = 0xff;
                if (g.oids_carried && g.anim) unload_one();
                if (g.novas < 4 && g.anim) g.novas++;
                if (g_ms.clamp > -10 && --g_ms.clamp == -10 && oids_remaining()) g_ms.state = 1;
                g_ms.vx >>= 1;
                if (!oids_remaining()) g_ms.vy -= 0x4c;
                else g_ms.vy >>= 1;
                if (!integrate(0xa00) && !oids_remaining()) {
                    g.planetoid_complete = 1;
                    while (g.novas < 4 && g.anim) g.novas++;
                    while (g.oids_carried) unload_one();
                }
                dock_position();
            }
        } else {
            if (g_ms.clamp) g_ms.clamp--;
            g_ms.vy >>= 1;
            g_ms.vx >>= 1;
            integrate(0x200);
        }
        break;

    case 1:     /* release a docked ship, or fly away */
        if (!g.docked) {
            if (g_ms.clamp > 0) g_ms.clamp--;
            g_ms.vy -= 0x19;
            g_ms.vx >>= 1;
            if (!integrate(0xa00)) leave();
        } else {
            g.fuel += 0x100;
            if (g.fuel > 0x3ffe) g.fuel = 0x3fff;
            if (g.oids_carried && g.anim) unload_one();
            if (++g_ms.clamp > 4) {
                g.vy = g_ms.vy + 0x100;
                g.docked = 0;
                g.vx = g_ms.vx;
                g.planetoid_start = 0;
            }
            g_ms.vx >>= 1;
            g_ms.vy >>= 1;
            integrate(0xa00);
            dock_position();
        }
        break;

    default:
        /* States 3/4: landing on the home planetoid's pad to let the OIDs
         * out. Only used by the registered ending; not ported yet. */
        break;
    }
    g_ms.ix = (int16_t)(g_ms.x >> 8);
    g_ms.iy = (int16_t)(g_ms.y >> 8);
}

static int coarse(int ax, int ay, int ah, int bx, int by, int bh)
{
    int dx = wrapd(bx, ax);
    return dx < 0x41 && dx > -0x41 && by <= ay + ah && ay <= by + bh;
}

void mship_collisions(void)
{
    if (!g_ms.present) return;
    int mx = g_ms.ix, my = g_ms.iy;
    if (!g.docked && !g.dead && coarse(g.x, g.y, 0xb, mx, my, 0x13) &&
        mask_collide(g.x, g.y, 0xb, &M_ship[(g.dir >> 1) & 15], mx, my, 0x13, &M_hull)) {
        g_ms.flash = 1;
        int d = atan32(g_ms.x + 0x2000, g_ms.y + 0x900, g.fx + 0x700, g.fy + 0x600);
        g.vy = (g.vy >> 2) + T_cos[d] * 0x20;
        g.vx = (g.vx >> 2) + T_sin[d] * 0x20;
    }
    extern const Mask *objects_photon_mask(void);
    for (int s = 0; s < NUM_ESHOT; s++) {
        EShot *e = &g_eshot[s];
        if (!e->on) continue;
        int ex = (int16_t)(e->x >> 8), ey = (int16_t)(e->y >> 8);
        if (coarse(mx, my, 0x13, ex, ey, 3) && mask_collide(mx, my, 0x13, &M_hull, ex, ey, 3, objects_photon_mask())) {
            e->on = 0;
            g_ms.flash = 1;
        }
    }
    extern const Mask *objects_obj_mask(const Obj *o);
    extern int objects_height(int type);
    for (int i = 0; i < NUM_ENEMY; i++) {
        Obj *o = &g_obj[i];
        if (o->type < 0 || o->state == 1) continue;
        int ox = (int16_t)(o->x >> 8), oy = (int16_t)(o->y >> 8), h = objects_height(o->type);
        if (coarse(mx, my, 0x13, ox, oy, h) && mask_collide(mx, my, 0x13, &M_hull, ox, oy, h, objects_obj_mask(o))) {
            g_ms.flash = 1;
            o->state = 1;
            o->expl = 0;
            sound_at(g.x, g.y, SND_EXPLODE4);
        }
    }
}

void mship_draw(int cam_x, int cam_y)
{
    if (!g_ms.present) return;
    int sx = (int16_t)(g_ms.x >> 8) - cam_x;
    if (sx < -0x40) sx += 0x800;
    if (sx > 0x800 - 0x40) sx -= 0x800;
    int sy = (int16_t)(g_ms.y >> 8);
    if (g_ms.clamp > 0)
        spr_draw(spr_addr(g.docked ? SPR_MS_CLAMPD : SPR_MS_CLAMP), sx + 0x1d, g_ms.clamp + sy + 0xe - cam_y);
    if (g_ms.chute > 0)
        spr_draw(spr_at(SPR_MS_CHUTE, g_ms.chute_anim & 3), sx + 0x1d, g_ms.chute + sy + 0xf - cam_y);
    spr_draw(spr_at(SPR_MS_HULL, g.tick & 7), sx, sy - cam_y);
    if (g_ms.flash) {
        spr_draw(spr_at(SPR_OBJ, orig_s16(0x5a690) + 2), sx, sy - cam_y - 3);
        g_ms.flash = 0;
    }
}
