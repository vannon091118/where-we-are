/* M5.1-Beleg: Person 2 am Siedlungsanker waehlen, Arbeit oeffnen, zuerst
   eine ungueltige Site (Kernfehler sichtbar), dann Busch #4 anklicken.
   Zusaetzlich werden die Panels und die Bildmatrix vermessen. */
#include "m51_live.h"
#include "field_geometry.h"
#include "world.h"
#include "world_demo.h"
#include "world_view.h"
#include "live_actions.h"
#include "live_panels.h"
#include "m5_capture.h"
#include "assets.h"
#include "font.h"
#include "session.h"
#include "view.h"
#include "evidence_time.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define M51_JSON "docs/09-planning/bilder/m5-live-work.json"
#define M51_PNG "docs/09-planning/bilder/m5-live-work-1920x1080.png"
#define M51_PANEL_PNG "docs/09-planning/bilder/m5-live-panels-1920x1080.png"
#define M51_EVENT_PNG "docs/09-planning/bilder/m5-live-events-1920x1080.png"
#define M51_CITIZEN 2u
#define M51_SITE 4u
#define M51_INVALID_SITE 1u
#define M51_EVENT_TICKS 288

static const int M51_SIZES[3][2] = {
    { 480, 270 }, { 960, 540 }, { 1920, 1080 }
};
static const char *M51_WORK_PATHS[3] = {
    "docs/09-planning/bilder/m5-live-work-480x270.png",
    "docs/09-planning/bilder/m5-live-work-960x540.png",
    "docs/09-planning/bilder/m5-live-work-1920x1080.png"
};

typedef struct {
    bool assigned;
    uint32_t recipe_id;
    int32_t status;
    char notice[96];
    uint32_t event_count;
    int32_t event_tick;
    int32_t event_kind;
    int32_t event_region;
    uint32_t recipe_count;
} panel_probe_t;

static Vector2 to_view(const host_camera_t *camera, Vector2 world) {
    return host_camera_world_to_view(camera, world.x, world.y);
}

static Vector2 site_point(int32_t col, int32_t row) {
    Vector2 point = { ((float)col + 0.5f) * FIELD_WORLD,
                      ((float)row + 0.5f) * FIELD_WORLD };
    return point;
}

static bool citizen_workplace(const simcore_world_t *world, uint32_t id,
                              uint32_t *out) {
    uint32_t count = 0;
    if (simcore_get_citizen_count(world, &count) != SIMCORE_OK) return false;
    for (uint32_t i = 0; i < count; ++i) {
        simcore_citizen_view_t citizen = { 0 };
        if (simcore_get_citizen(world, i, &citizen) != SIMCORE_OK) continue;
        if (citizen.id == id) {
            if (out) *out = citizen.workplace;
            return true;
        }
    }
    return false;
}

static void probe_panels(panel_probe_t *probe) {
    memset(probe, 0, sizeof(*probe));
    simcore_world_t *world = host_build_world();
    if (!world) return;
    host_camera_t camera;
    host_camera_set(&camera, 2064.0f, 1296.0f, HOST_CAMERA_100);
    host_live_actions_t state;
    host_live_actions_init(&state);
    Vector2 foot = { 0, 0 };
    if (host_live_actions_citizen_point(world, M51_CITIZEN, &foot)) {
        host_live_actions_click(&state, world, &camera, to_view(&camera, foot));
    }
    if (simcore_tick(world, M51_EVENT_TICKS) != SIMCORE_OK) return;
    simcore_get_event_count(world, &probe->event_count);
    if (probe->event_count > 0) {
        simcore_event_view_t event = { 0 };
        if (simcore_get_event(world, 0, &event) == SIMCORE_OK) {
            probe->event_tick = (int32_t)event.tick;
            probe->event_kind = event.kind;
            probe->event_region = event.region;
        }
    }
    simcore_get_recipe_count(world, &probe->recipe_count);
    state.panel = 2;
    uint32_t count = 0;
    simcore_get_recipe_count(world, &count);
    for (uint32_t i = 0; i < count; ++i) {
        uint32_t id = 0;
        if (simcore_get_recipe_id(world, i, &id) != SIMCORE_OK) continue;
        state.recipe_index = (int32_t)i;
        probe->recipe_id = id;
        host_live_panels_activate(&state, world);
        probe->status = state.last_status;
        snprintf(probe->notice, sizeof(probe->notice), "%s", state.notice);
        if (probe->status == SIMCORE_OK) {
            probe->assigned = true;
            break;
        }
    }
    simcore_destroy(world);
}

static bool write_evidence(const char *start, const char *end,
                           uint32_t before, uint32_t after, bool assigned,
                           int32_t invalid_status, const char *invalid_notice,
                           bool invalid_hash_same, int32_t span_w, int32_t span_h,
                           const panel_probe_t *panels) {
    FILE *f = fopen(M51_JSON, "wb");
    if (!f) return false;
    fprintf(f, "{\n");
    fprintf(f, "  \"slice\": \"M5.1\",\n");
    fprintf(f, "  \"world\": \"128x80 Karte\",\n");
    fprintf(f, "  \"citizen\": %u,\n", M51_CITIZEN);
    fprintf(f, "  \"fromWorkplace\": %u,\n", before);
    fprintf(f, "  \"toWorkplace\": %u,\n", after);
    fprintf(f, "  \"site\": %u,\n", M51_SITE);
    fprintf(f, "  \"siteSpan\": {\"width\": %d, \"height\": %d},\n",
            span_w, span_h);
    fprintf(f, "  \"assigned\": %s,\n", assigned ? "true" : "false");
    fprintf(f, "  \"startHash\": \"%s\",\n", start);
    fprintf(f, "  \"hash\": \"%s\",\n", end);
    fprintf(f, "  \"invalidWork\": {\"site\": %u, \"status\": %d, "
            "\"notice\": \"%s\", \"hashUnchanged\": %s},\n",
            M51_INVALID_SITE, invalid_status, invalid_notice,
            invalid_hash_same ? "true" : "false");
    fprintf(f, "  \"panels\": {\"events\": %u, \"eventTick\": %d, "
            "\"eventKind\": %d, \"eventRegion\": %d, \"recipes\": %u, "
            "\"recipeId\": %u, \"assigned\": %s, \"status\": %d, "
            "\"notice\": \"%s\", \"image\": \"%s\", \"eventImage\": \"%s\"},\n",
            panels->event_count, panels->event_tick, panels->event_kind,
            panels->event_region, panels->recipe_count, panels->recipe_id,
            panels->assigned ? "true" : "false", panels->status,
            panels->notice, M51_PANEL_PNG, M51_EVENT_PNG);
    fprintf(f, "  \"clickPath\": [\"world.person.%u\", \"toolbar.work\", "
            "\"world.site.%u\"],\n", M51_CITIZEN, M51_SITE);
    fprintf(f, "  \"matrix\": [\n");
    for (int i = 0; i < 3; ++i) {
        fprintf(f, "    {\"width\": %d, \"height\": %d, \"path\": \"%s\"}%s\n",
                M51_SIZES[i][0], M51_SIZES[i][1], M51_WORK_PATHS[i],
                i < 2 ? "," : "");
    }
    fprintf(f, "  ],\n");
    fprintf(f, "  \"image\": \"%s\"\n", M51_PNG);
    fprintf(f, "}\n");
    fclose(f);
    return true;
}

static bool render_images(simcore_world_t *world,
                          const host_live_actions_t *state) {
    SetConfigFlags(FLAG_VSYNC_HINT);
    InitWindow(1280, 720, "Where We Are - M5.1 Arbeit");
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
    host_camera_set(&view.camera, 2064.0f, 1296.0f, HOST_CAMERA_100);
    view.light_phase = 0.5f;
    view.hud = true;
    view.selected_site = 0;
    host_m5_reference_hash(view.m5_hash);
    bool ok = true;
    for (int i = 0; i < 3; ++i) {
        ok = ok && host_m5_capture(&view, world, state, M51_SIZES[i][0],
                                   M51_SIZES[i][1], HOST_CAMERA_100, 2064.0f,
                                   1296.0f, M51_WORK_PATHS[i]);
    }
    host_live_actions_t panels = *state;
    panels.panel = 2;
    ok = ok && host_m5_capture(&view, world, &panels, 1920, 1080,
                                HOST_CAMERA_100, 2064.0f, 1296.0f,
                                M51_PANEL_PNG);
    panels.panel = 1;
    simcore_world_t *events = host_build_world();
    bool event_ok = events && simcore_tick(events, M51_EVENT_TICKS)
        == SIMCORE_OK;
    event_ok = event_ok && host_m5_capture(&view, events, &panels, 1920, 1080,
                                           HOST_CAMERA_100, 2064.0f, 1296.0f,
                                           M51_EVENT_PNG);
    ok = ok && event_ok;
    if (events) simcore_destroy(events);
    host_world_view_unload(&view);
    host_assets_unload(&assets);
    host_font_unload();
    CloseWindow();
    return ok;
}

int host_run_m51_check(void) {
    simcore_world_t *world = host_build_world();
    if (!world) return 1;
    host_camera_t camera;
    host_camera_set(&camera, 2064.0f, 1296.0f, HOST_CAMERA_100);
    host_live_actions_t state;
    host_live_actions_init(&state);
    char start[65] = { 0 }, end[65] = { 0 }, invalid_hash[65] = { 0 };
    uint32_t before = 0, after = 0;
    bool ok = host_hash_now(world, start);
    bool assigned = false;
    int32_t invalid_status = SIMCORE_OK;
    char invalid_notice[96] = { 0 };
    bool invalid_hash_same = false;
    int32_t span_w = 0, span_h = 0;
    panel_probe_t panels = { 0 };

    if (ok) ok = citizen_workplace(world, M51_CITIZEN, &before);
    Vector2 foot = { 0, 0 };
    if (ok) ok = host_live_actions_citizen_point(world, M51_CITIZEN, &foot);
    if (ok) {
        ok = host_live_actions_click(&state, world, &camera,
                                     to_view(&camera, foot))
             && state.selection.kind == HOST_SELECT_CITIZEN
             && state.selection.id == M51_CITIZEN;
    }
    if (ok) {
        ok = host_live_actions_click(&state, world, &camera,
                                     (Vector2){ 43.0f, 250.0f })
             && state.work_tool;
    }
    uint32_t type = 0;
    int32_t col = 0, row = 0;
    if (ok && simcore_get_site_info(world, M51_INVALID_SITE, &type, &col, &row)
              == SIMCORE_OK) {
        host_live_actions_click(&state, world, &camera,
                                to_view(&camera, site_point(col, row)));
        invalid_status = state.last_status;
        snprintf(invalid_notice, sizeof(invalid_notice), "%s", state.notice);
        host_hash_now(world, invalid_hash);
        invalid_hash_same = strcmp(start, invalid_hash) == 0;
    }
    if (ok) ok = simcore_get_site_info(world, M51_SITE, &type, &col, &row)
                 == SIMCORE_OK;
    if (ok) {
        ok = host_live_actions_click(&state, world, &camera,
                                     to_view(&camera, site_point(col, row)));
    }
    if (ok) ok = citizen_workplace(world, M51_CITIZEN, &after)
                 && after == M51_SITE;
    assigned = ok;
    if (ok) ok = host_hash_now(world, end);
    if (ok) ok = simcore_get_site_span(world, M51_SITE, &span_w, &span_h)
                 == SIMCORE_OK;
    if (ok) probe_panels(&panels);
    if (ok) ok = write_evidence(start, end, before, after, assigned,
                                invalid_status, invalid_notice,
                                invalid_hash_same, span_w, span_h, &panels);
    if (ok) ok = render_images(world, &state);
    if (ok) {
        printf("M5.1 PASS Person %u Arbeitsplatz %u -> %u Hash %s; "
               "Fehler %d '%s'; Panel-Rezept %u Status %d\n",
               M51_CITIZEN, before, after, end, invalid_status,
               invalid_notice, panels.recipe_id, panels.status);
    } else {
        fprintf(stderr,
                "BLOCK: M5.1 Auswahl/Arbeit (Person %u, vor %u, nach %u, "
                "Meldung: %s)\n", M51_CITIZEN, before, after, state.notice);
    }
    simcore_destroy(world);
    return ok ? 0 : 1;
}
