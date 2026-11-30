#include "game.h"
#include "bases.h"
#include "gfx.h"
#include "orig.h"
#include "sound.h"
#include "sprites.h"
#include "terrain.h"
#include "weapons.h"
#include "objects.h"
#include "mship.h"
#include "hud.h"
#include "exhaust.h"

#include <string.h>

Game g;

/* Direction vectors (32 directions, amplitude 31): x = DAT_0005a2d8,
 * y = DAT_0005a318. Direction 0 points up. */
static int16_t s_dir_x[32], s_dir_y[32];
/* Ship collision probe offsets per direction (signed bytes). */
static int8_t s_probe[6][32];
/* Shield sprite per shield level (DAT_0005b6b0). */
static int16_t s_shield_spr[9];
/* Ring of terrain probes for the shield bounce (0x5b718 / 0x5b728). */
static int8_t s_ring_x[16], s_ring_y[16];

/* State of the previous tick, for render interpolation. */
static int32_t s_prev_fx, s_prev_fy;
static int16_t s_prev_cam_x, s_prev_cam_y;

void game_init_tables(void)
{
    orig_s16_array(0x5a2d8, s_dir_x, 32);
    orig_s16_array(0x5a318, s_dir_y, 32);
    static const uint32_t probe_addr[6] = { 0x5a488, 0x5a4a8, 0x5a4c8, 0x5a4e8, 0x5a508, 0x5a528 };
    for (int t = 0; t < 6; t++)
        for (int i = 0; i < 32; i++) s_probe[t][i] = (int8_t)orig_u8(probe_addr[t] + (uint32_t)i);
    orig_s16_array(0x5b6b0, s_shield_spr, 9);
    for (int i = 0; i < 16; i++) {
        s_ring_x[i] = (int8_t)orig_u8(0x5b718 + (uint32_t)i);
        s_ring_y[i] = (int8_t)orig_u8(0x5b728 + (uint32_t)i);
    }
}

/* FUN_00040c84 */
static void update_camera(void)
{
    int cy = g.y - g.view_h / 2;
    g.cam_x = (int16_t)((g.x - g.view_w / 2) & 0x7ff);
    if (cy < 0) cy = 0;
    else if (cy + g.view_h > 399) { cy = 399 - g.view_h; if (cy < 0) cy = 0; }
    g.cam_y = (int16_t)cy;
}


void game_start_planetoid(const Galaxy *gal, int index)
{
    g.galaxy = gal;
    g.planetoid_index = index;
    g.planetoid = &gal->planetoids[index];
    terrain_load(g.planetoid);
    bases_load(g.planetoid);
    weapons_reset();
    objects_reset();
    /* FUN_0002a8e8(-2): per-planetoid AI parameters. */
    memcpy(g.settings, g.planetoid->settings, 16);
    g.aggr = g.planetoid->mothership_y << 8;
    g.shield_dmg = (int16_t)((g.planetoid->packed >> 10) & 0x3f);
    g.spawn_rate = (int16_t)(g.planetoid->packed & 0x3ff);
    if (!g.rng) g.rng = 0x1234567u ^ (uint32_t)index;
    /* FUN_00034454: planetoid start. */
    g.oids_carried = 0;
    g.oids_rescued_mod8 = 0;
    g.planetoid_start = 1;
    g.planetoid_complete = 0;
    if (index == 0) { g.ships = orig_s16(0x5a250); memset(g.score, 0, sizeof g.score); g.oids_delivered = 0;
                      g.game_over = 0; g.phase = 0; g.bonus_given = 0; }
    if (g.ships <= 0 && !g.game_over) g.ships = orig_s16(0x5a250);
    exhaust_reset();
    mship_new_life();
    hud_stars_init(index);
    g.aggr = g.planetoid->mothership_y << 8;   /* new_life lowered it */
    update_camera();
    s_prev_fx = g.fx; s_prev_fy = g.fy;
    s_prev_cam_x = g.cam_x; s_prev_cam_y = g.cam_y;
}

/* FUN_0003d9e4: add amount to decimal digit `digit` (7 = ones) with carry. */
void score_add(int amount, int digit)
{
    if (digit < 0 || digit > 7 || amount == 0) return;
    int v = g.score[digit] + amount;
    g.score[digit] = (uint8_t)v;
    if (v > 9) {
        g.score[digit] = (uint8_t)(v - 10);
        while (--digit >= 0) {
            if (++g.score[digit] < 10) break;
            g.score[digit] = 0;
        }
    }
}

/* FUN_000401a4 */
void shield_damage(int amount)
{
    g.shield -= amount;
    if (g.shield < 0) g.shield = 0;
    g.shield_flash = (int16_t)(amount / 5 > 5 ? 5 : amount / 5);
}

/* FUN_00040810: ship hit something solid. */
void ship_destroyed(int play_sound)
{
    g.dead = 1;
    if (play_sound) sound_play(SND_EXPLODE5);
    g.dead_timer = 0;
}

#define iabs iabs_

/* FUN_00040d70: the shielded ship bounces off terrain. Probes a ring of 16
 * points fanning out from the direction of travel, averages the blocked
 * directions into a surface normal and reflects the velocity (x0.65). */
static void shield_bounce(void)
{
    int d0 = atan32(0, 0, g.vx, g.vy), k = d0 >> 1, alt = 0, hits = 0, sum = 0;
    for (int n = 9; n > 0; n--) {
        if (terrain_hit(g.x + s_ring_x[k], g.y + s_ring_y[k])) { sum += ((k * 2 - d0) + 0x10) & 0x1f; hits++; }
        int t = alt > 0 ? alt + 1 : alt - 1;
        alt = -t;
        k = (k + alt) & 0xf;
    }
    if (!hits) return;
    int nrm = ((((d0 + sum / hits) - 0x10) & 0x1f) + 0x10) & 0x1f;
    int av = iabs(g.vy), ah = iabs(g.vx), m = ah < av ? av : ah;
    g.bounce_timer++;
    int r = ((0x20 - ((((d0 + 0x10) & 0x1f) - nrm) & 0x1f)) & 0x1f) + nrm;
    r &= 0x1f;
    g.vy = (int32_t)(0.65f * (float)((m / 31) * s_dir_y[r]));
    g.vx = (int32_t)(0.65f * (float)((m / 31) * s_dir_x[r]));
    shield_damage(7);
    sound_play(SND_EXPLODE1);
}

/* FUN_0003ee38: terrain collision, landing and bouncing. */
static void ship_terrain_collision(void)
{
    if (g.dead || g.landed || g.bounce_timer || g.docked) return;
    if (g.shield_on) {
        shield_bounce();
        return;
    }
    int d = g.dir;
    int hit = terrain_hit(g.x + s_probe[0][d], g.y + s_probe[1][d]) ||
              terrain_hit(g.x + s_probe[2][d], g.y + s_probe[3][d]) ||
              terrain_hit(g.x + s_probe[4][d], g.y + s_probe[5][d]) ||
              terrain_hit(g.x + 7, g.y + 6);
    if (!hit) return;

    if (g.fuel == 0) { g.recharging = 0; ship_destroyed(1); return; }

    int fx = (g.x + 7) & 0x7ff, fy = g.y + 10;
    int r = terrain_hit(fx, fy + ((d == 2 || d == 0x1e) ? 1 : 0));
    if (r != 2) {
        int tile = (r == 1) ? g_col_tile[0][fx >> 4] : g_col_tile[2][fx >> 4];
        if (tile == 0xe && r != 0 && (d < 3 || d > 0x1d) &&
            iabs(g.vx) < 0x180 && iabs(g.vy) < 0x300) {
            if (g.vy < 1) return;
            if (iabs(g.vy) < 0x200) {
                g.vx = g.vy = 0;
                g.landed = 1;
                g.y = (int16_t)(g.y + terrain_ground_below(fx, fy));
                g.fy = g.y << 8;
                g.dir = 0;
                return;
            }
            g.vy = -g.vy;
            sound_play(SND_EXPLODE1);
            return;
        }
    }
    ship_destroyed(1);
}

/* FUN_0003e7d8 (player part). */
static void ship_tick(unsigned in)
{
    if (g.bounce_timer) g.bounce_timer--;
    if (g.dead) {
        g.vx -= g.vx >> 2;
        g.vy -= g.vy >> 2;
        if (g.vx == -1) g.vx = 0;
        if (g.vy == -1) g.vy = 0;
    }
    if (!g.landed) g.vy += 3;
    else g.vx = g.vy = 0;

    g.fx = (g.fx + g.vx) & 0x7ffff;
    g.fy += g.vy;
    if (g.fy > 0x18500) { g.fy = 0x18500; g.vy = 0; }
    else if (g.fy < 0) { g.fy = 0; g.vy = 0; }
    g.x = (int16_t)(g.fx >> 8);
    g.y = (int16_t)(g.fy >> 8);

    exhaust_tick(EXHAUST_SHIP);
    if (g.dead) return;
    if (g.docked) {
        if (g.thrusting) { g.thrusting = 0; sound_stop(SND_THRUSTER); }
        g.shield_on = 0;
        return;
    }

    if ((in & IN_RIGHT) && !g.landed) { g.dir += 2; if (g.dir > 0x1f) g.dir = 0; }
    if ((in & IN_LEFT) && !g.landed) { g.dir -= 2; if (g.dir < 0) g.dir = 0x1e; }

    if ((in & IN_FIRE) && g.fuel != 0) photon_fire();
    if (in & IN_BOMB) {
        if (g_nova.state == 0) g_nova.held = 1;
        nova_fire();
    }

    if ((in & IN_RECHARGE) && !g.recharging && g.fuel > 0x9ff && g.shield < 0xf8) {
        g.fuel -= 0x3ff;
        g.shield += 0x10;
        g.recharging = 1;
        if (g.fuel < 0) g.fuel = 0;
        sound_play(SND_TONE4);
    }

    if (in & IN_THRUST) {
        if (g.fuel == 0) {
            if (g.thrusting) { g.thrusting = 0; sound_stop(SND_THRUSTER); }
        } else {
            if (!g.thrusting) { sound_play(SND_THRUSTER); g.thrusting = 1; }
            g.fuel -= 8;
            if (g.fuel < 0) g.fuel = 0;
            if (g.landed) { g.bounce_timer = 5; g.landed = 0; }
            g.vx += s_dir_x[g.dir] * 2;
            g.vy += s_dir_y[g.dir] * 2;
            int b = (g.dir + 16) & 31;
            exhaust_emit(EXHAUST_SHIP, (g.fx + s_dir_x[b] * 0x40 + 0x700) & 0x7ffff, g.fy + s_dir_y[b] * 0x40 + 0x600,
                         g.vx + s_dir_x[b] * 0x30, g.vy + s_dir_y[b] * 0x30);
        }
    } else if (g.thrusting) {
        g.thrusting = 0;
        sound_stop(SND_THRUSTER);
    }

    if (g.recharging) {
        g.fuel -= 8;
        if (g.fuel < 0x400) { g.recharging = 0; sound_play(SND_TONE4); }
        else {
            g.shield += 2;
            if (g.shield > 0xff) { g.shield = 0xff; g.recharging = 0; sound_play(SND_TONE4); }
        }
    }

    g.shield_on = 0;
    if (in & IN_SHIELD) {
        g.recharging = 0;
        if (g.shield > 4) { g.shield--; g.shield_on = 1; }
    }
}

void game_tick(unsigned input)
{
    s_prev_fx = g.fx; s_prev_fy = g.fy;
    s_prev_cam_x = g.cam_x; s_prev_cam_y = g.cam_y;

    /* Update order of FUN_000319b4's tick block. */
    if (g.game_over) { g.tick++; return; }
    ship_tick(input);
    mship_tick();
    objects_tick();
    photons_tick();
    nova_tick((input & IN_BOMB) != 0);
    eshots_tick();
    nova_damage();
    g.aggr += 0x80;
    if (g.aggr > 0xffffff) g.aggr = 0xffdfff;
    g.anim ^= 1;                              /* FUN_0002e57c counters */
    g.c16 = (g.c16 + 1) & 7;
    g.c18 = (g.c18 + 1) & 3;
    g.c12 = (g.c12 + 1) & 0x1f;
    g.c14 = (g.c14 + 1) & 0xf;
    g.c10 = (g.c10 + 1) & 0x3f;
    update_camera();
    /* Draw-pass logic, run once per tick here. */
    ship_terrain_collision();
    collisions_frame();
    mship_collisions();
    objects_timers_tick();

    /* FUN_00030b50: after a crash the next ship arrives in the mothership
     * (FUN_000408e0 spends a reserve ship; none left = game over). */
    if (g.dead && ++g.dead_timer > 0x32) {
        if (--g.ships < 0) { g.ships = 0; g.game_over = 1; }
        else mship_new_life();
        s_prev_fx = g.fx; s_prev_fy = g.fy;
        s_prev_cam_x = g.cam_x; s_prev_cam_y = g.cam_y;
    }
    /* FUN_0002324c: planetoid cleared: +20,000 and warp to the next one. */
    if (g.planetoid_complete) {
        score_add(2, 3);
        if (g.planetoid_index + 1 < g.galaxy->count) {
            int keep_ships = g.ships;
            game_start_planetoid(g.galaxy, g.planetoid_index + 1);
            g.ships = keep_ships;
        } else {
            g.phase = 0x37;     /* galaxy done; the home-planetoid ending is registered-only */
            g.planetoid_complete = 0;
            g.game_over = 2;
        }
        s_prev_fx = g.fx; s_prev_fy = g.fy;
        s_prev_cam_x = g.cam_x; s_prev_cam_y = g.cam_y;
    }
    if (g.oids_carried == 8 || g.all_rescued_msg) g.oid_wave++;
    else g.oid_wave = 0;
    g.tick++;
}

static int lerp_wrap(int a, int b, float t, int wrap)
{
    int d = b - a;
    if (d > wrap / 2) d -= wrap;
    if (d < -wrap / 2) d += wrap;
    return (int)(a + d * t);
}

void game_render(float t, int win_w, int win_h)
{
    g.view_w = (int16_t)(win_w / 2);
    g.view_h = (int16_t)(win_h / 2);
    gfx_begin_frame(win_w, win_h);

    int cam_x = lerp_wrap(s_prev_cam_x, g.cam_x, t, 0x800) & 0x7ff;
    int cam_y = lerp_wrap(s_prev_cam_y, g.cam_y, t, 1 << 20);
    int sx = lerp_wrap(s_prev_fx, g.fx, t, 0x80000) >> 8;
    int sy = lerp_wrap(s_prev_fy, g.fy, t, 1 << 30) >> 8;

    hud_stars_draw(cam_x, cam_y, g.view_w);
    terrain_draw(cam_x, cam_y, g.view_w);
    photons_draw(cam_x, cam_y);
    bases_draw(cam_x, cam_y, g.view_w, g.tick);

    exhaust_draw(cam_x, cam_y);
    objects_draw(cam_x, cam_y);
    if (!g.dead) {
        int px = ((sx - (cam_x - 0x3ff)) & 0x7ff) - 0x3ff;
        int py = sy - cam_y;
        uint32_t grp = !g.thrusting ? SPR_SHIP_A : (g.anim ? SPR_SHIP_B : SPR_SHIP_C);
        spr_draw(spr_at(grp, g.dir >> 1), px, py);
        if (g.shield_on) spr_draw(spr_at(0x72450, s_shield_spr[g.shield >> 5]), px, py);
    }
    mship_draw(cam_x, cam_y);
    nova_draw(cam_x, cam_y);
    hud_draw_status();
}
