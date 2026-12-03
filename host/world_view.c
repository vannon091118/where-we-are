/* P4-Weltbild. Die Karte kommt als materialisierte Kern-View; der Host backt
   sie chunkweise in Texturen und zeichnet Staetten, Streuung und Figuren nach
   Fusslinie. Kamera, Auswahl und Tageslicht sind Anzeigezustand. */
#include "world_view.h"
#include "field_geometry.h"
#include "world_chunks.h"
#include "world_entities.h"
#include "world_rooms_view.h"
#include "world_hud.h"
#include "view.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

bool host_world_view_init(host_world_view_t *view, const host_assets_t *assets) {
    if (!view || !assets) return false;
    memset(view, 0, sizeof(*view));
    view->assets = assets;
    host_clips_from_content(&view->clips);
    view->light_phase = 0.5f;
    view->target = LoadRenderTexture(HOST_VIEW_W, HOST_VIEW_H);
    if (view->target.texture.id == 0) return false;
    SetTextureFilter(view->target.texture, TEXTURE_FILTER_POINT);
    return true;
}

void host_world_view_unload(host_world_view_t *view) {
    if (!view) return;
    for (int y = 0; y < HOST_CHUNK_ROWS; ++y) {
        for (int x = 0; x < HOST_CHUNK_COLS; ++x) {
            if (view->chunk_ready[y][x]) {
                UnloadRenderTexture(view->chunks[y][x]);
            }
        }
    }
    if (view->target.texture.id != 0) UnloadRenderTexture(view->target);
    memset(view, 0, sizeof(*view));
}

void host_world_view_draw(host_world_view_t *view, simcore_world_t *world,
                          float elapsed_seconds) {
    if (!view || !world) return;
    simcore_field_view_t field = { 0 };
    if (simcore_get_field_terrain(world, &field) != SIMCORE_OK) return;
    view->roof_suppressed = 0;
    view->roofs_after_actors = true;
    view->agents_visible = 0;
    view->agents_drawn = 0;
    host_world_chunks_ensure(view, &field, world);

    BeginTextureMode(view->target);
    ClearBackground((Color){ 12, 18, 22, 255 });
    host_world_chunks_draw(view);
    host_world_chunks_draw_animated(view, &field, elapsed_seconds);
    /* Reihenfolge M5.3: Grundriss, Figuren, danach das Dach. */
    host_world_rooms_draw(view, world);

    static world_entity_t entities[WORLD_ENTITY_MAX];
    int count = world_entities_collect(view, world, entities,
                                       WORLD_ENTITY_MAX, elapsed_seconds);
    qsort(entities, (size_t)count, sizeof(entities[0]), world_entity_compare);

    float scale = view->camera.zoom;
    for (int i = 0; i < count; ++i) {
        if (!entities[i].shadow) continue;
        Vector2 at = host_camera_world_to_view(&view->camera,
                                               entities[i].foot_x,
                                               entities[i].foot_y);
        host_asset_draw_shadow_f(view->assets, entities[i].asset,
                                 entities[i].frame, floorf(at.x), floorf(at.y),
                                 scale);
    }
    for (int i = 0; i < count; ++i) {
        Vector2 at = host_camera_world_to_view(&view->camera,
                                               entities[i].foot_x,
                                               entities[i].foot_y);
        host_asset_draw_foot_f(view->assets, entities[i].asset,
                               entities[i].frame, floorf(at.x), floorf(at.y),
                               scale, WHITE);
    }
    host_world_rooms_draw_roofs(view, world);
    world_draw_selection(view, world);

    float phase = view->light_phase;
    if (phase < 0.0f) phase = 0.0f;
    if (phase > 1.0f) phase = 1.0f;
    float daylight = 0.5f - 0.5f * cosf(phase * 6.2831853f);
    int alpha = (int)((1.0f - daylight) * 120.0f);
    if (alpha > 0) {
        DrawRectangle(0, 0, HOST_VIEW_W, HOST_VIEW_H,
                      (Color){ 10, 16, 38, (unsigned char)alpha });
    }
    host_world_hud_draw(view, world);
    EndTextureMode();
}

void host_world_view_present(const host_world_view_t *view, host_layout_t layout) {
    if (!view) return;
    host_present(view->target, layout);
}

uint32_t host_world_view_pick(host_world_view_t *view, simcore_world_t *world,
                              Vector2 view_point) {
    view->selected_site = 0;
    Vector2 world_point = host_camera_view_to_world(&view->camera, view_point);
    int32_t col = host_field_col_at(world_point.x);
    int32_t row = host_field_row_at(world_point.y);
    uint32_t site = 0;
    if (simcore_get_site_at(world, col, row, &site) == SIMCORE_OK) {
        view->selected_site = site;
        return site;
    }
    return 0;
}

void host_world_view_input(host_world_view_t *view, host_layout_t layout) {
    if (!view) return;
    float wheel = host_input_wheel();
    if (wheel != 0.0f) {
        Vector2 virtual_mouse = { (float)HOST_VIEW_W * 0.5f,
                                  (float)HOST_VIEW_H * 0.5f };
        host_screen_to_virtual(host_input_mouse(), layout, &virtual_mouse);
        Vector2 anchor = host_camera_view_to_world(&view->camera, virtual_mouse);
        host_camera_zoom(&view->camera, wheel * 0.20f, anchor.x, anchor.y);
    }

    /* Pan in Weltpunkten: bei hohem Zoom bleibt die Bewegung gleich schnell. */
    float scale = host_camera_vpx_per_world(&view->camera);
    if (scale <= 0.0f) return;
    float step = (350.0f / scale) * host_input_frame_time();
    if (host_input_key_down(KEY_LEFT) || host_input_key_down(KEY_A)) host_camera_pan(&view->camera, -step, 0.0f);
    if (host_input_key_down(KEY_RIGHT) || host_input_key_down(KEY_D)) host_camera_pan(&view->camera, step, 0.0f);
    if (host_input_key_down(KEY_UP) || host_input_key_down(KEY_W)) host_camera_pan(&view->camera, 0.0f, -step);
    if (host_input_key_down(KEY_DOWN) || host_input_key_down(KEY_S)) host_camera_pan(&view->camera, 0.0f, step);
}
