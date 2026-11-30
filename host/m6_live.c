/* M6.2: zwanzig Agenten aus der Kern-View. Das Bild liegt im Build-Ordner,
   nicht in der Doku; der Host liest Position und Route nur. */
#include "m6_live.h"
#include "assets.h"
#include "font.h"
#include "m5_capture.h"
#include "view.h"
#include "world.h"
#include "world_view.h"

#include <stdbool.h>
#include <stdio.h>

static const float M6_ZOOMS[4] = { 0.2f, 0.45f, 1.0f, 4.5f };
static const char *M6_PATHS[4] = {
    "build/m6-agents-20.png", "build/m6-agents-45.png",
    "build/m6-agents-100.png", "build/m6-agents-450.png"
};

int host_run_m6_check(void) {
    simcore_world_t *world = host_build_world_m6();
    if (!world) return 1;
    uint32_t citizens = 0;
    bool ok = simcore_get_citizen_count(world, &citizens) == SIMCORE_OK
        && citizens == 20;
    SetConfigFlags(FLAG_VSYNC_HINT);
    InitWindow(1280, 720, "Where We Are - M6 Agenten");
    if (!IsWindowReady()) {
        simcore_destroy(world);
        return 1;
    }
    SetWindowMinSize(HOST_VIEW_W, HOST_VIEW_H);
    SetTargetFPS(60);
    if (!host_font_init()) {
        CloseWindow();
        simcore_destroy(world);
        return 1;
    }
    static host_assets_t assets;
    if (!host_assets_load(&assets, "build/assets/atlas.bin",
                          "build/assets/atlas.png")) {
        host_font_unload();
        CloseWindow();
        simcore_destroy(world);
        return 1;
    }
    host_world_view_t view;
    if (!host_world_view_init(&view, &assets)) {
        host_assets_unload(&assets);
        host_font_unload();
        CloseWindow();
        simcore_destroy(world);
        return 1;
    }
    host_camera_set(&view.camera, 2064.0f, 1296.0f, HOST_CAMERA_100);
    view.light_phase = 0.5f;
    view.hud = true;
    for (int i = 0; i < 4 && ok; ++i) {
        ok = host_m5_capture(&view, world, NULL, 1920, 1080, M6_ZOOMS[i],
                             2064.0f, 1296.0f, M6_PATHS[i]);
    }
    host_world_view_unload(&view);
    host_assets_unload(&assets);
    host_font_unload();
    CloseWindow();
    if (ok) printf("M6 PASS %u Agenten, LOD 20/45/100/450 %%\n", citizens);
    else fprintf(stderr, "BLOCK: M6 Agentenbeleg\n");
    simcore_destroy(world);
    return ok ? 0 : 1;
}
