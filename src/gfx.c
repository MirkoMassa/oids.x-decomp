#include "gfx.h"

#include <SDL.h>
#include <SDL_opengl.h>

unsigned gfx_upload_rgba(const unsigned char *rgba, int w, int h)
{
    GLuint t;
    glGenTextures(1, &t);
    glBindTexture(GL_TEXTURE_2D, t);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
    return t;
}

void gfx_init(void)
{
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glAlphaFunc(GL_GREATER, 0.0f);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    glClearColor(0, 0, 0, 1);
}

static int s_drawable_w, s_drawable_h;

static float s_dpi = 1.0f;

void gfx_set_drawable(int w, int h) { s_drawable_w = w; s_drawable_h = h; }

float gfx_dpi(void) { return s_dpi; }

void gfx_begin_frame(int w, int h)
{
    glViewport(0, 0, s_drawable_w ? s_drawable_w : w, s_drawable_h ? s_drawable_h : h);
    s_dpi = (s_drawable_w && w) ? (float)s_drawable_w / (float)w : 1.0f;
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, w, h, 0, 0, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glClear(GL_COLOR_BUFFER_BIT);
}

void spr_draw_px(const Sprite *s, float px, float py, float scale)
{
    if (!s || !s->loaded) return;
    if (s->alpha_test) glEnable(GL_ALPHA_TEST);
    if (s->blend) glEnable(GL_BLEND);
    glEnable(GL_TEXTURE_2D);
    glColor4us(s->color[0], s->color[1], s->color[2], s->color[3]);
    glPushMatrix();
    glTranslatef(px, py, 0);
    if (s->angle != 0.0f) glRotatef(s->angle, 0, 0, 1);
    glTranslatef(-s->hot_x * scale, -s->hot_y * scale, 0);
    glBindTexture(GL_TEXTURE_2D, s->tex);
    float w = s->w * scale, h = s->h * scale;
    glBegin(GL_TRIANGLE_STRIP);
    glTexCoord2f(0, 0); glVertex2f(0, 0);
    glTexCoord2f(1, 0); glVertex2f(w, 0);
    glTexCoord2f(0, 1); glVertex2f(0, h);
    glTexCoord2f(1, 1); glVertex2f(w, h);
    glEnd();
    glPopMatrix();
    glDisable(GL_TEXTURE_2D);
    if (s->alpha_test) glDisable(GL_ALPHA_TEST);
    if (s->blend) glDisable(GL_BLEND);
}

void spr_draw(const Sprite *s, int x, int y)
{
    spr_draw_px(s, (float)(x * 2), (float)(y * 2), 1.0f);
}

void gfx_fill_rect(float x, float y, float w, float h, float r, float g, float b, float a)
{
    if (a < 1.0f) glEnable(GL_BLEND);
    glColor4f(r, g, b, a);
    glBegin(GL_TRIANGLE_STRIP);
    glVertex2f(x, y); glVertex2f(x + w, y); glVertex2f(x, y + h); glVertex2f(x + w, y + h);
    glEnd();
    if (a < 1.0f) glDisable(GL_BLEND);
}

void gfx_draw_sub(const Sprite *s, int sx, int sy, int sw, int sh, float px, float py,
                  float r, float g, float b)
{
    if (!s || !s->loaded) return;
    glEnable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glEnable(GL_ALPHA_TEST);
    glBindTexture(GL_TEXTURE_2D, s->tex);
    glColor4f(r, g, b, 1);
    float u0 = (float)sx / s->w, v0 = (float)sy / s->h;
    float u1 = (float)(sx + sw) / s->w, v1 = (float)(sy + sh) / s->h;
    glBegin(GL_TRIANGLE_STRIP);
    glTexCoord2f(u0, v0); glVertex2f(px, py);
    glTexCoord2f(u1, v0); glVertex2f(px + sw, py);
    glTexCoord2f(u0, v1); glVertex2f(px, py + sh);
    glTexCoord2f(u1, v1); glVertex2f(px + sw, py + sh);
    glEnd();
    glDisable(GL_ALPHA_TEST);
    glDisable(GL_BLEND);
    glDisable(GL_TEXTURE_2D);
}
