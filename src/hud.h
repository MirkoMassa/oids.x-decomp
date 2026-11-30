#ifndef OIDS_HUD_H
#define OIDS_HUD_H

void hud_init(void);
void hud_stars_init(int planetoid_index);
void hud_stars_draw(int cam_x, int cam_y, int view_w);
void hud_draw_status(void);
void hud_draw_messages(int win_w, int paused);

/* Original-font text in window pixels; "`<hex>" changes colour. */
int  text_width(const char *s);
void text_draw(float px, float py, const char *s, int color);
void text_center(int win_w, float py, const char *s, int color);

#endif
