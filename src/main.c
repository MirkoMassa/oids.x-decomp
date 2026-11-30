/*
 * OIDS.X native port — entry point (macOS, Windows, Linux, browser).
 *
 * Usage: oids [path-to-OIDS.X-folder]
 * The folder must contain the original "OIDS.X.app" and "Galaxies" from the
 * user's own copy of OIDS.X 10.0.4. Nothing from it is bundled with the port.
 */
#include "app.h"
#include "bases.h"
#include "game.h"
#include "gfx.h"
#include "hud.h"
#include "mship.h"
#include "objects.h"
#include "orig.h"
#include "rsrc.h"
#include "sound.h"
#include "sprites.h"
#include "terrain.h"
#include "util.h"
#include "weapons.h"

#include <SDL.h>
#include <SDL_opengl.h>
#include <string.h>
#include <sys/stat.h>
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

static int is_dir(const char *p)
{
    struct stat st;
    return stat(p, &st) == 0 && (st.st_mode & S_IFDIR);
}

static int try_root(const char *root)
{
    char app[1300];
    snprintf(app, sizeof app, "%s/OIDS.X.app/Contents", root);
    if (!is_dir(app)) return 0;
    snprintf(g_contents_dir, sizeof g_contents_dir, "%s", app);
    snprintf(g_galaxies_dir, sizeof g_galaxies_dir, "%s/Galaxies", root);
    return 1;
}

static void find_data(int argc, char **argv)
{
    if (argc > 1 && try_root(argv[1])) return;
    const char *env = getenv("OIDS_DIR");
    if (env && try_root(env)) return;
    if (try_root("/data")) return;      /* browser build: user's files are mounted here */
    /* Walk up from the executable's folder by trimming path components
       (not "..": a missing folder such as an empty bundle's Resources
       would make every "../" lookup fail). */
    char *base = SDL_GetBasePath();
    if (base) {
        char p[1024];
        snprintf(p, sizeof p, "%s", base);
        SDL_free(base);
        for (int up = 0; up < 6; up++) {
            size_t n = strlen(p);
            while (n > 1 && (p[n - 1] == '/' || p[n - 1] == '\\')) p[--n] = 0;
            if (try_root(p)) return;
            char *cut = strrchr(p, '/');
            char *cut2 = strrchr(p, '\\');
            if (cut2 > cut) cut = cut2;
            if (!cut || cut == p) break;
            *cut = 0;
        }
    }
    if (try_root(".") || try_root("..")) return;
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "OIDS.X",
        "Cannot find the original OIDS.X folder.\n\n"
        "Put this program next to (or inside) the folder that contains\n"
        "OIDS.X.app and Galaxies, or run:  oids /path/to/OIDS.X", NULL);
    DIE("Cannot find the original OIDS.X folder.");
}

/* ---- test hooks (see README "Testing hooks") ---- */
static const char *s_script;
static int s_script_left;
static unsigned s_script_in;

static unsigned script_input(void)
{
    while (s_script_left <= 0 && s_script && *s_script) {
        while (*s_script == ' ') s_script++;
        char c = *s_script++;
        s_script_in = c == 'T' ? IN_THRUST : c == 'L' ? IN_LEFT : c == 'R' ? IN_RIGHT :
                      c == 'S' ? IN_SHIELD : c == 'F' ? IN_FIRE : c == 'B' ? IN_BOMB : 0;
        s_script_left = (int)strtol(s_script, (char **)&s_script, 10);
    }
    if (s_script_left > 0) { s_script_left--; return s_script_in; }
    return 0;
}

static void save_screenshot(const char *file, int w, int h)
{
    unsigned char *px = (unsigned char *)malloc((size_t)w * h * 3);
    glReadPixels(0, 0, w, h, GL_RGB, GL_UNSIGNED_BYTE, px);
    SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, w, h, 24, SDL_PIXELFORMAT_RGB24);
    for (int y = 0; y < h; y++)
        memcpy((unsigned char *)s->pixels + (size_t)y * s->pitch, px + (size_t)(h - 1 - y) * w * 3, (size_t)w * 3);
    SDL_SaveBMP(s, file);
    SDL_FreeSurface(s);
    free(px);
}

static void log_state(void)
{
    LOG("ship x=%d y=%d vx=%d vy=%d dir=%d landed=%d dead=%d fuel=%d shield=%d ships=%d", g.x, g.y, g.vx, g.vy,
        g.dir, g.landed, g.dead, g.fuel, g.shield, g.ships);
    int no = 0, ne = 0, nb = 0, types[12] = { 0 };
    for (int i = 0; i < NUM_OBJ; i++) if (g_obj[i].type >= 0) { no++; if (g_obj[i].type < 12) types[g_obj[i].type]++; }
    for (int i = 0; i < NUM_ESHOT; i++) ne += g_eshot[i].on;
    for (int i = 0; i < NUM_BASE_SLOTS; i++) nb += g_bases[i].type >= 0;
    LOG("ms present=%d state=%d x=%d y=%d clamp=%d docked=%d delivered=%d pl=%d over=%d", g_ms.present, g_ms.state,
        g_ms.x >> 8, g_ms.y >> 8, g_ms.clamp, g.docked, g.oids_delivered, g.planetoid_index, g.game_over);
    LOG("objects=%d [t0..t10: %d %d %d %d %d %d %d %d %d %d %d] eshots=%d bases=%d oids=%d score=%d%d%d%d%d%d%d%d",
        no, types[0], types[1], types[2], types[3], types[4], types[5], types[6], types[7], types[8], types[9],
        types[10], ne, nb, g.oids_carried, g.score[0], g.score[1], g.score[2], g.score[3], g.score[4], g.score[5],
        g.score[6], g.score[7]);
}

static SDL_Window *s_win;
static Uint64 s_last;
static int s_running = 1;
static const char *s_shot;
static int s_shot_ticks;

static void frame(void)
{
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_QUIT) s_running = 0;
        else if (!s_shot) app_event(&e);
    }
    Uint64 now = SDL_GetPerformanceCounter();
    double dt = (double)(now - s_last) * 1000.0 / (double)SDL_GetPerformanceFrequency();
    s_last = now;
    if (dt > 250) dt = 250;

    int w, h, dw, dh;
    SDL_GetWindowSize(s_win, &w, &h);
    SDL_GL_GetDrawableSize(s_win, &dw, &dh);
    gfx_set_drawable(dw, dh);
    if (s_shot && getenv("OIDS_SCREEN")) {   /* test mode: one front-end screen */
        app_debug_screen(getenv("OIDS_SCREEN"));
        app_frame(0, w, h);
        save_screenshot(s_shot, dw, dh);
        s_running = 0;
    } else if (s_shot) {     /* test mode: logic flat out, then one frame */
        g.view_w = (int16_t)(w / 2);
        g.view_h = (int16_t)(h / 2);
        while (g.tick < s_shot_ticks) game_tick(script_input());
        game_render(0, w, h);
        hud_draw_messages(w, 0);
        save_screenshot(s_shot, dw, dh);
        log_state();
        s_running = 0;
    } else if (!app_frame(dt, w, h)) {
        s_running = 0;
    }
    SDL_GL_SwapWindow(s_win);
#ifdef __EMSCRIPTEN__
    if (!s_running) emscripten_cancel_main_loop();
#endif
}

int main(int argc, char **argv)
{
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_TIMER | SDL_INIT_GAMECONTROLLER) != 0) DIE("SDL_Init: %s", SDL_GetError());
    find_data(argc, argv);

    char path[1500];
    snprintf(path, sizeof path, "%s/MacOS/OIDS.X", g_contents_dir);
    orig_load(path);
    snprintf(path, sizeof path, "%s/Resources/OIDS.X.rsrc", g_contents_dir);
    if (!rsrc_open(path)) DIE("Cannot read %s", path);

#ifndef __EMSCRIPTEN__
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
#endif
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    s_win = SDL_CreateWindow("OIDS.X", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 1024, 768,
                             SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
    if (!s_win) DIE("SDL_CreateWindow: %s", SDL_GetError());
    SDL_GLContext ctx = SDL_GL_CreateContext(s_win);
    if (!ctx) DIE("GL context: %s", SDL_GetError());
    SDL_GL_SetSwapInterval(1);
    gfx_init();

    snprintf(path, sizeof path, "%s/Resources/graphics", g_contents_dir);
    sprites_load(path);
    snprintf(path, sizeof path, "%s/MacOS/OIDS.LIB", g_contents_dir);
    terrain_init(path);
    bases_init();
    game_init_tables();
    weapons_init();
    objects_init();
    mship_init();
    hud_init();
    /* Test runs (screenshot mode) and OIDS_MUTE=1 never open an audio device. */
    s_shot = getenv("OIDS_SCREENSHOT");
    int muted = s_shot || (getenv("OIDS_MUTE") && atoi(getenv("OIDS_MUTE")));
    if (!muted) sound_init();

    int ww, wh;
    SDL_GetWindowSize(s_win, &ww, &wh);
    g.view_w = (int16_t)(ww / 2);
    g.view_h = (int16_t)(wh / 2);

    s_shot_ticks = getenv("OIDS_TICKS") ? atoi(getenv("OIDS_TICKS")) : 40;
    s_script = getenv("OIDS_SCRIPT");
    int start_g = 0, start_p = 0;
    if (getenv("OIDS_START")) sscanf(getenv("OIDS_START"), "%d,%d", &start_g, &start_p);
    app_init(start_g, start_p, s_shot != NULL || getenv("OIDS_START") != NULL);

    if (getenv("OIDS_SHIP")) {
        int sx = 0, sy = 0, sd = 0;
        sscanf(getenv("OIDS_SHIP"), "%d,%d,%d", &sx, &sy, &sd);
        g.x = (int16_t)sx; g.y = (int16_t)sy; g.fx = sx << 8; g.fy = sy << 8; g.dir = (int16_t)sd;
        g.vx = g.vy = 0;
        g.docked = 0; g.planetoid_start = 0; g_ms.present = 0;
    }
    if (getenv("OIDS_OPEN_JAILS")) debug_open_jails();
    if (getenv("OIDS_NO_JAILS"))
        for (int i = 0; i < NUM_BASE_SLOTS; i++)
            if (g_bases[i].type == 10 || g_bases[i].type == 11) g_bases[i].type = -1;
    if (getenv("OIDS_CARRY")) g.oids_carried = (int16_t)atoi(getenv("OIDS_CARRY"));

    s_last = SDL_GetPerformanceCounter();
#ifdef __EMSCRIPTEN__
    emscripten_set_main_loop(frame, 0, 1);
#else
    while (s_running) frame();
    sound_shutdown();
    SDL_GL_DeleteContext(ctx);
    SDL_DestroyWindow(s_win);
    SDL_Quit();
#endif
    return 0;
}
