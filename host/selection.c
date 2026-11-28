/* Auswahl und Trefferflaechen: dieselben Rechtecke, die die UI zeichnet.
   Der Kern bleibt Owner der Daten; hier wird nur gelesen und ausgewaehlt. */
#include "selection.h"
#include "generated_content.h"

#include <stdio.h>
#include <string.h>

#define WORLD_X 8.0f
#define WORLD_Y 40.0f
#define WORLD_W 300.0f
#define WORLD_H 168.0f
#define CARD_X 12.0f
#define SITE_Y 52.0f
#define SITE_W 90.0f
#define SITE_H 34.0f
#define SITE_STEP_X 96.0f
#define SITE_STEP_Y 36.0f
#define PERSON_Y 162.0f
#define PERSON_W 52.0f
#define PERSON_H 20.0f
#define PERSON_STEP 55.0f
#define ROOM_Y 185.0f
#define ROOM_W 88.0f
#define ROOM_H 20.0f

const char *host_select_kind_key(host_select_kind_t kind) {
    switch (kind) {
    case HOST_SELECT_CITIZEN: return "person";
    case HOST_SELECT_SITE: return "site";
    case HOST_SELECT_ROOM: return "room";
    default: return "none";
    }
}

bool host_selection_equal(const host_selection_t *a, const host_selection_t *b) {
    if (!a || !b) return false;
    return a->kind == b->kind && a->id == b->id;
}

static bool citizen_index(const simcore_world_t *world, uint32_t id,
                          uint32_t *out_index) {
    uint32_t count = 0;
    if (simcore_get_citizen_count(world, &count) != SIMCORE_OK) return false;
    for (uint32_t i = 0; i < count; ++i) {
        simcore_citizen_view_t view = { 0 };
        if (simcore_get_citizen(world, i, &view) != SIMCORE_OK) continue;
        if (view.id == id) {
            if (out_index) *out_index = i;
            return true;
        }
    }
    return false;
}

static bool site_index(uint32_t id, uint32_t *out_index) {
    for (uint32_t i = 0; i < HOST_SITE_COUNT; ++i) {
        if (HOST_SITES[i].id == id) {
            if (out_index) *out_index = i;
            return true;
        }
    }
    return false;
}

static bool room_index(const simcore_world_t *world, uint32_t id,
                       uint32_t *out_index) {
    uint32_t count = 0;
    if (simcore_get_room_count(world, &count) != SIMCORE_OK) return false;
    for (uint32_t i = 0; i < count; ++i) {
        simcore_room_view_t view = { 0 };
        if (simcore_get_room(world, i, &view) != SIMCORE_OK) continue;
        if (view.id == id) {
            if (out_index) *out_index = i;
            return true;
        }
    }
    return false;
}

static Rectangle site_rect(uint32_t index) {
    Rectangle r = {
        CARD_X + (float)(index % 3u) * SITE_STEP_X,
        SITE_Y + (float)(index / 3u) * SITE_STEP_Y,
        SITE_W, SITE_H
    };
    return r;
}

static Rectangle person_rect(uint32_t index) {
    Rectangle r = {
        CARD_X + (float)index * PERSON_STEP, PERSON_Y, PERSON_W, PERSON_H
    };
    return r;
}

static Rectangle room_rect(uint32_t index) {
    Rectangle r = {
        CARD_X + (float)index * SITE_STEP_X, ROOM_Y, ROOM_W, ROOM_H
    };
    return r;
}

bool host_selection_rect(const simcore_world_t *world,
                         const host_selection_t *selection, Rectangle *out) {
    if (!world || !selection || !out) return false;
    uint32_t index = 0;
    switch (selection->kind) {
    case HOST_SELECT_CITIZEN:
        if (!citizen_index(world, selection->id, &index) || index >= 5u) return false;
        *out = person_rect(index);
        return true;
    case HOST_SELECT_SITE:
        if (!site_index(selection->id, &index)) return false;
        *out = site_rect(index);
        return true;
    case HOST_SELECT_ROOM:
        if (!room_index(world, selection->id, &index) || index >= 3u) return false;
        *out = room_rect(index);
        return true;
    default:
        return false;
    }
}

static bool inside_rect(Rectangle r, Vector2 point) {
    return point.x >= r.x && point.x < r.x + r.width
        && point.y >= r.y && point.y < r.y + r.height;
}

bool host_hit_test(const simcore_world_t *world, Vector2 virtual_point,
                   host_selection_t *out, char widget[32],
                   Rectangle *out_rect) {
    if (!world || !out) return false;
    uint32_t citizens = 0;
    uint32_t rooms = 0;
    simcore_get_citizen_count(world, &citizens);
    simcore_get_room_count(world, &rooms);
    for (uint32_t i = 0; i < citizens && i < 5u; ++i) {
        simcore_citizen_view_t view = { 0 };
        if (simcore_get_citizen(world, i, &view) != SIMCORE_OK) continue;
        Rectangle r = person_rect(i);
        if (inside_rect(r, virtual_point)) {
            out->kind = HOST_SELECT_CITIZEN;
            out->id = view.id;
            if (widget) snprintf(widget, 32, "world.person.%u", view.id);
            if (out_rect) *out_rect = r;
            return true;
        }
    }
    for (uint32_t i = 0; i < HOST_SITE_COUNT; ++i) {
        Rectangle r = site_rect(i);
        if (inside_rect(r, virtual_point)) {
            out->kind = HOST_SELECT_SITE;
            out->id = HOST_SITES[i].id;
            if (widget) snprintf(widget, 32, "world.site.%u", HOST_SITES[i].id);
            if (out_rect) *out_rect = r;
            return true;
        }
    }
    for (uint32_t i = 0; i < rooms && i < 3u; ++i) {
        simcore_room_view_t view = { 0 };
        if (simcore_get_room(world, i, &view) != SIMCORE_OK) continue;
        Rectangle r = room_rect(i);
        if (inside_rect(r, virtual_point)) {
            out->kind = HOST_SELECT_ROOM;
            out->id = view.id;
            if (widget) snprintf(widget, 32, "world.room.%u", view.id);
            if (out_rect) *out_rect = r;
            return true;
        }
    }
    return false;
}

static bool apply_selection(simcore_world_t *world,
                            const host_selection_t *selection) {
    uint32_t citizen = selection->kind == HOST_SELECT_CITIZEN ? selection->id : 0;
    simcore_command_t_payload select = { SIMCORE_CMD_SELECT, citizen, 0, 0, 0 };
    return simcore_dispatch(world, &select) == SIMCORE_OK;
}

bool host_click(simcore_world_t *world, host_layout_t layout,
                Vector2 screen_point, host_selection_t *selection,
                host_click_trace_t *trace) {
    host_click_trace_t local = { 0 };
    local.screen = screen_point;
    local.selected = *selection;
    Vector2 virtual_point = { 0 };
    if (!host_screen_to_virtual(screen_point, layout, &virtual_point)) {
        local.outside = true;
        if (trace) *trace = local;
        return false;
    }
    local.virtual_point = virtual_point;
    host_selection_t hit = { 0 };
    Rectangle rect = { 0 };
    char widget[32] = "";
    if (!host_hit_test(world, virtual_point, &hit, widget, &rect)) {
        if (trace) *trace = local;
        return false;
    }
    local.hit = true;
    local.rect = rect;
    snprintf(local.widget, sizeof(local.widget), "%s", widget);
    local.selected = hit;
    if (!apply_selection(world, &hit)) {
        local.hit = false;
        if (trace) *trace = local;
        return false;
    }
    *selection = hit;
    if (trace) *trace = local;
    return true;
}
