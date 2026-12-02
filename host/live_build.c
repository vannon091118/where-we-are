/* M5.2: freie Platzierung auf dem Feld unter dem Cursor. Der Ghost und die
   Kosten kommen aus simcore_plan_room; gebaut wird nur per Kern-Command. */
#include "live_build.h"
#include "font.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#define FIELD_WORLD 32.0f

const char *host_live_room_label(int32_t type) {
    switch (type) {
    case SIMCORE_ROOM_HOUSE: return "Haus";
    case SIMCORE_ROOM_FIELD: return "Feld";
    case SIMCORE_ROOM_WORKSHOP: return "Werkstatt";
    case SIMCORE_ROOM_STORAGE: return "Lager";
    case SIMCORE_ROOM_ROAD: return "Weg";
    default: return "Raum";
    }
}

static const char *room_error(simcore_result_t status) {
    switch (status) {
    case SIMCORE_OK: return "baubar";
    case SIMCORE_ERR_INSUFFICIENT_RESOURCE: return "Material fehlt";
    case SIMCORE_ERR_ROOM_BLOCKED: return "Feld belegt";
    case SIMCORE_ERR_ROOM_LIMIT: return "Raumgrenze erreicht";
    case SIMCORE_ERR_SITE_NOT_FOUND: return "kein Lager";
    default: return "Bau abgelehnt";
    }
}

static uint32_t next_room_id(const simcore_world_t *world) {
    uint32_t count = 0, highest = 0;
    simcore_get_room_count(world, &count);
    for (uint32_t i = 0; i < count; ++i) {
        simcore_room_view_t room = { 0 };
        if (simcore_get_room(world, i, &room) != SIMCORE_OK) continue;
        if (room.id > highest) highest = room.id;
    }
    return highest + 1u;
}

static void set_notice(host_live_actions_t *state, bool ok,
                       const char *text) {
    snprintf(state->notice, sizeof(state->notice), "%s", text);
    state->notice_ok = ok;
}

void host_live_build_toggle(host_live_actions_t *state) {
    if (!state) return;
    if (state->build_tool) {
        state->build_tool = false;
        state->hover_col = -1;
        state->hover_row = -1;
        state->hover_valid = false;
        set_notice(state, true, "Bauen abgelegt");
        return;
    }
    state->work_tool = false;
    state->build_tool = true;
    state->hover_col = -1;
    state->hover_row = -1;
    state->hover_valid = false;
    state->plan_status = SIMCORE_ERR_INVALID_ARG;
    snprintf(state->notice, sizeof(state->notice),
             "BAUEN: %s · Feld anklicken", host_live_room_label(state->room_type));
    state->notice_ok = true;
}

void host_live_build_cycle(host_live_actions_t *state) {
    if (!state) return;
    if (!state->build_tool) {
        set_notice(state, false, "Erst Bauen waehlen");
        return;
    }
    state->room_type = (state->room_type + 1) % SIMCORE_ROOM_TYPE_COUNT;
    state->hover_col = -1;
    state->hover_row = -1;
    state->hover_valid = false;
    state->plan_status = SIMCORE_ERR_INVALID_ARG;
    snprintf(state->notice, sizeof(state->notice),
             "BAUEN: %s · Feld anklicken", host_live_room_label(state->room_type));
    state->notice_ok = true;
}

void host_live_build_hover(host_live_actions_t *state,
                           const simcore_world_t *world,
                           const host_camera_t *camera, Vector2 view_point) {
    if (!state || !world || !camera) return;
    state->hover_valid = false;
    state->plan_status = SIMCORE_ERR_INVALID_ARG;
    if (!state->build_tool) return;
    Vector2 point = host_camera_view_to_world(camera, view_point);
    int32_t col = (int32_t)floorf(point.x / FIELD_WORLD);
    int32_t row = (int32_t)floorf(point.y / FIELD_WORLD);
    state->hover_col = col;
    state->hover_row = row;
    if (col < 0 || row < 0 || col >= SIMCORE_REGION_FIELD_COLS
        || row >= SIMCORE_REGION_FIELD_ROWS) {
        state->plan_status = SIMCORE_ERR_ROOM_BLOCKED;
        snprintf(state->plan_reason, sizeof(state->plan_reason), "ausserhalb");
        return;
    }
    int32_t branch = 0, stone = 0;
    simcore_result_t plan = simcore_plan_room(
        world, state->room_type, col, row, &branch, &stone);
    state->plan_status = plan;
    state->plan_branch = branch;
    state->plan_stone = stone;
    state->hover_valid = plan == SIMCORE_OK;
    snprintf(state->plan_reason, sizeof(state->plan_reason), "%s",
             room_error(plan));
}

bool host_live_build_click(host_live_actions_t *state,
                           simcore_world_t *world,
                           const host_camera_t *camera, Vector2 view_point) {
    if (!state || !world || !camera) return false;
    host_live_build_hover(state, world, camera, view_point);
    if (!state->hover_valid) {
        set_notice(state, false, state->plan_reason);
        return true;
    }
    int32_t branch = 0, stone = 0;
    simcore_result_t plan = simcore_plan_room(
        world, state->room_type, state->hover_col, state->hover_row,
        &branch, &stone);
    if (plan != SIMCORE_OK) {
        set_notice(state, false, room_error(plan));
        return true;
    }
    uint32_t room_id = next_room_id(world);
    simcore_command_t_payload build = {
        SIMCORE_CMD_BUILD_ROOM, room_id, state->room_type,
        state->hover_col, state->hover_row
    };
    simcore_result_t status = simcore_dispatch(world, &build);
    state->last_status = status;
    if (status != SIMCORE_OK) {
        set_notice(state, false, room_error(status));
        return true;
    }
    state->selection.kind = HOST_SELECT_ROOM;
    state->selection.id = room_id;
    snprintf(state->notice, sizeof(state->notice),
             "%s #%u gebaut · %d Ast", host_live_room_label(state->room_type),
             room_id, branch);
    state->notice_ok = true;
    state->hover_valid = false;
    state->plan_status = SIMCORE_ERR_ROOM_BLOCKED;
    return true;
}

void host_live_build_draw(const host_world_view_t *view,
                          const host_live_actions_t *state) {
    if (!view || !state || !state->build_tool || !host_font_ready()) return;
    if (state->hover_col < 0 || state->hover_row < 0) return;

    /* Die Größe ist eine Kern-View, keine zweite Footprint-Tabelle im Host. */
    simcore_room_type_view_t room_type = { 0 };
    if (simcore_get_room_type(state->room_type, &room_type) != SIMCORE_OK
        || room_type.width <= 0 || room_type.height <= 0) {
        return;
    }

    Vector2 at = host_camera_world_to_view(
        &view->camera, (float)state->hover_col * FIELD_WORLD,
        (float)state->hover_row * FIELD_WORLD);
    float pixels_per_world = host_camera_vpx_per_world(&view->camera);
    float width = (float)room_type.width * FIELD_WORLD * pixels_per_world;
    float height = (float)room_type.height * FIELD_WORLD * pixels_per_world;
    Rectangle footprint = { floorf(at.x), floorf(at.y), width, height };
    bool valid = state->plan_status == SIMCORE_OK && state->hover_valid;
    bool blocked = state->plan_status == SIMCORE_ERR_ROOM_BLOCKED;
    Color color = valid ? (Color){ 120, 200, 130, 255 }
                        : (Color){ 220, 110, 100, 255 };

    DrawRectangleRec(footprint, (Color){ color.r, color.g, color.b, 38 });
    DrawRectangleLinesEx(footprint, 1.0f, color);

    const host_asset_t *scaffold = host_asset_find(view->assets, "raum-geruest");
    const host_asset_t *occupied = host_asset_find(view->assets, "raum-belegt");
    for (int32_t y = 0; y < room_type.height; ++y) {
        for (int32_t x = 0; x < room_type.width; ++x) {
            bool edge = x == 0 || y == 0
                || x == room_type.width - 1 || y == room_type.height - 1;
            const host_asset_t *overlay = NULL;
            Color tint = WHITE;
            if (blocked) {
                overlay = occupied;
                tint = (Color){ 255, 255, 255, 170 };
            } else if (valid && edge) {
                overlay = scaffold;
                tint = (Color){ 255, 255, 255, 190 };
            }
            if (!overlay) continue;
            Vector2 cell = host_camera_world_to_view(
                &view->camera,
                (float)(state->hover_col + x) * FIELD_WORLD,
                (float)(state->hover_row + y) * FIELD_WORLD);
            host_asset_draw_f(view->assets, overlay, 0,
                              floorf(cell.x), floorf(cell.y),
                              view->camera.zoom, tint);
        }
    }

    char label[112];
    snprintf(label, sizeof(label), "%s %dx%d · %d Ast · %d Stein",
             host_live_room_label(state->room_type),
             room_type.width, room_type.height,
             state->plan_branch, state->plan_stone);
    host_font_draw(label, footprint.x + 2.0f, footprint.y + 2.0f, 8, color);
}
