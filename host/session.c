/* Gemeinsamer Eingabe-, Hash- und Zeichenpfad fuer Hauptloop und Demo. */
#include "raylib.h"
#include "simcore.h"
#include "generated_content.h"
#include "session.h"
#include "view.h"

#include <stdbool.h>
#include <stdio.h>
#include <string.h>

static void hash_hex(const uint8_t hash[32], char out[65]) {
    for (int i = 0; i < 32; ++i) snprintf(out + i * 2, 3, "%02x", hash[i]);
    out[64] = 0;
}

bool host_hash_now(simcore_world_t *world, char out[65]) {
    uint8_t raw[32];
    if (simcore_get_hash(world, raw) != SIMCORE_OK) return false;
    hash_hex(raw, out);
    return true;
}

bool host_advance_ticks(simcore_world_t *world, int *ticks_done, int count) {
    for (int i = 0; i < count; ++i) {
        if (simcore_tick(world, 1) != SIMCORE_OK) return false;
        (*ticks_done)++;
    }
    return true;
}

bool host_select_citizen(simcore_world_t *world, uint32_t citizen) {
    simcore_command_t_payload select = { SIMCORE_CMD_SELECT, citizen, 0, 0, 0 };
    return simcore_dispatch(world, &select) == SIMCORE_OK;
}

uint32_t host_selected_citizen(const simcore_world_t *world) {
    uint32_t selected = 0;
    simcore_get_selected_citizen(world, &selected);
    return selected;
}

static simcore_result_t assign_work(simcore_world_t *world, uint32_t citizen,
                                    uint32_t site) {
    simcore_command_t_payload work = {
        SIMCORE_CMD_ASSIGN_WORK, citizen, site, 0, 0
    };
    return simcore_dispatch(world, &work);
}

static const char *result_text(simcore_result_t result) {
    switch (result) {
    case SIMCORE_ERR_NO_WORKPLACE: return "kein Arbeitsplatz";
    case SIMCORE_ERR_CITIZEN_NOT_FOUND: return "Person fehlt";
    case SIMCORE_ERR_SITE_NOT_FOUND: return "Staette fehlt";
    case SIMCORE_ERR_INVALID_ARG: return "ungueltig";
    default: return "Fehler";
    }
}

static bool handle_virtual_click(simcore_world_t *world, int *ticks_done,
                                 Vector2 point, char *notice,
                                 size_t notice_cap) {
    if (host_hit_step1(point)) {
        bool ok = host_advance_ticks(world, ticks_done, 1);
        snprintf(notice, notice_cap, ok ? "+1 Tick" : "Kern: Tick fehlgeschlagen");
        return ok;
    }
    if (host_hit_step12(point)) {
        bool ok = host_advance_ticks(world, ticks_done, HOST_M3_STEP);
        if (ok) {
            snprintf(notice, notice_cap, "+%d Ticks", HOST_M3_STEP);
        } else {
            snprintf(notice, notice_cap, "Kern: Tick fehlgeschlagen");
        }
        return ok;
    }
    if (host_hit_clear_work(point)) {
        uint32_t citizen = host_selected_citizen(world);
        if (citizen == 0) {
            snprintf(notice, notice_cap, "erst P waehlen");
            return false;
        }
        simcore_result_t result = assign_work(world, citizen, 0);
        if (result == SIMCORE_OK) {
            snprintf(notice, notice_cap, "P%u ohne Arbeit", citizen);
            return true;
        }
        snprintf(notice, notice_cap, "Kern: %s", result_text(result));
        return false;
    }
    uint32_t site = 0;
    if (host_hit_work(point, &site)) {
        uint32_t citizen = host_selected_citizen(world);
        if (citizen == 0) {
            snprintf(notice, notice_cap, "erst P waehlen");
            return false;
        }
        simcore_result_t result = assign_work(world, citizen, site);
        if (result == SIMCORE_OK) {
            snprintf(notice, notice_cap, "P%u -> #%u", citizen, site);
            return true;
        }
        snprintf(notice, notice_cap, "Kern: %s", result_text(result));
        return false;
    }
    uint32_t citizen = 0;
    if (host_hit_citizen(point, &citizen)) {
        if (host_select_citizen(world, citizen)) {
            snprintf(notice, notice_cap, "P%u gewaehlt", citizen);
            return true;
        }
        snprintf(notice, notice_cap, "P%u nicht gefunden", citizen);
    }
    return false;
}

bool host_handle_screen_click(simcore_world_t *world, int *ticks_done,
                              Vector2 screen, host_layout_t layout,
                              char *notice, size_t notice_cap) {
    Vector2 point = { 0 };
    if (!host_screen_to_virtual(screen, layout, &point)) return false;
    return handle_virtual_click(world, ticks_done, point, notice, notice_cap);
}

bool host_click_virtual(simcore_world_t *world, int *ticks_done,
                        host_layout_t layout, Vector2 point,
                        host_click_record_t *record, char *notice,
                        size_t notice_cap) {
    Vector2 screen = {
        (float)layout.x + point.x * (float)layout.scale
            + (float)layout.scale / 2.0f,
        (float)layout.y + point.y * (float)layout.scale
            + (float)layout.scale / 2.0f
    };
    if (record) {
        record->virtual_x = point.x;
        record->virtual_y = point.y;
        record->screen_x = screen.x;
        record->screen_y = screen.y;
    }
    return host_handle_screen_click(world, ticks_done, screen, layout,
                                    notice, notice_cap);
}

void host_render_frame(RenderTexture2D target, simcore_world_t *world,
                       int ticks_done, uint32_t selected, const char *start,
                       const char *current, const char *notice,
                       host_layout_t layout) {
    BeginTextureMode(target);
    host_draw_scene(world, ticks_done, selected, start, current, notice, layout);
    EndTextureMode();
    BeginDrawing();
    host_present(target, layout);
    EndDrawing();
}

bool host_capture(RenderTexture2D target, simcore_world_t *world,
                  int ticks_done, uint32_t selected, const char *start,
                  const char *current, const char *notice,
                  host_layout_t layout, const char *path) {
    for (int frame = 0; frame < 3; ++frame) {
        host_render_frame(target, world, ticks_done, selected, start, current,
                          notice, layout);
    }
    return host_export_png(path);
}
