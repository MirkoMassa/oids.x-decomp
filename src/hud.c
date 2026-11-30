/*
 * Status display, original font text, centre messages and the starfield.
 *   text      FUN_0003df98 / FUN_0003e198 / FUN_0003e240 (font = RGBA 0x384,
 *             112 glyphs of 32x16 px from char 0x10, 16 px advance,
 *             "`<hex>" switches palette colour)
 *   status    FUN_00040424
 *   messages  FUN_00030b50
 *   stars     FUN_000418e4 / FUN_00041afc (setup), FUN_000411a0 (draw)
 */
#include "hud.h"
#include "app.h"
#include "game.h"
#include "gfx.h"
#include "mship.h"
#include "objects.h"
#include "orig.h"
#include "sprites.h"
#include "terrain.h"
#include "weapons.h"

#include <string.h>

#define SPR_FONT      0x6d740u
#define SPR_FUEL      0x6df00u   /* 16 levels */
#define SPR_FUEL_OUT  0x708e4u
#define SPR_SHIELD    0x6e240u   /* 12: 6 levels + 6 flashing */
#define SPR_SHIPICON  0x708b0u
#define SPR_NOVAICON  0x70438u   /* index 3 = 0x704d4 */
#define SPR_OBJ       0x6ea30u
#define SPR_NEB_SMALL 0x6dc58u
#define SPR_NEB_BIG   0x6dd28u

static uint8_t  s_special[12];        /* 0x5b668: non-ASCII glyph map */
static int16_t  s_shield_lvl[9];      /* 0x5b690 */
static int16_t  s_flash_col[8];       /* 0x5b6a0 */
static int16_t  s_star_col[8], s_star_big[8];   /* 0x5b738 / 0x5b748 */
static int8_t   s_oidfr[16];          /* 0x5a470 */

static int16_t s_star_x[128], s_star_y[128];
static int16_t s_neb_x[128], s_neb_y[128], s_neb_k[128];
static int16_t s_big_x[7], s_big_y[7], s_big_k[7];
static uint32_t s_bg_rng;

void hud_init(void)
{
    for (int i = 0; i < 12; i++) s_special[i] = orig_u8(0x5b668 + (uint32_t)i);
    orig_s16_array(0x5b690, s_shield_lvl, 9);
    orig_s16_array(0x5b6a0, s_flash_col, 8);
    orig_s16_array(0x5b738, s_star_col, 8);
    orig_s16_array(0x5b748, s_star_big, 8);
    for (int i = 0; i < 16; i++) s_oidfr[i] = (int8_t)orig_u8(0x5a470 + (uint32_t)i);
}

/* ---- text ---- */

static void glyph(int c, float px, float py, int color)
{
    int gi;
    unsigned char uc = (unsigned char)c;
    if (uc >= ' ' && uc <= '~' && uc != '`') gi = uc - 0x10;
    else {
        gi = 0;
        while (gi < 11 && s_special[gi] != uc) gi++;
    }
    float r, g_, b;
    palette_rgb(color, &r, &g_, &b);
    gfx_draw_sub(spr_addr(SPR_FONT), 0, gi * 16, 32, 16, px, py, r, g_, b);
}

int text_width(const char *s)
{
    int n = 0;
    for (; *s; s++) {
        if (*s == '`') { if (s[1]) s++; continue; }
        n++;
    }
    return n * 16;
}

void text_draw(float px, float py, const char *s, int color)
{
    float x = px;
    for (; *s; s++) {
        if (*s == '`' && s[1]) {
            char h = *++s;
            color = h <= '9' ? (h & 0xf) : h <= 'F' ? h - 0x37 : h - 0x57;
            continue;
        }
        if (*s == '\n') { x = px; py += 16; continue; }
        glyph(*s, x, py, color);
        x += 16;
    }
}

void text_center(int win_w, float py, const char *s, int color)
{
    text_draw((float)(win_w - text_width(s)) / 2, py, s, color);
}

/* ---- starfield ---- */

static uint32_t bg_rand(void)
{
    s_bg_rng ^= s_bg_rng << 13; s_bg_rng ^= s_bg_rng >> 17; s_bg_rng ^= s_bg_rng << 5;
    return s_bg_rng;
}

void hud_stars_init(int planetoid_index)
{
    s_bg_rng = 0x9e3779b9u ^ (uint32_t)(planetoid_index * 7919 + 1);
    for (int c = 0; c < 128; c++) {
        s_neb_x[c] = s_neb_y[c] = s_neb_k[c] = 0;
        s_star_x[c] = (int16_t)(c * 16 + (bg_rand() & 0xf));
        s_star_y[c] = (int16_t)(bg_rand() & 0x1ff);
        if (s_star_y[c] > 399) s_star_y[c] = 0;
        int tries = 4;
        while ((terrain_hit(s_star_x[c], s_star_y[c]) || s_star_y[c] == 0) && --tries)
            s_star_y[c] = (int16_t)(bg_rand() & 0x1ff);
        if (tries == 0) { s_star_x[c] = s_star_y[c] = 0; continue; }
        if ((bg_rand() & 1) && (s_star_x[c] & 1)) {
            s_neb_x[c] = s_star_x[c];
            s_neb_y[c] = s_star_y[c];
            s_neb_k[c] = (bg_rand() & 1) ? (int16_t)(bg_rand() & 1) : (int16_t)((bg_rand() & 1) + 2);
            s_star_x[c] = s_star_y[c] = 0;
        }
    }
    /* Large nebulae: 7, at least 0x300 apart, not overlapping terrain. */
    int k = (int)(bg_rand() & 3);
    for (int i = 0; i < 7; i++) { s_big_k[i] = (int16_t)k; if (++k > 6) k = 0; s_big_x[i] = s_big_y[i] = 0; }
    for (int i = 0; i < 7; i++) {
        int ok = 0;
        for (int tries = 0; tries < 50 && !ok; tries++) {
            int x = (int)(bg_rand() & 0x7ff), y = (int)(bg_rand() % 399);
            ok = x != 0;
            for (int j = 0; j < 7 && ok; j++)
                if (j != i && s_big_x[j] && iabs_(wrapd(x, s_big_x[j])) < 0x300) ok = 0;
            for (int d = -48; d <= 48 && ok; d += 16)
                if (terrain_hit((x + d) & 0x7ff, y) || terrain_hit((x + d) & 0x7ff, y - 32) ||
                    terrain_hit((x + d) & 0x7ff, y + 32))
                    ok = 0;
            if (ok) { s_big_x[i] = (int16_t)x; s_big_y[i] = (int16_t)y; }
        }
    }
}

void hud_stars_draw(int cam_x, int cam_y, int view_w)
{
    int cam_m = (cam_x - 0x40) & 0x7ff;
    for (int i = 0; i < 7 && g_prefs.galaxies; i++)
        if (s_big_x[i])
            spr_draw_px(spr_at(SPR_NEB_BIG, s_big_k[i]), (float)((((s_big_x[i] - cam_m) & 0x7ff) - 0x40) * 2),
                        (float)((s_big_y[i] - cam_y) * 2), 1.0f);
    int c = (cam_x >> 4) & 0x7f;
    for (int n = (view_w >> 4) + 2; n > 0; n--, c = (c + 1) & 0x7f) {
        if (s_star_x[c]) {
            int k = s_star_y[c] & 7;
            draw_dot(((s_star_x[c] - cam_m) & 0x7ff) - 0x40, s_star_y[c] - cam_y, s_star_big[k] != 0, s_star_col[k]);
        }
        if (s_neb_x[c] && g_prefs.big_stars)
            spr_draw_px(spr_at(SPR_NEB_SMALL, s_neb_k[c]), (float)((((s_neb_x[c] - cam_m) & 0x7ff) - 0x40) * 2),
                        (float)((s_neb_y[c] - cam_y) * 2), 1.0f);
    }
}

/* ---- status display ---- */

void hud_draw_status(void)
{
    /* Score: 8 digits, leading zeros of the first six blanked. */
    char buf[9];
    int lead = 1;
    for (int i = 0; i < 8; i++) {
        if (i < 6 && lead && g.score[i] == 0) buf[i] = ' ';
        else { lead = 0; buf[i] = (char)('0' + g.score[i]); }
    }
    buf[8] = 0;
    int fl = g.shield_flash > 3 ? g.shield_flash : 4;
    text_draw(0, 0, buf, s_flash_col[fl & 7]);
    if (g.shield_flash && !g.anim) g.shield_flash--;

    if (g.fuel == 0) spr_draw(spr_addr(SPR_FUEL_OUT), 0x44, 0);
    else spr_draw(spr_at(SPR_FUEL, (int)(g.fuel >> 10) & 15), 0x44, 0);

    int lvl = s_shield_lvl[(g.shield >> 5) & 7];
    if ((!g.recharging || g.c18 < 2 || g.dead) && g.shield > 4) spr_draw(spr_at(SPR_SHIELD, lvl), 0x59, 0);
    else spr_draw(spr_at(SPR_SHIELD, lvl + 6), 0x59, 0);

    int x = 100;
    int n = g.ships + (g.docked == 1);
    if (n > 10) n = 10;
    for (; n > 0; n--, x += 8) spr_draw(spr_addr(SPR_SHIPICON), x, 0);

    if (g.oids_carried) {
        x++;
        int f;
        if (g.oids_carried == 8 || g.all_rescued_msg) f = g.oid_wave < 0x40 ? (g.oid_wave & 3) + 8 : 9;
        else f = 0xb;
        unsigned k = 0;
        for (int i = 0; i < g.oids_carried; i++) {
            if (!g.dead) spr_draw(spr_at(SPR_OBJ, 80 + f), x, -1);
            else if (g.dead_timer < 0x14) spr_draw(spr_at(SPR_OBJ, 80 + s_oidfr[g.dead_timer & 15] + 0xc), x, -1);
            k++;
            x += 6 + ((k & 3) == 0 ? 2 : 0);
        }
    }
    x++;
    int nv = g.novas > 10 ? 10 : g.novas;
    for (; nv > 0; nv--, x += 8) spr_draw(spr_at(SPR_NOVAICON, 3), x - 3, -2);
}

/* ---- centre messages (FUN_00030b50) ---- */

void hud_draw_messages(int win_w, int paused)
{
    int vh = g.view_h;
    if (g.game_over) {
        text_center(win_w, (float)vh, g.game_over == 2 ? "Mission Complete" : "Game Over", 0);
        if (g.game_over == 2)
            text_center(win_w, (float)vh + 40,
                        "You completed the mission.  If this were a registered copy,\n"
                        "   you would get to see the ending planetoid...", 9);
        text_center(win_w, (float)(2 * vh - 40), "Press Return for the Galaxy Chooser", 6);
        return;
    }
    if (paused) {
        text_center(win_w, (float)vh, "Press Enter to resume game.", 0);
        return;
    }
    if (!oids_remaining()) {
        int y = vh >> 2;
        if (!(vh >> 1 < g.y - g.cam_y)) y += vh >> 1;
        text_center(win_w, (float)(y * 2), "All OIDS have been rescued!", 0);
    }
}
