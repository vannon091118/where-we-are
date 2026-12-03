/* M5-Live-Darstellung: Toolbar, Auswahlrahmen und Inspektor. Die Entscheidungen
   liegen in live_actions/live_build; hier wird nur gezeichnet. */
#include "live_draw.h"
#include "live_build.h"
#include "ui_inspector.h"
#include "font.h"
#include "field_geometry.h"

#include <math.h>
#include <stdio.h>

#define TOOLBAR_Y 238.0f
#define BUTTON_W 70.0f
#define BUTTON_H 22.0f

void host_live_actions_draw(const host_world_view_t *view,
                            const simcore_world_t *world,
                            const host_live_actions_t *state) {
    if (!view || !state || !host_font_ready()) return;
    host_live_build_draw(view, state);
    DrawRectangle(0, (int)TOOLBAR_Y, HOST_VIEW_W, 32,
                  (Color){ 8, 10, 14, 225 });
    Rectangle work = { 8.0f, 242.0f, BUTTON_W, BUTTON_H };
    Rectangle build = { 82.0f, 242.0f, BUTTON_W, BUTTON_H };
    Rectangle type = { 156.0f, 242.0f, 80.0f, BUTTON_H };
    DrawRectangleRec(work, state->work_tool
        ? (Color){ 70, 58, 30, 255 } : (Color){ 24, 30, 38, 255 });
    DrawRectangleLinesEx(work, 1, state->work_tool
        ? (Color){ 232, 196, 108, 255 } : (Color){ 86, 94, 104, 255 });
    host_font_draw("Arbeit", work.x + 5, work.y + 5, 8,
                   state->work_tool ? (Color){ 232, 196, 108, 255 }
                                    : (Color){ 210, 214, 220, 255 });
    DrawRectangleRec(build, state->build_tool
        ? (Color){ 70, 58, 30, 255 } : (Color){ 20, 24, 30, 255 });
    DrawRectangleLinesEx(build, 1, state->build_tool
        ? (Color){ 232, 196, 108, 255 } : (Color){ 70, 76, 84, 255 });
    host_font_draw("Bauen", build.x + 5, build.y + 5, 8,
                   state->build_tool ? (Color){ 232, 196, 108, 255 }
                                     : (Color){ 108, 114, 122, 255 });
    DrawRectangleRec(type, state->build_tool
        ? (Color){ 34, 42, 50, 255 } : (Color){ 20, 24, 30, 255 });
    DrawRectangleLinesEx(type, 1, state->build_tool
        ? (Color){ 120, 128, 138, 255 } : (Color){ 70, 76, 84, 255 });
    host_font_draw(host_live_room_label(state->room_type), type.x + 5,
                   type.y + 5, 8,
                   state->build_tool ? (Color){ 210, 214, 220, 255 }
                                     : (Color){ 108, 114, 122, 255 });

    const char *label = "keine Wahl";
    if (state->selection.kind == HOST_SELECT_CITIZEN) label = "Person";
    else if (state->selection.kind == HOST_SELECT_SITE) label = "Site";
    else if (state->selection.kind == HOST_SELECT_ROOM) label = "Raum";
    char line[128];
    if (state->build_tool) {
        snprintf(line, sizeof(line), "Bau: %s", host_live_room_label(state->room_type));
    } else if (state->selection.kind == HOST_SELECT_NONE) {
        snprintf(line, sizeof(line), "%s", label);
    } else {
        snprintf(line, sizeof(line), "%s %u", label, state->selection.id);
    }
    host_font_draw(line, 242, 244, 8, (Color){ 180, 188, 198, 255 });
    if (state->notice[0]) {
        host_font_draw(state->notice, 242, 255, 8,
                       state->notice_ok ? (Color){ 142, 196, 126, 255 }
                                        : (Color){ 226, 132, 112, 255 });
    }
    if (state->selection.kind == HOST_SELECT_CITIZEN) {
        Vector2 foot = { 0, 0 };
        if (host_live_actions_citizen_point(world, state->selection.id, &foot)) {
            Vector2 at = host_camera_world_to_view(&view->camera, foot.x, foot.y);
            DrawRectangleLines((int)floorf(at.x) - 8, (int)floorf(at.y) - 28,
                               17, 32, (Color){ 232, 196, 108, 255 });
        }
    } else if (state->selection.kind == HOST_SELECT_ROOM) {
        uint32_t count = 0;
        simcore_get_room_count(world, &count);
        for (uint32_t i = 0; i < count; ++i) {
            simcore_room_view_t room = { 0 };
            if (simcore_get_room(world, i, &room) != SIMCORE_OK) continue;
            if (room.id != state->selection.id) continue;
            Vector2 a = host_camera_world_to_view(
                &view->camera, (float)room.col * FIELD_WORLD,
                (float)room.row * FIELD_WORLD);
            float w = (float)room.width * FIELD_WORLD * view->camera.zoom;
            float h = (float)room.height * FIELD_WORLD * view->camera.zoom;
            DrawRectangleLines((int)floorf(a.x) - 1, (int)floorf(a.y) - 1,
                               (int)ceilf(w) + 2, (int)ceilf(h) + 2,
                               (Color){ 232, 196, 108, 255 });
            break;
        }
    }
    if (state->selection.kind != HOST_SELECT_NONE) {
        host_ui_draw_inspector(world, &state->selection);
    }
}
