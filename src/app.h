/*
 * Front end: Galaxy Chooser, Preferences, About, warp screen, game over and
 * the in-game loop. The original builds these from Carbon nib windows; the
 * port draws them in the game window with the original font and artwork.
 */
#ifndef OIDS_APP_H
#define OIDS_APP_H

#include <SDL.h>

enum { ACT_LEFT, ACT_RIGHT, ACT_THRUST, ACT_FIRE, ACT_BOMB, ACT_SHIELD, ACT_RECHARGE, ACT_PAUSE, ACT_COUNT };

typedef struct {
    SDL_Scancode key[ACT_COUNT];
    int volume;          /* 0..10 */
    int big_stars, galaxies, exhaust;
} Prefs;

extern Prefs g_prefs;

void app_init(int start_galaxy, int start_planetoid, int skip_chooser);
/* One frame: events already handled by app_event. Returns 0 to quit. */
int  app_frame(double dt_ms, int win_w, int win_h);
void app_event(const SDL_Event *e);
/* Test hook: logic-only fast forward used by screenshot mode. */
void app_fast_ticks(int n, unsigned (*input)(void));
int  app_in_game(void);
void app_debug_screen(const char *name);   /* test hook */

#endif
