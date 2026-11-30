/* Darstellungsschicht als Attrappe: der Headless-Bau braucht kein Fenster.

   Was hier steht, zeichnet nichts und behauptet nichts. Jeder Fensteraufruf
   meldet sich als BLOCK und liefert den Rueckfall, der den Host sauber
   beendet; die Pruefpfade des Kerns (--dump-draw) erreichen keinen davon. */
#include "raylib.h"

#include <stdio.h>
#include <sys/stat.h>

#include "assets_demo.h"
#include "hud_demo.h"
#include "m51_live.h"
#include "m52_live.h"
#include "m32.h"
#include "m6_live.h"
#include "map_demo.h"
#include "save_check.h"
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
int host_run_world_live_check(void) { headless_block("--world-live-check"); return 1; }
int host_run_hud_demo(void) { headless_block("--hud"); return 1; }
int host_run_m51_check(void) { headless_block("--m51-check"); return 1; }
int host_run_m52_check(void) { headless_block("--m52-check"); return 1; }
int host_run_m6_check(void) { headless_block("--m6-check"); return 1; }
int host_run_save_check(void) { headless_block("--save-check"); return 1; }

/* Sequenzen sind Belege aus dem Fensterlauf: ohne Fenster gibt es sie nicht. */
bool host_sequence_requested(const char *sequence) {
    (void)sequence;
    return false;
}

/* Ohne Fenster gibt es keine Sitzungswelt: der Host beendet sich mit Exit 1,
   statt in einen halb gebauten Darstellungszweig zu laufen. */
simcore_world_t *host_build_world_m32(void) {
    headless_block("host_build_world_m32");
    return NULL;
}
