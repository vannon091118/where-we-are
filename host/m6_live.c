/* M6.5: zwanzig Agenten aus der Kern-View. Vier LOD-Bilder und ihre Zaehler
   liegen als Beleg in der Doku; der Host liest Position und Route nur. */
#include "m6_live.h"
#include "field_geometry.h"
#include "assets.h"
#include "font.h"
#include "m5_capture.h"
#include "session.h"
#include "view.h"
#include "world.h"
#include "world_view.h"

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

static const float M6_ZOOMS[4] = { 0.2f, 0.45f, 1.0f, 4.5f };
static const char *M6_NAMES[4] = {
    "m6-agents-20.png", "m6-agents-45.png",
    "m6-agents-100.png", "m6-agents-450.png"
};

typedef struct {
    uint32_t visible;
    uint32_t drawn;
    int32_t stride;
} m6_lod_t;

static bool write_evidence(const char *json_path, char paths[4][512],
                           uint32_t citizens, const char *hash,
                           const m6_lod_t lod[4]) {
    FILE *file = fopen(json_path, "wb");
    if (!file) return false;
    fprintf(file, "{\n  \"slice\": \"M6.5\",\n");
    fprintf(file, "  \"citizenCount\": %u,\n  \"hash\": \"%s\",\n",
            citizens, hash);
    fprintf(file, "  \"lod\": [\n");
    for (int i = 0; i < 4; ++i) {
        fprintf(file, "    {\"zoom\": %.2f, \"path\": \"%s\", "
                "\"visible\": %u, \"drawn\": %u, \"stride\": %d}%s\n",
                M6_ZOOMS[i], paths[i], lod[i].visible, lod[i].drawn,
                lod[i].stride, i < 3 ? "," : "");
    }
    fprintf(file, "  ]\n}\n");
    fclose(file);
    return true;
}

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
    const char *out = getenv("M6_OUT_DIR");
    if (!out || !*out) out = "docs/09-planning/bilder";
    char paths[4][512];
    char json_path[512];
    for (int i = 0; i < 4; ++i) {
        snprintf(paths[i], sizeof(paths[i]), "%s/%s", out, M6_NAMES[i]);
    }
    snprintf(json_path, sizeof(json_path), "%s/m6-live.json", out);
    simcore_agent_view_t focus = { 0 };
    float focus_x = 2064.0f;
    float focus_y = 1296.0f;
    if (simcore_get_agent(world, 0, &focus) == SIMCORE_OK) {
        focus_x = ((float)focus.col + 0.5f) * FIELD_WORLD;
        focus_y = ((float)focus.row + 1.0f) * FIELD_WORLD;
    }
    m6_lod_t lod[4] = { 0 };
    for (int i = 0; i < 4 && ok; ++i) {
        float center_x = i == 3 ? focus_x : 2064.0f;
        float center_y = i == 3 ? focus_y : 1296.0f;
        ok = host_m5_capture(&view, world, NULL, 1920, 1080, M6_ZOOMS[i],
                             center_x, center_y, paths[i]);
        lod[i].visible = view.agents_visible;
        lod[i].drawn = view.agents_drawn;
        lod[i].stride = view.agent_lod_stride;
    }
    char hash[65] = { 0 };
    ok = ok && host_hash_now(world, hash)
        && write_evidence(json_path, paths, citizens, hash, lod);
    host_world_view_unload(&view);
    host_assets_unload(&assets);
    host_font_unload();
    CloseWindow();
    if (ok) printf("M6 PASS %u Agenten, LOD 20/45/100/450 %%\n", citizens);
    else fprintf(stderr, "BLOCK: M6 Agentenbeleg\n");
    simcore_destroy(world);
    return ok ? 0 : 1;
}
