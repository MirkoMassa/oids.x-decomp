/*
 * OIDS.LIB: the original 1990 4-bit artwork. The port uses it for exactly
 * what OIDS.X used it for at runtime: terrain surface profiles and per-row
 * collision masks (FUN_0003b958 / FUN_0003c4c8 / FUN_0003b6d8).
 * Item numbers equal the RGBA sprite ids in /graphics.
 */
#ifndef OIDS_LIB_H
#define OIDS_LIB_H

#include <stdint.h>

typedef struct { int w, h, stride; uint8_t *px; } Img4;   /* px = stored nibbles */

/* Per-row horizontal extents in half-resolution units. Empty row: l=0x7f, r=-128. */
typedef struct Mask {
    int     rows;
    int8_t  l[160], r[160];
} Mask;

void lib_open(const char *path);
int  lib_decode(int item, Img4 *out);     /* caller frees out->px */
void lib_build_mask(int item, Mask *m);   /* FUN_0003b6d8 with marker colour 14 */

/* FUN_00017dd8: do mask A at (ax,ay) (ah rows) and mask B at (bx,by) (bh rows)
 * overlap? Callers do the coarse bounding test first. */
int  mask_collide(int ax, int ay, int ah, const Mask *a, int bx, int by, int bh, const Mask *b);

#endif
