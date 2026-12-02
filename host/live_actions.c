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

static void agent_world_foot(const simcore_agent_view_t *agent, Vector2 *out) {
    if (!agent || !out) return;
    float fraction = (float)agent->segment_milli / 1000.0f;
    if (fraction < 0.0f) fraction = 0.0f;
    if (fraction > 1.0f) fraction = 1.0f;
    float col = (float)agent->col
        + (float)(agent->next_col - agent->col) * fraction;
    float row = (float)agent->row
        + (float)(agent->next_row - agent->row) * fraction;
    out->x = (col + 0.5f) * FIELD_WORLD;
    out->y = (row + 1.0f) * FIELD_WORLD;
}

static bool citizen_at(const simcore_world_t *world,
                       const host_camera_t *camera, Vector2 view_point,
                       uint32_t *id) {
    if (!camera) return false;
    uint32_t count = 0;
    if (simcore_get_citizen_count(world, &count) != SIMCORE_OK) return false;
    float best_distance = 1.0e30f;
    uint32_t best_id = 0;
    for (uint32_t i = 0; i < count && i < SIMCORE_MAX_CITIZENS; ++i) {
        simcore_agent_view_t agent = { 0 };
        if (simcore_get_agent(world, i, &agent) != SIMCORE_OK) continue;
        Vector2 foot = { 0, 0 };
        agent_world_foot(&agent, &foot);
        Vector2 point = host_camera_world_to_view(camera, foot.x, foot.y);
        float dx = view_point.x - point.x;
        float dy = view_point.y - point.y;
        if (fabsf(dx) > 11.0f || dy < -28.0f || dy > 3.0f) continue;
        float distance = dx * dx + dy * dy;
        if (distance < best_distance) {
            best_distance = distance;
            best_id = agent.id;
        }
    }
    if (best_id == 0) return false;
    if (id) *id = best_id;
    return true;
}

bool host_live_actions_citizen_point(const simcore_world_t *world,
                                     uint32_t id, Vector2 *out) {
    if (!world || !out || id == 0) return false;
    uint32_t count = 0;
    if (simcore_get_citizen_count(world, &count) != SIMCORE_OK) return false;
    for (uint32_t i = 0; i < count && i < SIMCORE_MAX_CITIZENS; ++i) {
        simcore_agent_view_t agent = { 0 };
        if (simcore_get_agent(world, i, &agent) != SIMCORE_OK) continue;
        if (agent.id != id) continue;
        agent_world_foot(&agent, out);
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
