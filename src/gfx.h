/*
 * OpenGL 2D layer. Mirrors the original AGL setup (FUN_00037c70):
 * glOrtho(0,w,h,0), y down, pixel units. Game logic uses half-resolution
 * coordinates; spr_draw() doubles them like FUN_0002bd84 does.
 */
#ifndef OIDS_GFX_H
#define OIDS_GFX_H

#include "sprites.h"

unsigned gfx_upload_rgba(const unsigned char *rgba, int w, int h);
void gfx_init(void);
/* Physical framebuffer size (HiDPI); w/h passed to gfx_begin_frame are in
 * window points, which is the coordinate system everything draws in. */
void gfx_set_drawable(int w, int h);
void gfx_begin_frame(int w, int h);
/* Device pixels per window point (2 on Retina). */
float gfx_dpi(void);

/* FUN_0002bd84: draw at logical (x,y) (pixel = 2x,2y), scale 1. */
void spr_draw(const Sprite *s, int x, int y);
/* FUN_000379f4: draw at pixel position with explicit scale. */
void spr_draw_px(const Sprite *s, float px, float py, float scale);

/* Draws pixels (sx,sy,sw,sh) of a sprite texture at pixel (px,py), tinted. */
void gfx_draw_sub(const Sprite *s, int sx, int sy, int sw, int sh, float px, float py,
                  float r, float g, float b);
void gfx_fill_rect(float x, float y, float w, float h, float r, float g, float b, float a);

#endif
