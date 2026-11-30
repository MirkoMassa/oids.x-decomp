#include "app.h"
#include "galaxy.h"
#include "game.h"
#include "gfx.h"
#include "hud.h"
#include "sound.h"
#include "sprites.h"
#include "util.h"

#include <stdio.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <dirent.h>
#endif

Prefs g_prefs;

enum { SCR_CHOOSER, SCR_PLAY, SCR_WARP, SCR_GAMEOVER, SCR_PREFS, SCR_ABOUT };

#define MAX_GAL 128
typedef struct { char file[272]; char name[17]; char author[17]; int count; } GalEntry;
typedef struct { char galaxy[64]; long score; char pilot[24]; } HiScore;

static GalEntry s_list[MAX_GAL];
static int      s_nlist, s_sel;
static HiScore  s_hi[MAX_GAL];
static int      s_nhi;
static int      s_screen = SCR_ABOUT, s_paused, s_pref_sel, s_pref_wait;
static double   s_acc, s_warp_ms;
static Galaxy   s_galaxy;
static int      s_last_planetoid;
static char     s_pref_path[1024];

static const char *k_act_name[ACT_COUNT] = {
    "Rotate counterclockwise", "Rotate clockwise", "Thrust", "Fire", "Fire NovaBomb",
    "Shields on", "Recharge shield", "Pause game",
};

/* ---------------- preferences & high scores ---------------- */

static void prefs_defaults(void)
{
    g_prefs.key[ACT_LEFT] = SDL_SCANCODE_LEFT;
    g_prefs.key[ACT_RIGHT] = SDL_SCANCODE_RIGHT;
    g_prefs.key[ACT_THRUST] = SDL_SCANCODE_LSHIFT;
    g_prefs.key[ACT_FIRE] = SDL_SCANCODE_LCTRL;
    g_prefs.key[ACT_BOMB] = SDL_SCANCODE_UP;
    g_prefs.key[ACT_SHIELD] = SDL_SCANCODE_DOWN;
    g_prefs.key[ACT_RECHARGE] = SDL_SCANCODE_SPACE;
    g_prefs.key[ACT_PAUSE] = SDL_SCANCODE_ESCAPE;
    g_prefs.volume = 8;
    g_prefs.big_stars = g_prefs.galaxies = g_prefs.exhaust = 1;
}

static void pref_file(char *out, size_t n, const char *leaf)
{
    if (!s_pref_path[0]) {
        char *p = SDL_GetPrefPath("Xavagus", "OIDS.X port");
        snprintf(s_pref_path, sizeof s_pref_path, "%s", p ? p : "./");
        SDL_free(p);
    }
    snprintf(out, n, "%s%s", s_pref_path, leaf);
}

static void prefs_save(void)
{
    char p[1100];
    pref_file(p, sizeof p, "prefs.txt");
    FILE *f = fopen(p, "w");
    if (!f) return;
    for (int i = 0; i < ACT_COUNT; i++) fprintf(f, "key%d %d\n", i, (int)g_prefs.key[i]);
    fprintf(f, "volume %d\nbig_stars %d\ngalaxies %d\nexhaust %d\n", g_prefs.volume, g_prefs.big_stars,
            g_prefs.galaxies, g_prefs.exhaust);
    fclose(f);
}

static void prefs_load(void)
{
    prefs_defaults();
    char p[1100], k[32];
    int v;
    pref_file(p, sizeof p, "prefs.txt");
    FILE *f = fopen(p, "r");
    if (!f) return;
    while (fscanf(f, "%31s %d", k, &v) == 2) {
        int i;
        if (sscanf(k, "key%d", &i) == 1 && i >= 0 && i < ACT_COUNT) g_prefs.key[i] = (SDL_Scancode)v;
        else if (!strcmp(k, "volume")) g_prefs.volume = v;
        else if (!strcmp(k, "big_stars")) g_prefs.big_stars = v;
        else if (!strcmp(k, "galaxies")) g_prefs.galaxies = v;
        else if (!strcmp(k, "exhaust")) g_prefs.exhaust = v;
    }
    fclose(f);
}

static void scores_load(void)
{
    char p[1100];
    pref_file(p, sizeof p, "scores.txt");
    FILE *f = fopen(p, "r");
    s_nhi = 0;
    if (!f) return;
    while (s_nhi < MAX_GAL && fscanf(f, " %63[^\t]\t%ld\t%23[^\n]", s_hi[s_nhi].galaxy, &s_hi[s_nhi].score,
                                     s_hi[s_nhi].pilot) == 3)
        s_nhi++;
    fclose(f);
}

static HiScore *score_for(const char *galaxy)
{
    for (int i = 0; i < s_nhi; i++) if (!strcmp(s_hi[i].galaxy, galaxy)) return &s_hi[i];
    return NULL;
}

/* ---------------- galaxy list ---------------- */

static void add_galaxy(const char *file)
{
    if (s_nlist >= MAX_GAL || file[0] == '.' || !strcmp(file, "Icon") || !strcmp(file, "Icon\r")) return;
    char p[1700];
    snprintf(p, sizeof p, "%s/%s", g_galaxies_dir, file);
    Galaxy *gal = (Galaxy *)malloc(sizeof(Galaxy));
    if (galaxy_load(gal, p) && gal->count > 0) {
        GalEntry *e = &s_list[s_nlist++];
        snprintf(e->file, sizeof e->file, "%s", file);
        snprintf(e->name, sizeof e->name, "%s", gal->name);
        snprintf(e->author, sizeof e->author, "%s", gal->author);
        e->count = gal->count;
    }
    free(gal);
}

static int cmp_entry(const void *a, const void *b)
{
    return SDL_strcasecmp(((const GalEntry *)a)->file, ((const GalEntry *)b)->file);
}

static void scan_galaxies(void)
{
    s_nlist = 0;
#ifdef _WIN32
    char pat[1500];
    snprintf(pat, sizeof pat, "%s\\*", g_galaxies_dir);
    WIN32_FIND_DATAA fd;
    HANDLE h = FindFirstFileA(pat, &fd);
    if (h != INVALID_HANDLE_VALUE) {
        do { if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) add_galaxy(fd.cFileName); } while (FindNextFileA(h, &fd));
        FindClose(h);
    }
#else
    DIR *d = opendir(g_galaxies_dir);
    if (d) {
        struct dirent *de;
        while ((de = readdir(d)) != NULL) add_galaxy(de->d_name);
        closedir(d);
    }
#endif
    qsort(s_list, (size_t)s_nlist, sizeof s_list[0], cmp_entry);
    /* Novoids first: the manual recommends starting there. */
    for (int i = 0; i < s_nlist; i++)
        if (!strcmp(s_list[i].file, "Novoids") && i) { GalEntry t = s_list[i]; memmove(&s_list[1], &s_list[0], sizeof(GalEntry) * (size_t)i); s_list[0] = t; }
}

/* ---------------- flow ---------------- */

static void start_galaxy(int idx, int planetoid)
{
    char p[1700];
    snprintf(p, sizeof p, "%s/%s", g_galaxies_dir, s_list[idx].file);
    if (!galaxy_load(&s_galaxy, p)) return;
    if (planetoid >= s_galaxy.count) planetoid = 0;
    g.ships = 0;
    g.game_over = 0;
    game_start_planetoid(&s_galaxy, 0);
    if (planetoid) game_start_planetoid(&s_galaxy, planetoid);
    s_last_planetoid = g.planetoid_index;
    s_screen = SCR_WARP;
    s_warp_ms = 0;
    s_acc = 0;
    s_paused = 0;
    sound_play(SND_WARP1);
}

void app_init(int start_galaxy_idx, int start_planetoid, int skip_chooser)
{
    prefs_load();
    scores_load();
    scan_galaxies();
    if (s_nlist == 0) DIE("No galaxies found in %s", g_galaxies_dir);
    if (start_galaxy_idx >= s_nlist) start_galaxy_idx = 0;
    s_sel = start_galaxy_idx;
    if (skip_chooser) {
        start_galaxy(start_galaxy_idx, start_planetoid);
        s_screen = SCR_PLAY;
    } else {
        s_screen = SCR_ABOUT;   /* the unregistered nag, as the original shows at launch */
    }
}

int app_in_game(void) { return s_screen == SCR_PLAY; }

static SDL_GameController *s_pad;

static unsigned read_pad(void)
{
    if (!s_pad) {
        for (int i = 0; i < SDL_NumJoysticks() && !s_pad; i++)
            if (SDL_IsGameController(i)) s_pad = SDL_GameControllerOpen(i);
        if (!s_pad) return 0;
    }
    if (!SDL_GameControllerGetAttached(s_pad)) { SDL_GameControllerClose(s_pad); s_pad = NULL; return 0; }
    unsigned in = 0;
    int ax = SDL_GameControllerGetAxis(s_pad, SDL_CONTROLLER_AXIS_LEFTX);
    if (ax < -12000 || SDL_GameControllerGetButton(s_pad, SDL_CONTROLLER_BUTTON_DPAD_LEFT)) in |= IN_LEFT;
    if (ax > 12000 || SDL_GameControllerGetButton(s_pad, SDL_CONTROLLER_BUTTON_DPAD_RIGHT)) in |= IN_RIGHT;
    if (SDL_GameControllerGetButton(s_pad, SDL_CONTROLLER_BUTTON_A) ||
        SDL_GameControllerGetAxis(s_pad, SDL_CONTROLLER_AXIS_TRIGGERRIGHT) > 8000) in |= IN_THRUST;
    if (SDL_GameControllerGetButton(s_pad, SDL_CONTROLLER_BUTTON_B)) in |= IN_FIRE;
    if (SDL_GameControllerGetButton(s_pad, SDL_CONTROLLER_BUTTON_X)) in |= IN_BOMB;
    if (SDL_GameControllerGetButton(s_pad, SDL_CONTROLLER_BUTTON_Y) ||
        SDL_GameControllerGetAxis(s_pad, SDL_CONTROLLER_AXIS_TRIGGERLEFT) > 8000) in |= IN_SHIELD;
    if (SDL_GameControllerGetButton(s_pad, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER)) in |= IN_RECHARGE;
    return in;
}

static unsigned read_controls(void)
{
    const Uint8 *k = SDL_GetKeyboardState(NULL);
    static const unsigned bit[ACT_COUNT] = { IN_LEFT, IN_RIGHT, IN_THRUST, IN_FIRE, IN_BOMB, IN_SHIELD, IN_RECHARGE, 0 };
    unsigned in = 0;
    for (int i = 0; i < ACT_PAUSE; i++) if (k[g_prefs.key[i]]) in |= bit[i];
    return in | read_pad();
}

void app_fast_ticks(int n, unsigned (*input)(void))
{
    for (int i = 0; i < n; i++) game_tick(input ? input() : 0);
}

void app_event(const SDL_Event *e)
{
    if (e->type == SDL_CONTROLLERBUTTONDOWN) {   /* Start = pause / Return, d-pad navigates menus */
        SDL_Event k;
        memset(&k, 0, sizeof k);
        k.type = SDL_KEYDOWN;
        switch (e->cbutton.button) {
        case SDL_CONTROLLER_BUTTON_START:
            k.key.keysym.scancode = s_screen == SCR_PLAY ? g_prefs.key[ACT_PAUSE] : SDL_SCANCODE_RETURN;
            k.key.keysym.sym = s_screen == SCR_PLAY ? SDL_GetKeyFromScancode(g_prefs.key[ACT_PAUSE]) : SDLK_RETURN;
            break;
        case SDL_CONTROLLER_BUTTON_A:
            if (s_screen == SCR_PLAY) return;
            k.key.keysym.sym = SDLK_RETURN; break;
        case SDL_CONTROLLER_BUTTON_DPAD_UP: if (s_screen == SCR_PLAY) return; k.key.keysym.sym = SDLK_UP; break;
        case SDL_CONTROLLER_BUTTON_DPAD_DOWN: if (s_screen == SCR_PLAY) return; k.key.keysym.sym = SDLK_DOWN; break;
        default: return;
        }
        app_event(&k);
        return;
    }
    if (e->type != SDL_KEYDOWN || e->key.repeat) return;
    SDL_Scancode sc = e->key.keysym.scancode;
    SDL_Keycode  kc = e->key.keysym.sym;
    int enter = kc == SDLK_RETURN || kc == SDLK_KP_ENTER;

    if (kc == SDLK_m && s_screen != SCR_PREFS) {     /* sound toggle anywhere */
        static int off = 0;
        off = !off;
        sound_set_enabled(!off);
        if (off) for (int i = 0; i < SND_COUNT; i++) sound_stop(i);
        return;
    }
    switch (s_screen) {
    case SCR_ABOUT:
        if (enter || kc == SDLK_ESCAPE || kc == SDLK_SPACE) s_screen = SCR_CHOOSER;
        break;
    case SCR_CHOOSER:
        if (kc == SDLK_UP && s_sel > 0) { s_sel--; sound_play(SND_KEYSTRIKE); }
        else if (kc == SDLK_DOWN && s_sel < s_nlist - 1) { s_sel++; sound_play(SND_KEYSTRIKE); }
        else if (enter) start_galaxy(s_sel, 0);
        else if (kc == SDLK_p) { s_screen = SCR_PREFS; s_pref_sel = 0; s_pref_wait = 0; }
        else if (kc == SDLK_a) s_screen = SCR_ABOUT;
        break;
    case SCR_WARP:
        if (enter) s_warp_ms = 1e9;
        break;
    case SCR_PLAY:
        if (sc == g_prefs.key[ACT_PAUSE]) s_paused = !s_paused;
        else if (s_paused && enter) s_paused = 0;
        else if (kc == SDLK_q && s_paused) { s_screen = SCR_CHOOSER; sound_stop(SND_THRUSTER); sound_stop(SND_HUMM); }
        else if (s_paused && kc == SDLK_p) { s_screen = SCR_PREFS; s_pref_sel = 0; s_pref_wait = 0; }
        break;
    case SCR_GAMEOVER:
        if (enter) s_screen = SCR_CHOOSER;
        break;
    case SCR_PREFS:
        if (s_pref_wait) {
            g_prefs.key[s_pref_sel] = sc;
            s_pref_wait = 0;
            prefs_save();
        } else if (kc == SDLK_UP && s_pref_sel > 0) s_pref_sel--;
        else if (kc == SDLK_DOWN && s_pref_sel < ACT_COUNT + 3) s_pref_sel++;
        else if (enter) {
            if (s_pref_sel < ACT_COUNT) s_pref_wait = 1;
            else {
                int *t = s_pref_sel == ACT_COUNT ? &g_prefs.big_stars : s_pref_sel == ACT_COUNT + 1 ? &g_prefs.galaxies
                         : s_pref_sel == ACT_COUNT + 2 ? &g_prefs.exhaust : NULL;
                if (t) *t = !*t;
                else prefs_defaults();
                prefs_save();
            }
        } else if (kc == SDLK_ESCAPE) s_screen = g.game_over || !g.galaxy ? SCR_CHOOSER : (g.galaxy ? SCR_PLAY : SCR_CHOOSER);
        break;
    }
}

/* ---------------- screens ---------------- */

static void draw_box(float x, float y, float w, float h)
{
    gfx_fill_rect(x, y, w, h, 0.10f, 0.10f, 0.14f, 1);
    gfx_fill_rect(x, y, w, 2, 0.5f, 0.5f, 0.6f, 1);
    gfx_fill_rect(x, y + h - 2, w, 2, 0.5f, 0.5f, 0.6f, 1);
}

static void draw_chooser(int w, int h)
{
    gfx_begin_frame(w, h);
    spr_draw_px(spr_addr(0x6dd28u), (float)w * 0.75f, (float)h * 0.3f, 1.0f);
    text_center(w, 24, "`0OIDS.X  `6Galaxy Chooser", 0);
    float x0 = (float)(w / 2 - 300), y0 = 80;
    draw_box(x0 - 10, y0 - 10, 620, (float)(s_nlist * 20 + 50));
    text_draw(x0, y0, "`6Galaxy         Planetoids  High Score", 6);
    for (int i = 0; i < s_nlist; i++) {
        char line[96];
        HiScore *hs = score_for(s_list[i].file);
        snprintf(line, sizeof line, "%-16.16s %4d      %8ld", s_list[i].file, s_list[i].count, hs ? hs->score : 0L);
        float y = y0 + 24 + 20 * (float)i;
        if (i == s_sel) gfx_fill_rect(x0 - 4, y - 2, 600, 18, 0.2f, 0.3f, 0.6f, 1);
        text_draw(x0, y, line, i == s_sel ? 0 : 7);
    }
    float yb = y0 + 40 + 20 * (float)s_nlist;
    if (s_nlist) {
        char info[96];
        snprintf(info, sizeof info, "by %s", s_list[s_sel].author);
        text_center(w, yb, info, 6);
    }
    text_center(w, (float)h - 60, "`9Return`6 play   `9P`6 preferences   `9A`6 about   `9M`6 sound", 6);
    text_center(w, (float)h - 36, "Novoids is the easiest galaxy - start there.", 6);
}

static void draw_about(int w, int h)
{
    gfx_begin_frame(w, h);
    spr_draw_px(spr_addr(0x6dd28u), (float)w / 2, (float)h * 0.28f, 1.0f);
    text_center(w, (float)h * 0.48f, "`0OIDS.X 10.0.4", 0);
    text_center(w, (float)h * 0.48f + 24, "Copyright Xavagus Prime Software 2003", 6);
    text_center(w, (float)h * 0.48f + 64, "`9This copy of OIDS is unregistered.", 9);
    text_center(w, (float)h * 0.48f + 88, "Native port: unregistered rules apply.", 6);
    text_center(w, (float)h - 40, "Press Return", 0);
}

static void draw_prefs(int w, int h)
{
    gfx_begin_frame(w, h);
    text_center(w, 24, "Preferences", 0);
    float x0 = (float)(w / 2 - 300), y0 = 80;
    draw_box(x0 - 10, y0 - 10, 620, 20.0f * (ACT_COUNT + 4) + 30);
    for (int i = 0; i < ACT_COUNT + 4; i++) {
        char line[96];
        if (i < ACT_COUNT)
            snprintf(line, sizeof line, "%-24s %s", k_act_name[i],
                     (s_pref_wait && i == s_pref_sel) ? "press a key..." : SDL_GetScancodeName(g_prefs.key[i]));
        else if (i == ACT_COUNT) snprintf(line, sizeof line, "%-24s %s", "Draw big stars", g_prefs.big_stars ? "on" : "off");
        else if (i == ACT_COUNT + 1) snprintf(line, sizeof line, "%-24s %s", "Draw galaxies", g_prefs.galaxies ? "on" : "off");
        else if (i == ACT_COUNT + 2) snprintf(line, sizeof line, "%-24s %s", "Draw ship exhaust", g_prefs.exhaust ? "on" : "off");
        else snprintf(line, sizeof line, "%s", "Restore default settings");
        float y = y0 + 20 * (float)i;
        if (i == s_pref_sel) gfx_fill_rect(x0 - 4, y - 2, 600, 18, 0.2f, 0.3f, 0.6f, 1);
        text_draw(x0, y, line, i == s_pref_sel ? 0 : 7);
    }
    text_center(w, (float)h - 40, "`9Return`6 change   `9Esc`6 done", 6);
}

/* Warp screen (FUN_0002324c): cockpit frame (FUN_000239d4), stars rushing
 * past (FUN_00022fa8), instruments, galaxy and destination names. */
static float s_wx[32], s_wy[32], s_wz[32];
static uint32_t s_wrng = 12345;

static float wrand(void)
{
    s_wrng = s_wrng * 1103515245u + 12345u;
    return (float)((s_wrng >> 8) & 0xffff) / 65535.0f;
}

static void warp_star(int i)
{
    s_wx[i] = (wrand() - 0.5f) * 2.0f;
    s_wy[i] = (wrand() - 0.5f) * 2.0f;
    s_wz[i] = 0.3f + wrand() * 0.7f;
}

static void draw_warp(int w, int h, double dt)
{
    gfx_begin_frame(w, h);
    int vw = w / 2, vh = h / 2;
    float speed = (float)(0.0004 + s_warp_ms * 0.0000012) * (float)dt;
    for (int i = 0; i < 32; i++) {
        if (s_wz[i] <= 0.0f) warp_star(i);
        s_wz[i] -= speed;
        if (s_wz[i] <= 0.02f) { warp_star(i); continue; }
        float px = (float)vw + s_wx[i] / s_wz[i] * (float)vw * 0.5f;
        float py = (float)(vh - 0x40) + s_wy[i] / s_wz[i] * (float)vh * 0.5f;
        if (px < 0 || px > w || py < 0 || py > h) { warp_star(i); continue; }
        int big = s_wz[i] < 0.25f;
        float sz = big ? 4.0f : 2.0f;
        gfx_fill_rect(px, py, sz, sz, 1, 1, 1, 1);
    }
    spr_draw(spr_addr(0x70330u), 0, 0);
    for (int x = 0x80; x < vw - 0x80; x += 0x10) spr_draw(spr_addr(0x70260u), x, 0);
    spr_draw(spr_addr(0x702fcu), vw - 0x80, 0);
    spr_draw(spr_addr(0x702c8u), 0, vh - 0x87);
    for (int x = 0x80; x <= vw - 0x80; x += 0x10) spr_draw(spr_addr(0x7022cu), x, vh - 0x29);
    spr_draw(spr_addr(0x70294u), vw - 0x80, vh - 0x87);
    int f = (int)(s_warp_ms / 60.0);
    spr_draw(spr_at(0x6e858u, (f * 5) % 9), 7, vh - 0x32);
    spr_draw(spr_at(0x6e4b0u, f % 18), (vw - 0x40) >> 1, vh - 0x26);
    char a[64], b[64];
    snprintf(a, sizeof a, " GALAXY:  %s", s_galaxy.name);
    snprintf(b, sizeof b, "WARP TO:  %s", g.planetoid ? g.planetoid->name : "");
    text_draw(128, (float)((vh - 0x1b) * 2), a, 0);
    text_draw(128, (float)((vh - 0x1b + 9) * 2), b, 0);
}

int app_frame(double dt, int w, int h)
{
    g.view_w = (int16_t)(w / 2);
    g.view_h = (int16_t)(h / 2);
    switch (s_screen) {
    case SCR_ABOUT:   draw_about(w, h); break;
    case SCR_CHOOSER: draw_chooser(w, h); break;
    case SCR_PREFS:   draw_prefs(w, h); break;
    case SCR_WARP:
        s_warp_ms += dt;
        draw_warp(w, h, dt);
        if (s_warp_ms > 3000) { s_screen = SCR_PLAY; s_acc = 0; sound_play(SND_WARP2); }
        break;
    case SCR_PLAY:
    case SCR_GAMEOVER:
        if (s_screen == SCR_PLAY && !s_paused) {
            s_acc += dt;
            while (s_acc >= TICK_MS) {
                game_tick(read_controls());
                s_acc -= TICK_MS;
                if (g.planetoid_index != s_last_planetoid) {   /* cleared: warp to the next */
                    s_last_planetoid = g.planetoid_index;
                    s_screen = SCR_WARP;
                    s_warp_ms = 0;
                    sound_play(SND_WARP1);
                    break;
                }
            }
            if (g.game_over) s_screen = SCR_GAMEOVER;
        }
        if (s_screen == SCR_WARP) { draw_warp(w, h, 0); break; }
        game_render((float)(s_acc / TICK_MS), w, h);
        hud_draw_messages(w, s_paused);
        break;
    }
    return 1;
}

void app_debug_screen(const char *name)
{
    if (!strcmp(name, "chooser")) s_screen = SCR_CHOOSER;
    else if (!strcmp(name, "about")) s_screen = SCR_ABOUT;
    else if (!strcmp(name, "prefs")) s_screen = SCR_PREFS;
    else if (!strcmp(name, "warp")) {
        start_galaxy(s_sel, 0);
        for (int i = 0; i < 40; i++) { s_warp_ms += 50; draw_warp(1024, 768, 50); }
    }
}
