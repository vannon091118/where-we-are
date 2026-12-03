/* Darstellungsschicht als Attrappe: der Headless-Bau braucht kein Fenster.

   Was hier steht, zeichnet nichts und behauptet nichts. Jeder Fensteraufruf
   meldet sich als BLOCK und liefert den Rueckfall, der den Host sauber
   beendet; die Pruefpfade des Kerns (--dump-draw) erreichen keinen davon. */
#include "raylib.h"

#include <stdio.h>
#include <sys/stat.h>

#include "assets_demo.h"
#include "font.h"
#include "hud_demo.h"
#include "m32.h"
#include "m51_live.h"
#include "m52_live.h"
#include "m6_live.h"
#include "map_demo.h"
#include "save_check.h"
#include "selection.h"
#include "session.h"
#include "view.h"
#include "world.h"
#include "world_demo.h"

static void headless_block(const char *what) {
    fprintf(stderr, "BLOCK: Headless-Bau ohne Darstellung (%s)\n", what);
}

/* Verzeichnispruefung ist keine Darstellung: sie liest nur das Dateisystem. */
bool DirectoryExists(const char *path) {
    struct stat info;
    return stat(path, &info) == 0 && S_ISDIR(info.st_mode);
}

void SetConfigFlags(unsigned int flags) { (void)flags; }

void InitWindow(int width, int height, const char *title) {
    (void)width;
    (void)height;
    (void)title;
    headless_block("InitWindow");
}

bool IsWindowReady(void) { return false; }

void CloseWindow(void) {}

void SetWindowMinSize(int width, int height) {
    (void)width;
    (void)height;
}

void SetTargetFPS(int fps) { (void)fps; }

RenderTexture2D LoadRenderTexture(int width, int height) {
    RenderTexture2D empty = { 0u, { 0u, 0, 0, 0, 0 }, { 0u, 0, 0, 0, 0 } };
    (void)width;
    (void)height;
    return empty;
}

void DrawTexturePro(Texture2D texture, Rectangle source, Rectangle dest,
                    Vector2 origin, float rotation, Color tint) {
    (void)texture;
    (void)source;
    (void)dest;
    (void)origin;
    (void)rotation;
    (void)tint;
    headless_block("DrawTexturePro");
}

void SetTextureFilter(Texture2D texture, int filter) {
    (void)texture;
    (void)filter;
}

bool WindowShouldClose(void) { return true; }

int GetScreenWidth(void) { return 0; }

int GetScreenHeight(void) { return 0; }

bool IsMouseButtonPressed(int button) {
    (void)button;
    return false;
}

Vector2 GetMousePosition(void) {
    Vector2 none = { 0.0f, 0.0f };
    return none;
}

void UnloadRenderTexture(RenderTexture2D target) { (void)target; }

/* Die M4-Belegpfade schreiben Bilder. Ohne Darstellung gibt es keine Bilder,
   also melden sie sich als Blockade statt halbe Belege zu erzeugen. */
int host_run_asset_demo(void) { headless_block("--assets"); return 1; }
int host_run_map_demo(void) { headless_block("--map"); return 1; }
int host_run_world_demo(void) { headless_block("--world"); return 1; }
int host_run_world_live(void) { headless_block("--world-live"); return 1; }
int host_run_world_live_flow(void) { headless_block("--ux-flow"); return 1; }
void host_playthrough_enable(void) { headless_block("--playthrough"); }
int host_run_longturn(void) { headless_block("--longturn"); return 1; }
int host_run_longturn_smoke(void) { headless_block("--longturn-smoke"); return 1; }
int host_run_longturn_bench(int start_ticks, int max_ticks) {
    (void)start_ticks; (void)max_ticks;
    headless_block("--longturn-bench"); return 1;
}
int host_run_world_live_check(void) { headless_block("--world-live-check"); return 1; }
int host_run_hud_demo(void) { headless_block("--hud"); return 1; }
int host_run_m51_check(void) { headless_block("--m51-check"); return 1; }
int host_run_m52_check(void) { headless_block("--m52-check"); return 1; }
int host_run_m6_check(void) { headless_block("--m6-check"); return 1; }
int host_run_save_check(void) { headless_block("--save-check"); return 1; }
int host_run_ux_keys(void) { headless_block("--ux-keys"); return 1; }
int host_run_ux_inject(void) { headless_block("--ux-inject"); return 1; }

/* Fensterzweig-Funktionen, die sim_host.c referenziert, im headless Bau aber
   nie erreicht werden (--dump-draw kehrt vor jeder Kontexterzeugung zurueck).
   Sie liefern nur Rueckfaelle, damit der Link gelingt. */

bool host_font_init(void) { return true; }

void host_font_unload(void) {}

bool host_hash_now(simcore_world_t *world, char out[65]) {
    (void)world;
    if (!out) return false;
    out[0] = 0;
    return true;
}

host_layout_t host_layout_for(int screen_w, int screen_h) {
    (void)screen_w;
    (void)screen_h;
    return (host_layout_t){ 0, 0, 1, 0, 0, HOST_VIEW_W, HOST_VIEW_H };
}

void host_render_frame(RenderTexture2D target, simcore_world_t *world,
                       int ticks_done, const host_selection_t *selection,
                       const char *start, const char *current,
                       const char *notice, host_layout_t layout,
                       const host_click_trace_t *click,
                       const char *sequence) {
    (void)target;
    (void)world;
    (void)ticks_done;
    (void)selection;
    (void)start;
    (void)current;
    (void)notice;
    (void)layout;
    (void)click;
    (void)sequence;
}

bool host_click(simcore_world_t *world, host_layout_t layout,
                Vector2 screen_point, host_selection_t *selection,
                host_click_trace_t *trace) {
    (void)world;
    (void)layout;
    (void)screen_point;
    (void)selection;
    (void)trace;
    return false;
}

int host_run_sequence(const char *sequence, RenderTexture2D target) {
    (void)sequence;
    (void)target;
    return 1;
}

/* Sequenzen sind Belege aus dem Fensterlauf: ohne Fenster gibt es sie nicht. */
bool host_sequence_requested(const char *sequence) {
    (void)sequence;
    return false;
}

/* Ohne Fenster gibt es keine Sitzungswelt: Exit 1 statt halb gebautem Darstellungszweig. */
simcore_world_t *host_build_world_m32(void) {
    headless_block("host_build_world_m32");
    return NULL;
}
