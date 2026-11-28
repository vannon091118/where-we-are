/* M3.3: Werkzeugzustand und die zwei echten Aktionen Arbeit und Bauen.
   Die UI entscheidet nichts; sie schickt nur Commands an den Kern. */
#include "actions.h"
#include "generated_content.h"
#include "ui_chrome.h"

#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static void set_notice(host_action_state_t *state, bool ok,
                       const char *format, ...) {
    va_list args;
    va_start(args, format);
    vsnprintf(state->notice, sizeof(state->notice), format, args);
    va_end(args);
    state->notice_ok = ok;
}

static const host_site_def_t *site_def(uint32_t id) {
    for (uint32_t i = 0; i < HOST_SITE_COUNT; ++i) {
        if (HOST_SITES[i].id == id) return &HOST_SITES[i];
    }
    return NULL;
}

static bool work_site(const host_site_def_t *site) {
    if (!site) return false;
    return site->type == SIMCORE_SITE_TREE
        || site->type == SIMCORE_SITE_BUSH
        || site->type == SIMCORE_SITE_STONE_SCATTER
        || site->type == SIMCORE_SITE_ORE_NODE
        || site->type == SIMCORE_SITE_COAL_NODE;
}

static uint32_t next_room_id(const simcore_world_t *world) {
    uint32_t count = 0;
    uint32_t highest = 0;
    simcore_get_room_count(world, &count);
    for (uint32_t i = 0; i < count; ++i) {
        simcore_room_view_t room = { 0 };
        if (simcore_get_room(world, i, &room) != SIMCORE_OK) continue;
        if (room.id > highest) highest = room.id;
    }
    return highest + 1u;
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

const char *host_tool_key(host_tool_t tool) {
    switch (tool) {
    case HOST_TOOL_WORK: return "work";
    case HOST_TOOL_BUILD: return "build";
    default: return "none";
    }
}

void host_action_init(host_action_state_t *state) {
    if (!state) return;
    memset(state, 0, sizeof(*state));
    state->selection.kind = HOST_SELECT_NONE;
    state->tool = HOST_TOOL_NONE;
}

static bool handle_toolbar(int index, host_action_state_t *state,
                           const simcore_world_t *world) {
    if (index == HOST_TOOLBAR_WORK) {
        if (state->selection.kind != HOST_SELECT_CITIZEN) {
            state->tool = HOST_TOOL_NONE;
            set_notice(state, false, "Erst eine Person waehlen");
            return true;
        }
        if (state->tool == HOST_TOOL_WORK) {
            state->tool = HOST_TOOL_NONE;
            set_notice(state, true, "Arbeit abgelegt");
        } else {
            state->tool = HOST_TOOL_WORK;
            set_notice(state, true, "ARBEIT: Site anklicken · Person %u",
                       state->selection.id);
        }
        return true;
    }
    if (index == HOST_TOOLBAR_BUILD) {
        if (!host_build_spot_present(world)) {
            state->tool = HOST_TOOL_NONE;
            set_notice(state, false, "Kein Bauplatz frei");
            return true;
        }
        if (state->tool == HOST_TOOL_BUILD) {
            state->tool = HOST_TOOL_NONE;
            set_notice(state, true, "Bauen abgelegt");
        } else {
            state->tool = HOST_TOOL_BUILD;
            set_notice(state, true, "BAUEN: Bauplatz %d,%d anklicken",
                       HOST_BUILD_SPOT_COL, HOST_BUILD_SPOT_ROW);
        }
        return true;
    }
    state->tool = HOST_TOOL_NONE;
    if (index == HOST_TOOLBAR_TIME) set_notice(state, false, "Zeit folgt spaeter");
    else if (index == HOST_TOOLBAR_MAP) set_notice(state, false, "Karte folgt M3.4");
    else set_notice(state, false, "Hilfe: Person, Site, Raum, Bauplatz");
    return true;
}

static bool click_person(simcore_world_t *world, host_layout_t layout,
                         Vector2 screen, host_action_state_t *state,
                         host_click_trace_t *trace) {
    return host_click_select(world, layout, screen, &state->selection, true,
                             trace);
}

bool host_action_click(simcore_world_t *world, host_layout_t layout,
                       Vector2 screen_point, host_action_state_t *state,
                       host_click_trace_t *trace) {
    host_click_trace_t local = { 0 };
    local.screen = screen_point;
    local.selected = state->selection;
    state->has_action = false;
    state->notice[0] = 0;
    state->notice_ok = false;

    Vector2 virtual_point = { 0 };
    if (!host_screen_to_virtual(screen_point, layout, &virtual_point)) {
        local.outside = true;
        if (trace) *trace = local;
        return false;
    }
    local.virtual_point = virtual_point;

    for (int i = 0; i < HOST_TOOLBAR_COUNT; ++i) {
        Rectangle r = host_toolbar_rect(i);
        if (virtual_point.x < r.x || virtual_point.x >= r.x + r.width
            || virtual_point.y < r.y || virtual_point.y >= r.y + r.height) {
            continue;
        }
        local.hit = true;
        local.rect = r;
        snprintf(local.widget, sizeof(local.widget), "toolbar.%d", i);
        handle_toolbar(i, state, world);
        local.selected = state->selection;
        if (trace) *trace = local;
        return true;
    }

    host_selection_t hit = { 0 };
    Rectangle rect = { 0 };
    char widget[32] = "";
    if (!host_hit_test_mode(world, virtual_point, true, &hit, widget, &rect)) {
        if (state->tool != HOST_TOOL_NONE) {
            set_notice(state, false, "Ziel verfehlt");
        }
        if (trace) *trace = local;
        return false;
    }
    local.hit = true;
    local.rect = rect;
    snprintf(local.widget, sizeof(local.widget), "%s", widget);

    if (state->tool == HOST_TOOL_WORK) {
        const host_site_def_t *site = site_def(hit.id);
        if (hit.kind != HOST_SELECT_SITE || !work_site(site)) {
            set_notice(state, false, "Arbeitsplatz waehlen");
            local.selected = state->selection;
            if (trace) *trace = local;
            return true;
        }
        simcore_command_t_payload command = {
            SIMCORE_CMD_ASSIGN_WORK, state->selection.id, hit.id, 0, 0
        };
        simcore_result_t status = simcore_dispatch(world, &command);
        if (status == SIMCORE_OK) {
            state->tool = HOST_TOOL_NONE;
            state->has_action = true;
            snprintf(state->action_key, sizeof(state->action_key), "assign-work");
            state->action_ok = true;
            state->action_citizen = state->selection.id;
            state->action_site = hit.id;
            set_notice(state, true, "Person %u -> Site #%u",
                       state->selection.id, hit.id);
        } else {
            set_notice(state, false, "Kern: Arbeit nicht moeglich");
        }
        local.selected = state->selection;
        if (trace) *trace = local;
        return true;
    }

    if (state->tool == HOST_TOOL_BUILD) {
        if (hit.kind == HOST_SELECT_BUILD) {
            int32_t branch = 0, stone = 0;
            simcore_result_t plan = simcore_plan_room(
                world, SIMCORE_ROOM_ROAD, HOST_BUILD_SPOT_COL,
                HOST_BUILD_SPOT_ROW, &branch, &stone);
            if (plan != SIMCORE_OK) {
                set_notice(state, false, "%s", room_error(plan));
                local.selected = state->selection;
                if (trace) *trace = local;
                return true;
            }
            uint32_t room_id = next_room_id(world);
            simcore_command_t_payload build = {
                SIMCORE_CMD_BUILD_ROOM, room_id, SIMCORE_ROOM_ROAD,
                HOST_BUILD_SPOT_COL, HOST_BUILD_SPOT_ROW
            };
            simcore_result_t status = simcore_dispatch(world, &build);
            if (status == SIMCORE_OK) {
                state->selection.kind = HOST_SELECT_ROOM;
                state->selection.id = room_id;
                state->tool = HOST_TOOL_NONE;
                state->has_action = true;
                snprintf(state->action_key, sizeof(state->action_key), "build-room");
                state->action_ok = true;
                state->action_room = room_id;
                state->action_col = HOST_BUILD_SPOT_COL;
                state->action_row = HOST_BUILD_SPOT_ROW;
                set_notice(state, true, "Weg #%u gebaut · %d Ast",
                           room_id, branch);
            } else {
                set_notice(state, false, "Kern: %s", room_error(status));
            }
            local.selected = state->selection;
            if (trace) *trace = local;
            return true;
        }
        state->tool = HOST_TOOL_NONE;
        host_click_trace_t next = local;
        host_selection_t selection = state->selection;
        if (!host_click_select(world, layout, screen_point, &selection, true,
                               &next)) {
            set_notice(state, false, "Bauen abgebrochen");
            if (trace) *trace = local;
            return true;
        }
        state->selection = selection;
        set_notice(state, false, "Bauen abgebrochen");
        if (trace) *trace = next;
        return true;
    }

    bool ok = click_person(world, layout, screen_point, state, trace);
    if (ok && state->selection.kind == HOST_SELECT_BUILD) {
        set_notice(state, true, "Bauplatz %d,%d · Bauen waehlen",
                   HOST_BUILD_SPOT_COL, HOST_BUILD_SPOT_ROW);
    }
    return ok;
}