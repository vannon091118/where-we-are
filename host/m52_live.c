/* M5.2/M5.3-Beleg: drei Raumtypen frei setzen, Kern-Trockenlauf,
   Command-Pfad, Kosten, Fehlerfall, Bildmatrix und Dach-Probe. */
#include "m52_live.h"
#include "world.h"
#include "world_demo.h"
#include "world_view.h"
#include "world_rooms_view.h"
#include "live_actions.h"
#include "live_build.h"
#include "m5_capture.h"
#include "assets.h"
#include "font.h"
#include "session.h"
#include "view.h"
#include "evidence_time.h"

#include <math.h>
#include <stdbool.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define M52_JSON "docs/09-planning/bilder/m5-live-build.json"
#define M52_PNG "docs/09-planning/bilder/m5-live-build-1920x1080.png"
#define M52_ROOF_PNG "docs/09-planning/bilder/m5-live-roof-50-1920x1080.png"
#define M52_CONTROL_PNG "docs/09-planning/bilder/m5-live-roof-control-480x270.png"

static const int M52_SIZES[3][2] = {
    { 480, 270 }, { 960, 540 }, { 1920, 1080 }
};
static const char *M52_BUILD_PATHS[3] = {
    "docs/09-planning/bilder/m5-live-build-480x270.png",
    "docs/09-planning/bilder/m5-live-build-960x540.png",
    "docs/09-planning/bilder/m5-live-build-1920x1080.png"
};
static const char *M52_ROOF_PATHS[3] = {
    "docs/09-planning/bilder/m5-live-roof-50-480x270.png",
    "docs/09-planning/bilder/m5-live-roof-50-960x540.png",
    "docs/09-planning/bilder/m5-live-roof-50-1920x1080.png"
};

typedef struct {
    uint32_t id;
    int32_t type;
    int32_t col;
    int32_t row;
    int32_t retry_status;
} built_room_t;

typedef struct {
    int64_t branch_before;
    int64_t branch_after;
    int64_t stone_before;
    int64_t stone_after;
} cost_view_t;

typedef struct {
    bool available;
    bool roof_ok;
    bool control_ok;
    bool different;
    bool roofs_after_actors;
    uint32_t suppressed;
    Vector2 world;
    int32_t roof_x;
    int32_t roof_y;
    int32_t actor_x;
    int32_t actor_y;
    Color roof_color;
    Color control_color;
    host_roof_evidence_t roof;
} roof_probe_t;

static Vector2 to_view(const host_camera_t *camera, int32_t col, int32_t row) {
    Vector2 world = { ((float)col + 0.5f) * FIELD_WORLD,
                      ((float)row + 0.5f) * FIELD_WORLD };
    return host_camera_world_to_view(camera, world.x, world.y);
}

static bool find_free(const simcore_world_t *world, int32_t type,
                      int32_t *out_col, int32_t *out_row) {
    simcore_field_view_t field = { 0 };
    if (simcore_get_field_terrain(world, &field) != SIMCORE_OK) return false;
    for (int radius = 1; radius < 16; ++radius) {
        for (int dy = -radius; dy <= radius; ++dy) {
            for (int dx = -radius; dx <= radius; ++dx) {
                if (abs(dx) != radius && abs(dy) != radius) continue;
                int32_t col = field.settlement_x + dx;
                int32_t row = field.settlement_y + dy;
                if (simcore_plan_room(world, type, col, row, NULL, NULL)
                    == SIMCORE_OK) {
                    *out_col = col;
                    *out_row = row;
                    return true;
                }
            }
        }
    }
    return false;
}

static void find_roofed_citizen(const simcore_world_t *world,
                                roof_probe_t *probe) {
    uint32_t count = 0;
    if (simcore_get_citizen_count(world, &count) != SIMCORE_OK) return;
    for (uint32_t i = 0; i < count; ++i) {
        simcore_agent_view_t agent = { 0 };
        if (simcore_get_agent(world, i, &agent) != SIMCORE_OK) continue;
        if (!host_world_rooms_roof_at(world, agent.col, agent.row)) continue;
        probe->available = true;
        probe->world.x = ((float)agent.col + 0.5f) * FIELD_WORLD;
        probe->world.y = ((float)agent.row + 1.0f) * FIELD_WORLD;
        return;
    }
}

static bool write_evidence(const char *start, const char *end,
                           const built_room_t *rooms, int count,
                           const cost_view_t *cost,
                           const roof_probe_t *probe) {
    FILE *f = fopen(M52_JSON, "wb");
    if (!f) return false;
    fprintf(f, "{\n");
    fprintf(f, "  \"slice\": \"M5.2+M5.3\",\n");
    fprintf(f, "  \"world\": \"128x80 Karte\",\n");
    fprintf(f, "  \"commands\": [\"BUILD_ROOM x3\"],\n");
    fprintf(f, "  \"rooms\": %d,\n", count);
    fprintf(f, "  \"startHash\": \"%s\",\n", start);
    fprintf(f, "  \"hash\": \"%s\",\n", end);
    fprintf(f, "  \"costs\": {\"branchBefore\": %lld, \"branchAfter\": %lld, "
            "\"stoneBefore\": %lld, \"stoneAfter\": %lld},\n",
            (long long)cost->branch_before, (long long)cost->branch_after,
            (long long)cost->stone_before, (long long)cost->stone_after);
    fprintf(f, "  \"built\": [\n");
    for (int i = 0; i < count; ++i) {
        fprintf(f, "    {\"id\": %u, \"type\": \"%s\", \"col\": %d, "
                "\"row\": %d, \"occupiedRetry\": %d}%s\n",
                rooms[i].id, host_live_room_label(rooms[i].type),
                rooms[i].col, rooms[i].row, rooms[i].retry_status,
                i + 1 == count ? "" : ",");
    }
    fprintf(f, "  ],\n");
    fprintf(f, "  \"roofOrder\": {\"order\": \"actors->roofs\", "
            "\"roofsAfterActors\": %s, \"suppressed\": %u, "
            "\"available\": %s, \"different\": %s, "
            "\"roofPoint\": [%d,%d], \"actorPoint\": [%d,%d], "
            "\"roofPixel\": [%d,%d,%d], \"actorPixel\": [%d,%d,%d]},\n",
            probe->roofs_after_actors ? "true" : "false",
            probe->suppressed, probe->available ? "true" : "false",
            probe->different ? "true" : "false",
            probe->roof_x, probe->roof_y, probe->actor_x, probe->actor_y,
            probe->roof_color.r, probe->roof_color.g, probe->roof_color.b,
            probe->control_color.r, probe->control_color.g,
            probe->control_color.b);
    host_roof_evidence_write(f, &probe->roof);
    fprintf(f, "  \"matrix\": [\n");
    for (int i = 0; i < 3; ++i) {
        fprintf(f, "    {\"width\": %d, \"height\": %d, \"path\": \"%s\"}%s\n",
                M52_SIZES[i][0], M52_SIZES[i][1], M52_BUILD_PATHS[i],
                i < 2 ? "," : "");
    }
    fprintf(f, "  ],\n  \"roofMatrix\": [\n");
    for (int i = 0; i < 3; ++i) {
        fprintf(f, "    {\"width\": %d, \"height\": %d, \"path\": \"%s\"}%s\n",
                M52_SIZES[i][0], M52_SIZES[i][1], M52_ROOF_PATHS[i],
                i < 2 ? "," : "");
    }
    fprintf(f, "  ],\n");
    fprintf(f, "  \"image\": \"%s\",\n", M52_PNG);
    fprintf(f, "  \"roofImage\": \"%s\",\n", M52_ROOF_PNG);
    fprintf(f, "  \"roofControl\": \"%s\"\n", M52_CONTROL_PNG);
    fprintf(f, "}\n");
    fclose(f);
    return true;
}

static bool render_images(simcore_world_t *world,
                          const host_live_actions_t *state,
                          roof_probe_t *probe) {
    SetConfigFlags(FLAG_VSYNC_HINT);
    InitWindow(1280, 720, "Where We Are - M5.2 Raum");
    if (!IsWindowReady()) return false;
    SetWindowMinSize(HOST_VIEW_W, HOST_VIEW_H);
    SetTargetFPS(60);
    if (!host_font_init()) {
        CloseWindow();
        return false;
    }
    static host_assets_t assets;
    if (!host_assets_load(&assets, "build/assets/atlas.bin",
                          "build/assets/atlas.png")) {
        host_font_unload();
        CloseWindow();
        return false;
    }
    host_world_view_t view;
    if (!host_world_view_init(&view, &assets)) {
        host_assets_unload(&assets);
        host_font_unload();
        CloseWindow();
        return false;
    }
    view.light_phase = 0.5f;
    view.hud = true;
    view.selected_site = 0;
    host_m5_reference_hash(view.m5_hash);
    bool ok = true;
    for (int i = 0; i < 3; ++i) {
        ok = ok && host_m5_capture(&view, world, state, M52_SIZES[i][0],
                                   M52_SIZES[i][1], HOST_CAMERA_100, 2064.0f,
                                   1296.0f, M52_BUILD_PATHS[i]);
    }
    host_live_actions_t roof_state = *state;
    roof_state.build_tool = false;
    roof_state.hover_valid = false;
    for (int i = 2; i >= 0; --i) {
        ok = ok && host_m5_capture(&view, world, &roof_state,
                                   M52_SIZES[i][0], M52_SIZES[i][1], 0.5f,
                                   2048.0f, 1280.0f, M52_ROOF_PATHS[i]);
    }
    ok = ok && host_world_rooms_roof_evidence(world, &view.camera, host_layout_for(480, 270), &probe->roof);
    probe->suppressed = view.roof_suppressed; probe->roofs_after_actors = view.roofs_after_actors;
    if (probe->available) {
        Vector2 roof_point = host_camera_world_to_view(
            &view.camera, probe->world.x, probe->world.y - 8.0f);
        probe->roof_x = (int32_t)roof_point.x; probe->roof_y = (int32_t)roof_point.y; probe->roof_ok = host_m5_sample(roof_point, &probe->roof_color);
    }
    ok = ok && host_m5_capture(&view, world, &roof_state, 480, 270,
                               HOST_CAMERA_100, 2064.0f, 1296.0f,
                               M52_CONTROL_PNG);
    if (ok && probe->available) {
        Vector2 actor_point = host_camera_world_to_view(
            &view.camera, probe->world.x, probe->world.y - 16.0f);
        probe->actor_x = (int32_t)actor_point.x; probe->actor_y = (int32_t)actor_point.y;
        probe->control_ok = host_m5_sample(actor_point, &probe->control_color);
    }
    probe->different = probe->roof_ok && probe->control_ok && (probe->roof_color.r != probe->control_color.r || probe->roof_color.g != probe->control_color.g || probe->roof_color.b != probe->control_color.b);
    host_world_view_unload(&view);
    host_assets_unload(&assets);
    host_font_unload();
    CloseWindow();
    return ok;
}

int host_run_m52_check(void) {
    simcore_world_t *world = host_build_world();
    if (!world) return 1;
    host_camera_t camera;
    host_camera_set(&camera, 2064.0f, 1296.0f, HOST_CAMERA_100);
    host_live_actions_t state;
    host_live_actions_init(&state);
    char start[65] = { 0 }, end[65] = { 0 };
    built_room_t built[3] = { { 0 } };
    cost_view_t cost = { 0 };
    roof_probe_t probe = { 0 };
    int count = 0;
    bool ok = host_hash_now(world, start);
    simcore_get_resource(world, SIMCORE_RES_BRANCH, &cost.branch_before);
    simcore_get_resource(world, SIMCORE_RES_STONE, &cost.stone_before);
    if (ok) {
        ok = host_live_actions_click(&state, world, &camera,
                                     (Vector2){ 117.0f, 250.0f })
             && state.build_tool;
    }
    for (int i = 0; ok && i < 3; ++i) {
        if (i > 0) {
            ok = host_live_actions_click(&state, world, &camera,
                                         (Vector2){ 196.0f, 250.0f });
        }
        int32_t col = 0, row = 0;
        if (!ok || !find_free(world, state.room_type, &col, &row)) {
            ok = false;
            break;
        }
        uint32_t before = 0;
        simcore_get_room_count(world, &before);
        ok = host_live_actions_click(&state, world, &camera,
                                     to_view(&camera, col, row));
        uint32_t after = 0;
        simcore_get_room_count(world, &after);
        if (!ok || after != before + 1) {
            fprintf(stderr, "BLOCK: Raum %s auf %d,%d (%s)\n",
                    host_live_room_label(state.room_type), col, row,
                    state.notice);
            ok = false;
            break;
        }
        simcore_room_view_t room = { 0 };
        if (simcore_get_room(world, after - 1, &room) != SIMCORE_OK) {
            ok = false;
            break;
        }
        built[count].id = room.id;
        built[count].type = room.type;
        built[count].col = room.col;
        built[count].row = room.row;
        built[count].retry_status = simcore_plan_room(
            world, room.type, room.col, room.row, NULL, NULL);
        ++count;
    }
    simcore_get_resource(world, SIMCORE_RES_BRANCH, &cost.branch_after);
    simcore_get_resource(world, SIMCORE_RES_STONE, &cost.stone_after);
    if (ok) ok = count == 3 && host_hash_now(world, end);
    if (ok) find_roofed_citizen(world, &probe);
    if (ok) ok = render_images(world, &state, &probe);
    if (ok) ok = write_evidence(start, end, built, count, &cost, &probe);
    if (ok) {
        printf("M5.2 PASS %d Raeume, Hash %s, Dach %s (%u unter Dach)\n",
               count, end, probe.different ? "getrennt" : "PRUEFEN",
               probe.suppressed);
    } else {
        fprintf(stderr, "BLOCK: M5.2 Raeume (%d gebaut, %s)\n",
                count, state.notice);
    }
    simcore_destroy(world);
    return ok ? 0 : 1;
}
