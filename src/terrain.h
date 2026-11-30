/*
 * Planetoid terrain: 128 columns x 16 logical px (world wraps at 2048).
 * Each column has three layers; each layer is a tile (0..31, -1 = none) at a
 * y position. Layer 2 is normally the ground surface, layers 0/1 build
 * overhangs/caves.
 *
 * Original globals (half-res logical units):
 *   tile[0] DAT_00060038 / y[0] DAT_0005fd38
 *   tile[1] DAT_0005ff38 / y[1] DAT_0005fc38
 *   tile[2] DAT_0005fe38 / y[2] DAT_0005fb38
 *   g_tile_height DAT_0005a788 (data), g_profile DAT_00060138 (built from
 *   OIDS.LIB items 56..87 by FUN_0003b53c).
 */
#ifndef OIDS_TERRAIN_H
#define OIDS_TERRAIN_H

#include "galaxy.h"
#include <stdint.h>

#define NUM_TILES  32
#define TERRAIN_NONE_Y (-999)   /* 0xfc19 */

extern int16_t g_col_tile[3][NUM_COLUMNS];
extern int16_t g_col_y[3][NUM_COLUMNS];

void terrain_init(const char *oids_lib_path);   /* builds g_profile */
void terrain_load(const Planetoid *p);          /* FUN_0002a800 */
void terrain_draw(int cam_x, int cam_y, int view_w);   /* FUN_00041044 */

/* FUN_00041460: 0 = free, 1/2/3 = inside a terrain layer. */
int  terrain_hit(int x, int y);
/* FUN_00040374: surface y (with profile) minus y at x. */
int  terrain_height_above(int x, int y);
/* FUN_000402c0: distance from y down to the surface at x (negative = above). */
int  terrain_ground_below(int x, int y);
int  terrain_tile_height(int tile);
int  terrain_profile(int tile, int sub_x);

#endif
