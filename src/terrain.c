#include "terrain.h"
#include "gfx.h"
#include "lib.h"
#include "orig.h"
#include "sprites.h"
#include "util.h"

#include <string.h>

int16_t g_col_tile[3][NUM_COLUMNS];
int16_t g_col_y[3][NUM_COLUMNS];

static int16_t s_tile_h[NUM_TILES + 2];       /* DAT_0005a788, index -1 handled */
static int16_t s_profile[NUM_TILES][16];      /* DAT_00060138 */

void terrain_init(const char *lib_path)
{
    orig_s16_array(0x5a788, s_tile_h, NUM_TILES + 2);
    lib_open(lib_path);
    /* Terrain tiles are LIB items 56..87; surface row = first colour-14 pixel
     * (stored nibble 0xe) in each even column, halved (FUN_0003b53c). */
    for (int t = 0; t < NUM_TILES; t++) {
        Img4 img;
        if (!lib_decode(56 + t, &img)) DIE("OIDS.LIB: cannot decode terrain item %d", 56 + t);
        for (int x = 0; x < 32; x += 2) {
            int r = 0;
            while (r < img.h && img.px[r * img.stride + x] != 0xe) r++;
            s_profile[t][x / 2] = (int16_t)(r >> 1);
        }
        free(img.px);
    }
}

int terrain_tile_height(int tile) { return (tile >= 0 && tile < NUM_TILES + 2) ? s_tile_h[tile] : 0; }
int terrain_profile(int tile, int sub) { return (tile >= 0 && tile < NUM_TILES) ? s_profile[tile][sub & 15] : 0; }

void terrain_load(const Planetoid *p)
{
    for (int l = 0; l < 3; l++)
        for (int c = 0; c < NUM_COLUMNS; c++) {
            g_col_tile[l][c] = p->tile[l][c];
            g_col_y[l][c] = p->tile[l][c] < 0 ? TERRAIN_NONE_Y : p->ty[l][c];
        }
}

void terrain_draw(int cam_x, int cam_y, int view_w)
{
    int col = (cam_x >> 4) & 0x7f;
    int sx = (cam_x >> 4) << 4;
    for (int i = 0; i <= (view_w >> 4) + 1; i++) {
        int dx = sx - cam_x;
        if (dx < -15) dx += 0x7ff;
        for (int l = 0; l < 3; l++)
            if (g_col_tile[l][col] >= 0)
                spr_draw(spr_at(SPR_TERRAIN, g_col_tile[l][col]), dx, g_col_y[l][col] - cam_y);
        col = (col + 1) & 0x7f;
        sx += 16;
    }
}

/* Height helpers treat tile -1 like the original's out-of-table read. */
#define TH(t) ((t) < 0 ? 0 : s_tile_h[(t)])
#define PROF(t, s) ((t) < 0 ? 0 : s_profile[(t)][(s)])

int terrain_hit(int x, int y)
{
    int c = (x >> 4) & 0x7f, sub = x & 0xf;
    int y0 = g_col_y[0][c], y1 = g_col_y[1][c], y2 = g_col_y[2][c];
    int t0 = g_col_tile[0][c], t1 = g_col_tile[1][c], t2 = g_col_tile[2][c];

    if (!((y2 <= y && t2 != -1) || y <= y1 + TH(t1))) return 0;
    if (y < y0) return 0;
    if (y2 + TH(t2) < y && t2 != -1) return 3;
    int bot0 = y0 + TH(t0);
    if (bot0 < y && y < y1) {
        if (y1 - y < y - bot0 || t0 == -1) return 2;
        return 1;
    }
    if (t2 == -1 && t1 == -1 && t0 == -1) return 0;

    int base, tile, result, solid_below;
    if (y < y0 || bot0 <= y) {
        if (y < y2 || y2 + TH(t2) <= y) {
            base = y1; tile = t1; result = 2; solid_below = 0;
        } else {
            base = y2; tile = t2; result = 3; solid_below = 1;
        }
    } else {
        base = y0; tile = t0; result = 1; solid_below = 1;
    }
    int rel = y - base;
    if (solid_below) {
        if (rel < PROF(tile, sub)) return 0;
        if (y1 <= y && y < y1 + TH(t1) + 2) {
            int mid1 = y1 + ((PROF(t1, 0) + PROF(t1, 15)) >> 1);
            int midb = base + ((PROF(tile, 0) + PROF(tile, 15)) >> 1);
            if (mid1 < midb) return result;
            rel = y - y1;
            tile = t1;
        } else {
            return result;
        }
    }
    if (PROF(tile, sub) < rel) return 0;
    return result;
}

int terrain_ground_below(int x, int y)
{
    int c = (x >> 4) & 0x7f, sub = x & 0xf;
    if (g_col_tile[0][c] != -1) {
        int d = g_col_y[0][c] + PROF(g_col_tile[0][c], sub) - y;
        if (d >= -4) return d;
    }
    return g_col_y[2][c] + PROF(g_col_tile[2][c], sub) - y;
}

int terrain_height_above(int x, int y)
{
    int c = (x >> 4) & 0x7f, sub = x & 0xf;
    if (g_col_tile[0][c] < 0)
        return g_col_y[2][c] + PROF(g_col_tile[2][c], sub) - y;
    return g_col_y[0][c] + PROF(g_col_tile[0][c], sub) - y;
}
