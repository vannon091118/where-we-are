/* M3.2-Host: Fenster, 480×270-Renderpuffer, Auswahl per Klick.
   Die Simulation bleibt beim Startstand; nur die Auswahl ist Anzeigezustand. */
#include "raylib.h"
#include "simcore.h"
#include "actions.h"
#include "generated_content.h"
#include "assets_demo.h"
#include "demo.h"
#include "font.h"
#include "map_demo.h"
#include "m32.h"
#include "m33.h"
#include "m34.h"
#include "hud_demo.h"
#include "selection.h"
#include "world_demo.h"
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

static int run_window(simcore_world_t *world, bool demo, const char *sequence) {
    SetConfigFlags(FLAG_VSYNC_HINT);
    InitWindow(HOST_WIDTH, HOST_HEIGHT, "Where We Are - M3.4");
    if (!IsWindowReady() || !host_font_init()) {
        fprintf(stderr, "BLOCK: Fenster oder Pixel-Operator-Schrift\n");
        if (IsWindowReady()) CloseWindow();
        return 1;
    }
    SetWindowMinSize(HOST_VIEW_W, HOST_VIEW_H);
    SetTargetFPS(60);
    RenderTexture2D target = LoadRenderTexture(HOST_VIEW_W, HOST_VIEW_H);
    if (target.texture.id == 0) {
        fprintf(stderr, "BLOCK: 480x270-Renderpuffer\n");
        host_font_unload();
        CloseWindow();
        return 1;
    }
    SetTextureFilter(target.texture, TEXTURE_FILTER_POINT);

    int rc = 0;
    if (sequence) {
        rc = host_m34_sequence_requested(sequence)
            ? host_run_m34_sequence(target)
            : host_m33_sequence_requested(sequence)
                ? host_run_m33_sequence(target)
                : host_run_sequence(sequence, target);
    } else if (demo) {
        rc = host_run_demo(world, target);
    } else {
        char hash[65];
        if (!host_hash_now(world, hash)) {
            rc = 1;
        } else {
            host_action_state_t actions;
            host_action_init(&actions);
            host_click_trace_t click = { 0 };
            bool has_click = false;
            while (!WindowShouldClose()) {
                host_layout_t layout = host_layout_for(GetScreenWidth(),
                                                       GetScreenHeight());
                if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                    host_action_click(world, layout, GetMousePosition(),
                                      &actions, &click);
                    has_click = true;
                }
                host_render_frame_mode(target, world, 0, &actions.selection,
                                       hash, hash, actions.notice, layout,
                                       has_click ? &click : NULL, "M3.3",
                                       &actions, HOST_UI_M3_3);
            }
        }
    }
    UnloadRenderTexture(target);
    host_font_unload();
    CloseWindow();
    return rc;
}

int main(int argc, char **argv) {
    bool demo = argc > 1 && strcmp(argv[1], "--demo") == 0;
    const char *sequence = NULL;
    if (argc > 2 && strcmp(argv[1], "--sequence") == 0) {
        if (!host_sequence_requested(argv[2])
            && !host_m33_sequence_requested(argv[2])
            && !host_m34_sequence_requested(argv[2])) {
            fprintf(stderr, "BLOCK: Sequenz S1, S2, S3 oder S4 erwartet\n");
            return 1;
        }
        sequence = argv[2];
    }
    if (demo) {
        fprintf(stderr,
                "HINWEIS: Der M3.1-S0-Beleg ist archiviert. Nutze das "
                "interaktive Fenster oder --sequence S1/S2/S3/S4.\n");
        return 2;
    }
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
    simcore_world_t *world = NULL;
    if (!sequence) {
        world = host_build_world_m32();
        if (!world) return 1;
    }
    int rc = run_window(world, demo, sequence);
    if (world) simcore_destroy(world);
    return rc;
}
