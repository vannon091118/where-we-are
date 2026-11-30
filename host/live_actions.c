/* M5.1: Person waehlen, Arbeits-Site anklicken, ASSIGN_WORK senden.
   Der Host entscheidet nichts; Auswahl und Meldung sind Anzeigezustand. */
#include "live_actions.h"
#include "live_build.h"
#include "world_rooms_view.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#define FIELD_WORLD 32.0f
#define TOOLBAR_Y 238.0f
#define BUTTON_W 70.0f
#define BUTTON_H 22.0f

static bool inside(Rectangle r, Vector2 p) {
    return p.x >= r.x && p.x < r.x + r.width
        && p.y >= r.y && p.y < r.y + r.height;
}

static void set_notice(host_live_actions_t *state, bool ok,
                       const char *text) {
    snprintf(state->notice, sizeof(state->notice), "%s", text);
    state->notice_ok = ok;
}

static bool citizen_at(const simcore_world_t *world,
                       const host_camera_t *camera, Vector2 view_point,
                       uint32_t *id) {
    if (!camera) return false;
    uint32_t count = 0;
    if (simcore_get_citizen_count(world, &count) != SIMCORE_OK) return false;
    for (uint32_t i = 0; i < count && i < 5u; ++i) {
        simcore_citizen_view_t citizen = { 0 };
        if (simcore_get_citizen(world, i, &citizen) != SIMCORE_OK) continue;
        Vector2 foot = { 0, 0 };
        if (!host_live_actions_citizen_point(world, citizen.id, &foot)) {
            continue;
        }
        Vector2 point = host_camera_world_to_view(camera, foot.x, foot.y);
        float dx = fabsf(view_point.x - point.x);
        float dy = view_point.y - point.y;
        if (dx <= 11.0f && dy >= -28.0f && dy <= 3.0f) {
            if (id) *id = citizen.id;
            return true;
        }
    }
    return false;
}

bool host_live_actions_citizen_point(const simcore_world_t *world,
                                     uint32_t id, Vector2 *out) {
    if (!world || !out) return false;
    simcore_field_view_t field = { 0 };
    if (simcore_get_field_terrain(world, &field) != SIMCORE_OK) return false;
    uint32_t count = 0;
    if (simcore_get_citizen_count(world, &count) != SIMCORE_OK) return false;
    for (uint32_t i = 0; i < count; ++i) {
        simcore_citizen_view_t citizen = { 0 };
        if (simcore_get_citizen(world, i, &citizen) != SIMCORE_OK) continue;
        if (citizen.id != id) continue;
        int32_t col = field.settlement_x;
        int32_t row = field.settlement_y;
        if (citizen.workplace != 0) {
            uint32_t type = 0;
            int32_t sx = 0, sy = 0;
            if (simcore_get_site_info(world, citizen.workplace, &type,
                                      &sx, &sy) == SIMCORE_OK) {
                col = sx;
                row = sy;
            }
        }
        out->x = ((float)col + 0.5f) * FIELD_WORLD;
        out->y = ((float)row + 1.0f) * FIELD_WORLD;
        return true;
    }
    return false;
}

void host_live_actions_init(host_live_actions_t *state) {
    if (!state) return;
    memset(state, 0, sizeof(*state));
    state->selection.kind = HOST_SELECT_NONE;
}

void host_live_actions_cancel(host_live_actions_t *state) {
    if (!state) return;
    state->work_tool = false;
    state->build_tool = false;
    state->hover_valid = false;
    set_notice(state, true, "Werkzeug abgelegt");
}

static void toggle_work(host_live_actions_t *state) {
    state->build_tool = false;
    if (state->selection.kind != HOST_SELECT_CITIZEN) {
        state->work_tool = false;
        set_notice(state, false, "Erst eine Person waehlen");
        return;
    }
    state->work_tool = !state->work_tool;
    if (state->work_tool) {
        snprintf(state->notice, sizeof(state->notice),
                 "ARBEIT: Person %u · Site anklicken", state->selection.id);
        state->notice_ok = true;
    } else {
        set_notice(state, true, "Arbeit abgelegt");
    }
}

static bool click_toolbar(host_live_actions_t *state, Vector2 point) {
    if (point.y < TOOLBAR_Y) return false;
    Rectangle work = { 8.0f, 242.0f, BUTTON_W, BUTTON_H };
    Rectangle build = { 82.0f, 242.0f, BUTTON_W, BUTTON_H };
    Rectangle type = { 156.0f, 242.0f, 80.0f, BUTTON_H };
    if (inside(work, point)) {
        toggle_work(state);
        return true;
    }
    if (inside(build, point)) {
        state->work_tool = false;
        host_live_build_toggle(state);
        return true;
    }
    if (inside(type, point)) {
        host_live_build_cycle(state);
        return true;
    }
    return true;
}

static bool assign_work(host_live_actions_t *state,
                        simcore_world_t *world, uint32_t site) {
    if (state->selection.kind != HOST_SELECT_CITIZEN) {
        set_notice(state, false, "Erst eine Person waehlen");
        return false;
    }
    /* Keine Host-Auswahl der Arbeitsstätten: der Kern entscheidet, ob die
       Site Arbeit anbietet, und liefert den Fehler für die Meldung. */
    simcore_command_t_payload command = {
        SIMCORE_CMD_ASSIGN_WORK, state->selection.id, site, 0, 0
    };
    simcore_result_t status = simcore_dispatch(world, &command);
    state->last_status = status;
    if (status == SIMCORE_OK) {
        state->work_tool = false;
        snprintf(state->notice, sizeof(state->notice),
                 "Person %u -> Site #%u", state->selection.id, site);
        state->notice_ok = true;
        return true;
    }
    if (status == SIMCORE_ERR_NO_WORKPLACE) {
        set_notice(state, false, "Kern: Site bietet keine Arbeit");
    } else if (status == SIMCORE_ERR_CITIZEN_NOT_FOUND) {
        set_notice(state, false, "Kern: Person nicht gefunden");
    } else if (status == SIMCORE_ERR_INVALID_ARG) {
        set_notice(state, false, "Kern: Person oder Site ungueltig");
    } else if (status == SIMCORE_ERR_SITE_NOT_FOUND) {
        set_notice(state, false, "Kern: Site nicht gefunden");
    } else {
        set_notice(state, false, "Kern: Arbeit abgelehnt");
    }
    return false;
}

bool host_live_actions_click(host_live_actions_t *state,
                             simcore_world_t *world,
                             const host_camera_t *camera, Vector2 point) {
    if (!state || !world) return false;
    if (click_toolbar(state, point)) return true;
    if (!camera) return false;
    state->notice[0] = '\0';
    state->notice_ok = false;
    Vector2 world_point = host_camera_view_to_world(camera, point);
    int32_t col = (int32_t)floorf(world_point.x / FIELD_WORLD);
    int32_t row = (int32_t)floorf(world_point.y / FIELD_WORLD);

    if (state->build_tool) {
        return host_live_build_click(state, world, camera, point);
    }

    if (state->work_tool) {
        uint32_t site = 0;
        if (simcore_get_site_at(world, col, row, &site) == SIMCORE_OK) {
            assign_work(state, world, site);
        } else {
            set_notice(state, false, "Arbeitsplatz waehlen");
        }
        return true;
    }

    uint32_t citizen_id = 0;
    if (citizen_at(world, camera, point, &citizen_id)) {
        state->selection.kind = HOST_SELECT_CITIZEN;
        state->selection.id = citizen_id;
        snprintf(state->notice, sizeof(state->notice),
                 "Person %u gewaehlt", citizen_id);
        state->notice_ok = true;
        return true;
    }

    uint32_t room = host_world_rooms_pick(world, col, row);
    if (room != 0) {
        state->selection.kind = HOST_SELECT_ROOM;
        state->selection.id = room;
        snprintf(state->notice, sizeof(state->notice), "Raum #%u gewaehlt", room);
        state->notice_ok = true;
        return true;
    }

    uint32_t site = 0;
    if (simcore_get_site_at(world, col, row, &site) == SIMCORE_OK) {
        state->selection.kind = HOST_SELECT_SITE;
        state->selection.id = site;
        snprintf(state->notice, sizeof(state->notice), "Site #%u gewaehlt", site);
        state->notice_ok = true;
        return true;
    }

    state->selection.kind = HOST_SELECT_NONE;
    state->selection.id = 0;
    set_notice(state, true, "Nichts gewaehlt");
    return true;
}

void host_live_actions_hover(host_live_actions_t *state,
                             const simcore_world_t *world,
                             const host_camera_t *camera, Vector2 point) {
    if (!state) return;
    if (point.y >= TOOLBAR_Y) {
        state->hover_valid = false;
        return;
    }
    host_live_build_hover(state, world, camera, point);
}
