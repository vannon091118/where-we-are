/* P5-Beleg: dieselbe Welt im 480x270-Puffer, HUD danach im Bildschirmraum.
   Die zwei Fenster zeigen 2x und 4x; der Hash bleibt unveraendert. */
#include "hud_demo.h"
#include "evidence_time.h"
#include "hud.h"
#include "world_view.h"
#include "assets.h"
#include "session.h"
#include "view.h"
#include "world.h"

#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define HUD_OUT "docs/09-planning/bilder"
#define HUD_JSON HUD_OUT "/raylib-p5-hud.json"

static bool capture(host_world_view_t *view, simcore_world_t *world,
                    host_layout_t layout, const char *path) {
    for (int frame = 0; frame < 3; ++frame) {
        host_world_view_draw(view, world, HOST_EVIDENCE_SECONDS);
        BeginDrawing();
        ClearBackground(BLACK);
        host_world_view_present(view, layout);
        host_hud_draw(world, view->selected_site, view->camera.zoom, layout);
        EndDrawing();
    }
    bool ok = host_export_png(path);
    printf("P5 %s %dx%d scale=%d\n", ok ? path : "BLOCK",
           layout.screen_w, layout.screen_h, layout.scale);
    return ok;
}

static bool write_evidence(const char *before, const char *after,
                           uint32_t selected) {
    FILE *f = fopen(HUD_JSON, "wb");
    if (!f) return false;
    fprintf(f, "{\n");
    fprintf(f, "  \"slice\": \"P5\",\n");
    fprintf(f, "  \"seed\": 20261128,\n");
    fprintf(f, "  \"canvas\": \"480x270\",\n");
    fprintf(f, "  \"windows\": [\"1280x720\", \"1920x1080\"],\n");
    fprintf(f, "  \"scales\": [2, 4],\n");
    fprintf(f, "  \"clock\": %.2f,\n", (double)HOST_EVIDENCE_SECONDS);
    fprintf(f, "  \"pngs\": [\"%s/raylib-p5-hud-2x.png\", "
               "\"%s/raylib-p5-hud-4x.png\"],\n", HUD_OUT, HUD_OUT);
    fprintf(f, "  \"strings\": \"content/strings.json\",\n");
    fprintf(f, "  \"font\": \"Raylib-Grundschrift, Umlaute als Grundbuchstabe "
               "mit zwei Punkten\",\n");
    fprintf(f, "  \"selectedSite\": %u,\n", selected);
    fprintf(f, "  \"hashBefore\": \"%s\",\n", before);
    fprintf(f, "  \"hashAfter\": \"%s\",\n", after);
    fprintf(f, "  \"sameHash\": %s,\n",
            before && after && strcmp(before, after) == 0 ? "true" : "false");
    fprintf(f, "  \"devShell\": \"M3-Hash/Tick bleibt eigene Ansicht\"\n");
    fprintf(f, "}\n");
    fclose(f);
    return true;
}

int host_run_hud_demo(void) {
    simcore_world_t *world = host_build_world();
    if (!world) return 1;
    /* Rahmenlos, damit 1920x1080 auch als Clientflaeche ankommt: sonst zieht
       die Titelleiste 9 Pixel ab und 4x faellt auf 3x zurueck. */
    SetConfigFlags(FLAG_VSYNC_HINT | FLAG_WINDOW_UNDECORATED);
    InitWindow(1280, 720, "Where We Are - P5 HUD");
    if (!IsWindowReady()) {
        simcore_destroy(world);
        return 1;
    }
    SetTargetFPS(60);

    static host_assets_t assets;
    if (!host_assets_load(&assets, "build/assets/atlas.bin",
                          "build/assets/atlas.png")) {
        CloseWindow();
        simcore_destroy(world);
        return 1;
    }
    host_world_view_t view;
    if (!host_world_view_init(&view, &assets)) {
        host_assets_unload(&assets);
        CloseWindow();
        simcore_destroy(world);
        return 1;
    }
    host_camera_set(&view.camera, 2064.0f, 1296.0f, HOST_CAMERA_100);
    Vector2 click = host_camera_world_to_view(&view.camera, 2000.0f, 1248.0f);
    uint32_t selected = host_world_view_pick(&view, world, click);

    char before[65], after[65];
    if (!host_hash_now(world, before)) selected = 0;
    bool ok = selected == 1;
    host_layout_t layout = host_layout_for(1280, 720);
    if (!capture(&view, world, layout, HUD_OUT "/raylib-p5-hud-2x.png")) ok = false;

    SetWindowSize(1920, 1080);
    layout = host_layout_for(GetScreenWidth(), GetScreenHeight());
    if (!capture(&view, world, layout, HUD_OUT "/raylib-p5-hud-4x.png")) ok = false;

    if (!host_hash_now(world, after)) ok = false;
    if (strcmp(before, after) != 0) ok = false;
    if (!write_evidence(before, after, selected)) ok = false;
    printf("P5 selected=%u hashBefore=%s hashAfter=%s same=%s\n", selected,
           before, after, strcmp(before, after) == 0 ? "true" : "false");

    host_world_view_unload(&view);
    host_assets_unload(&assets);
    CloseWindow();
    simcore_destroy(world);
    return ok ? 0 : 1;
}
