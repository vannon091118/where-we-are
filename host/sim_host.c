/* M3.2-Host: Fenster, 480×270-Renderpuffer, Auswahl per Klick.
   Daneben schreiben --assets/--map/--world/--hud die M4-Belege; die
   Simulation bleibt in beiden Pfaden beim Kern. */
#include "raylib.h"
#include "simcore.h"
#include "generated_content.h"
#include "assets_demo.h"
#include "demo.h"
#include "draw_dump.h"
#include "field_check.h"
#include "font.h"
#include "hud_demo.h"
#include "m32.h"
#include "m51_live.h"
#include "m52_live.h"
#include "longturn.h"
#include "m6_live.h"
#include "new_world.h"
#include "new_world_frames.h"
#include "playthrough.h"
#include "map_demo.h"
#include "save_check.h"
#include "selection.h"
#include "ux_inject.h"
#include "ux_keys.h"
#include "session.h"
#include "view.h"
#include "world.h"
#include "world_demo.h"

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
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

static bool ensure_dir(const char *path) { return DirectoryExists(path) || HOST_MKDIR(path) == 0; }

static bool is_m4_mode(const char *mode) {
    return mode && (strcmp(mode, "--assets") == 0
                    || strcmp(mode, "--map") == 0
                    || strcmp(mode, "--world") == 0
                    || strcmp(mode, "--world-live") == 0
                    || strcmp(mode, "--world-live-check") == 0
                    || strcmp(mode, "--m51-check") == 0
                    || strcmp(mode, "--m52-check") == 0
                    || strcmp(mode, "--m6-check") == 0
                    || strcmp(mode, "--save-check") == 0
                    || strcmp(mode, "--ux-keys") == 0
                    || strcmp(mode, "--ux-inject") == 0
                    || strcmp(mode, "--ux-flow") == 0
                    || strcmp(mode, "--playthrough") == 0
                    || strcmp(mode, "--longturn") == 0
                    || strcmp(mode, "--longturn-smoke") == 0
                    || strcmp(mode, "--longturn-bench") == 0
                    || strcmp(mode, "--dump-draw") == 0
                    || strcmp(mode, "--field-check") == 0
                    || strcmp(mode, "--hud") == 0
                    || strcmp(mode, "--new-world") == 0);
}

static int print_recipes(void) {
    printf("Rezepte: %zu\n", (size_t)HOST_RECIPE_COUNT);
    for (size_t i = 0; i < HOST_RECIPE_COUNT; ++i) {
        const host_recipe_def_t *r = &HOST_RECIPES[i];
        printf("%u %s site=%d tool=%d input=%d output=%d\n",
               (unsigned)r->id, r->content_id ? r->content_id : "-",
               (int)r->site_type, (int)r->tool, (int)r->input,
               (int)r->output);
    }
    printf("Zusatzmaterial: %zu\n", (size_t)HOST_RECIPE_INPUT_COUNT);
    for (size_t i = 0; i < HOST_RECIPE_INPUT_COUNT; ++i) {
        const host_recipe_input_def_t *input = &HOST_RECIPE_INPUTS[i];
        printf("%u resource=%d amount=%lld\n", (unsigned)input->recipe,
               (int)input->resource, (long long)input->amount);
    }
    return 0;
}

static int run_m4(const char *mode, int argc, char **argv) {
    if (!ensure_dir("docs") || !ensure_dir("docs/09-planning")
        || !ensure_dir(HOST_OUT)) {
        fprintf(stderr, "BLOCK: Ausgabeverzeichnis\n"); return 1;
    }
    if (strcmp(mode, "--assets") == 0) return host_run_asset_demo();
    if (strcmp(mode, "--map") == 0) return host_run_map_demo();
    if (strcmp(mode, "--world") == 0) return host_run_world_demo();
    if (strcmp(mode, "--world-live") == 0) return host_run_world_live();
    if (strcmp(mode, "--new-world") == 0) {
        int ziel = argc > 2 ? atoi(argv[2]) : 300;
        return host_run_new_world(ziel);
    }
    if (strcmp(mode, "--world-live-check") == 0) return host_run_world_live_check();
    if (strcmp(mode, "--dump-draw") == 0) return host_run_dump_draw();
    if (strcmp(mode, "--field-check") == 0) return host_run_field_check();
    if (strcmp(mode, "--m51-check") == 0) return host_run_m51_check();
    if (strcmp(mode, "--m52-check") == 0) return host_run_m52_check();
    if (strcmp(mode, "--m6-check") == 0) return host_run_m6_check();
    if (strcmp(mode, "--save-check") == 0) return host_run_save_check();
    if (strcmp(mode, "--ux-keys") == 0) return host_run_ux_keys();
    if (strcmp(mode, "--ux-inject") == 0) return host_run_ux_inject();
    if (strcmp(mode, "--ux-flow") == 0) return host_run_world_live_flow();
    if (strcmp(mode, "--playthrough") == 0) { host_playthrough_enable(); return host_run_world_live(); }
    if (strcmp(mode, "--longturn") == 0) return host_run_longturn();
    if (strcmp(mode, "--longturn-smoke") == 0) return host_run_longturn_smoke();
    if (strcmp(mode, "--longturn-bench") == 0) {
        int start = argc > 2 ? atoi(argv[2]) : 1000;
        int max = argc > 3 ? atoi(argv[3]) : 200000;
        return host_run_longturn_bench(start, max);
    }
    return host_run_hud_demo();
}

static int run_window(simcore_world_t *world, bool demo, const char *sequence) {
    SetConfigFlags(FLAG_VSYNC_HINT);
    InitWindow(HOST_WIDTH, HOST_HEIGHT, "Where We Are - M3.2");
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
        rc = host_run_sequence(sequence, target);
    } else if (demo) {
        rc = host_run_demo(world, target);
    } else {
        char hash[65];
        if (!host_hash_now(world, hash)) {
            rc = 1;
        } else {
            host_selection_t selection = { HOST_SELECT_NONE, 0 };
            host_click_trace_t click = { 0 };
            bool has_click = false;
            while (!WindowShouldClose()) {
                host_layout_t layout = host_layout_for(GetScreenWidth(),
                                                       GetScreenHeight());
                if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                    host_click(world, layout, GetMousePosition(), &selection,
                               &click);
                    has_click = true;
                }
                host_render_frame(target, world, 0, &selection, hash, hash,
                                  "M3.2 · Auswahl", layout,
                                  has_click ? &click : NULL, "M3.2");
            }
        }
    }
    UnloadRenderTexture(target);
    host_font_unload();
    CloseWindow();
    return rc;
}

int main(int argc, char **argv) {
    const char *mode = argc > 1 ? argv[1] : NULL;
    if (mode && strcmp(mode, "--recipes") == 0) return print_recipes();
    if (mode && strcmp(mode, "--new-world-frames") == 0) {
        return host_run_new_world_frames_cli(argc > 2 ? argv[2] : NULL);
    }
    if (is_m4_mode(mode)) return run_m4(mode, argc, argv);

    bool demo = mode && strcmp(mode, "--demo") == 0; const char *sequence = NULL;
    if (argc > 2 && strcmp(argv[1], "--sequence") == 0) {
        if (!host_sequence_requested(argv[2])) {
            fprintf(stderr, "BLOCK: Sequenz S1 oder S2 erwartet\n");
            return 1;
        }
        sequence = argv[2];
    }
    if (demo) {
        fprintf(stderr, "HINWEIS: Der M3.1-S0-Beleg ist archiviert. Nutze das "
                "interaktive Fenster, --sequence S1/S2 oder --world/--hud.\n");
        return 2;
    }
    if (!ensure_dir("docs") || !ensure_dir("docs/09-planning")
        || !ensure_dir(HOST_OUT)) {
        fprintf(stderr, "BLOCK: Ausgabeverzeichnis\n");
        return 1;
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
