/* M3-Host: Fenster, Renderpuffer und Hauptloop. Die UI liest nur Kern-Views;
   Eingabe, Demo und Zeichnen liegen in session.c, demo.c und ui.c. */
#include "raylib.h"
#include "simcore.h"
#include "generated_content.h"
#include "assets_demo.h"
#include "demo.h"
#include "map_demo.h"
#include "world_demo.h"
#include "hud_demo.h"
#include "session.h"
#include "view.h"
#include "world.h"

#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#ifdef _WIN32
#include <direct.h>
#define HOST_MKDIR(path) _mkdir(path)
#else
#define HOST_MKDIR(path) mkdir(path, 0777)
#endif

#define HOST_WIDTH 1280
#define HOST_HEIGHT 720
#define HOST_OUT "docs/09-planning/bilder"

static bool ensure_dir(const char *path) {
    if (DirectoryExists(path)) return true;
    return HOST_MKDIR(path) == 0;
}

int main(int argc, char **argv) {
    bool demo = argc > 1 && strcmp(argv[1], "--demo") == 0;
    if (!ensure_dir("docs") || !ensure_dir("docs/09-planning")
        || !ensure_dir(HOST_OUT)) {
        fprintf(stderr, "BLOCK: Ausgabeverzeichnis\n");
        return 1;
    }
    if (argc > 1 && strcmp(argv[1], "--assets") == 0) {
        return host_run_asset_demo();
    }
    if (argc > 1 && strcmp(argv[1], "--map") == 0) {
        return host_run_map_demo();
    }
    if (argc > 1 && strcmp(argv[1], "--world") == 0) {
        return host_run_world_demo();
    }
    if (argc > 1 && strcmp(argv[1], "--hud") == 0) {
        return host_run_hud_demo();
    }
    simcore_world_t *world = host_build_world();
    if (!world) return 1;

    SetConfigFlags(FLAG_VSYNC_HINT);
    InitWindow(HOST_WIDTH, HOST_HEIGHT, "Where We Are - M3 Host");
    if (!IsWindowReady()) {
        fprintf(stderr, "BLOCK: Fenster\n");
        simcore_destroy(world);
        return 1;
    }
    SetWindowMinSize(HOST_VIEW_W, HOST_VIEW_H);
    SetTargetFPS(60);
    RenderTexture2D target = LoadRenderTexture(HOST_VIEW_W, HOST_VIEW_H);
    if (target.texture.id == 0) {
        fprintf(stderr, "BLOCK: 480x270-Renderpuffer\n");
        CloseWindow();
        simcore_destroy(world);
        return 1;
    }
    SetTextureFilter(target.texture, TEXTURE_FILTER_POINT);

    if (demo) {
        int rc = host_run_demo(world, target,
                               host_layout_for(GetScreenWidth(), GetScreenHeight()));
        UnloadRenderTexture(target);
        CloseWindow();
        simcore_destroy(world);
        return rc;
    }

    int ticks_done = 0;
    uint32_t selected = 0;
    char start[65], current[65];
    char notice[64] = "P waehlen, Arbeit klicken";
    if (!host_hash_now(world, start)) {
        UnloadRenderTexture(target);
        CloseWindow();
        simcore_destroy(world);
        return 1;
    }
    snprintf(current, sizeof(current), "%s", start);
    while (!WindowShouldClose()) {
        host_layout_t layout = host_layout_for(GetScreenWidth(), GetScreenHeight());
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            if (host_handle_screen_click(world, &ticks_done, GetMousePosition(),
                                         layout, notice, sizeof(notice))) {
                host_hash_now(world, current);
            }
        }
        if (IsKeyPressed(KEY_SPACE)) {
            if (host_advance_ticks(world, &ticks_done, 1)) {
                snprintf(notice, sizeof(notice), "LEER +1 Tick");
                host_hash_now(world, current);
            }
        }
        if (IsKeyPressed(KEY_RIGHT)) {
            if (host_advance_ticks(world, &ticks_done, HOST_M3_STEP)) {
                snprintf(notice, sizeof(notice), "RECHTS +%d Ticks",
                         HOST_M3_STEP);
                host_hash_now(world, current);
            }
        }
        for (uint32_t id = 1; id <= 5; ++id) {
            if (IsKeyPressed(KEY_ONE + (int)id - 1)
                && host_select_citizen(world, id)) {
                snprintf(notice, sizeof(notice), "P%u gewaehlt", id);
            }
        }
        selected = host_selected_citizen(world);
        host_render_frame(target, world, ticks_done, selected, start, current,
                          notice, layout);
    }
    UnloadRenderTexture(target);
    CloseWindow();
    simcore_destroy(world);
    return 0;
}
