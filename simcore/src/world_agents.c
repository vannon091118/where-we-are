/* M6.2: Agentenposition, Richtung und Fortschritt als Kern-Query. Die Route
   kommt aus simcore_walk_route; der Host interpoliert nur die Anzeige. */
#include "world_internal.h"

#include <string.h>

#define AGENT_ROUTE_CAP 512

static int agent_open(const simcore_world_t *world, int32_t col, int32_t row) {
    int32_t c[1] = { 0 };
    int32_t r[1] = { 0 };
    uint32_t count = 0;
    return simcore_walk_route(world, col, row, col, row, c, r, 1, &count)
        == SIMCORE_OK && count == 1;
}

static int agent_house_home(const simcore_world_t *world, uint32_t id,
                            int32_t *out_col, int32_t *out_row) {
    uint32_t slot = id > 1 ? id - 1 : 0;
    for (uint32_t i = 0; i < world->room_count; ++i) {
        const simcore_room_t *room = &world->rooms[i];
        if (room->type != SIMCORE_ROOM_HOUSE
            || room->w < 3 || room->h < 3) continue;
        uint32_t width = (uint32_t)(room->w - 2);
        uint32_t height = (uint32_t)(room->h - 2);
        uint32_t capacity = width * height;
        if (slot >= capacity) {
            slot -= capacity;
            continue;
        }
        int32_t col = room->col + 1 + (int32_t)(slot % width);
        int32_t row = room->row + 1 + (int32_t)(slot / width);
        if (!agent_open(world, col, row)) return 0;
        *out_col = col;
        *out_row = row;
        return 1;
    }
    return 0;
}

static int agent_home(const simcore_world_t *world, uint32_t id,
                      int32_t *out_col, int32_t *out_row) {
    if (agent_house_home(world, id, out_col, out_row)) return 1;
    simcore_field_view_t field = { 0 };
    if (simcore_get_field_terrain(world, &field) != SIMCORE_OK) return 0;
    uint32_t slot = id > 1 ? id - 1 : 0;
    uint32_t seen = 0;
    for (int32_t dy = -6; dy <= 6; ++dy) {
        for (int32_t dx = -6; dx <= 6; ++dx) {
            int32_t col = field.settlement_x + dx;
            int32_t row = field.settlement_y + dy;
            if (!agent_open(world, col, row)) continue;
            if (world_room_house_interior(world, col, row)) continue;
            if (seen++ != slot) continue;
            *out_col = col;
            *out_row = row;
            return 1;
        }
    }
    return 0;
}

static int agent_near_site(const simcore_world_t *world, uint32_t site_id,
                           int32_t *out_col, int32_t *out_row) {
    uint32_t type = 0;
    int32_t x = 0;
    int32_t y = 0;
    int32_t w = 0;
    int32_t h = 0;
    if (simcore_get_site_info(world, site_id, &type, &x, &y) != SIMCORE_OK
        || simcore_get_site_span(world, site_id, &w, &h) != SIMCORE_OK) {
        return 0;
    }
    for (int32_t row = y - 1; row <= y + h; ++row) {
        for (int32_t col = x - 1; col <= x + w; ++col) {
            int on_edge = row == y - 1 || row == y + h
                || col == x - 1 || col == x + w;
            if (!on_edge || !agent_open(world, col, row)) continue;
            *out_col = col;
            *out_row = row;
            return 1;
        }
    }
    return 0;
}

static void agent_destination(const simcore_world_t *world,
                              const simcore_citizen_t *citizen,
                              int32_t home_col, int32_t home_row,
                              int32_t *out_col, int32_t *out_row) {
    *out_col = home_col;
    *out_row = home_row;
    if (citizen->action == SIMCORE_CITIZEN_TO_FOOD
        || citizen->action == SIMCORE_CITIZEN_EATING) {
        const simcore_site_t *store = settlement_store((simcore_world_t *)world);
        if (store) {
            agent_near_site(world, store->id, out_col, out_row);
        }
        return;
    }
    /* Nur die laufende Arbeit verlaesst das Haus; untätig bleibt zu Hause. */
    if (citizen->workplace != 0
        && citizen->action == SIMCORE_CITIZEN_WORK) {
        agent_near_site(world, citizen->workplace, out_col, out_row);
    }
}

static int agent_direction(int32_t from_col, int32_t from_row,
                           int32_t to_col, int32_t to_row) {
    if (to_row < from_row) return 1;
    if (to_col > from_col) return 2;
    if (to_row > from_row) return 3;
    if (to_col < from_col) return 4;
    return 0;
}

simcore_result_t simcore_get_agent(const simcore_world_t *world, uint32_t index,
                                   simcore_agent_view_t *out_view) {
    if (!out_view) return SIMCORE_ERR_INVALID_ARG;
    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) return ready;
    if (index >= world->citizen_count) return SIMCORE_ERR_INVALID_ARG;
    memset(out_view, 0, sizeof(*out_view));
    const simcore_citizen_t *citizen = &world->citizens[index];
    out_view->id = citizen->id;
    out_view->action = citizen->action;
    int32_t home_col = 0;
    int32_t home_row = 0;
    if (!agent_home(world, citizen->id, &home_col, &home_row)) return SIMCORE_ERR_NO_PATH;
    int32_t target_col = home_col;
    int32_t target_row = home_row;
    agent_destination(world, citizen, home_col, home_row, &target_col, &target_row);
    int32_t cols[AGENT_ROUTE_CAP];
    int32_t rows[AGENT_ROUTE_CAP];
    uint32_t count = 0;
    if (simcore_walk_route(world, home_col, home_row, target_col, target_row,
                           cols, rows, AGENT_ROUTE_CAP, &count) != SIMCORE_OK) {
        count = 1;
        cols[0] = home_col;
        rows[0] = home_row;
    }
    uint32_t last = count > 0 ? count - 1 : 0;
    int moving = (citizen->action == SIMCORE_CITIZEN_TO_FOOD
                  || citizen->action == SIMCORE_CITIZEN_TO_REST)
        && citizen->ticks_left > 0 && last > 0;
    uint32_t segment = last;
    int32_t segment_milli = 0;
    int32_t route_milli = 0;
    if (moving) {
        int32_t elapsed = CITIZEN_TRAVEL_TICKS - citizen->ticks_left;
        if (elapsed < 0) elapsed = 0;
        if (elapsed > CITIZEN_TRAVEL_TICKS) elapsed = CITIZEN_TRAVEL_TICKS;
        route_milli = elapsed * 1000 / CITIZEN_TRAVEL_TICKS;
        uint32_t scaled = (uint32_t)elapsed * last;
        segment = scaled / CITIZEN_TRAVEL_TICKS;
        segment_milli = (int32_t)((scaled % CITIZEN_TRAVEL_TICKS) * 1000
                                  / CITIZEN_TRAVEL_TICKS);
        if (segment >= last) {
            segment = last;
            segment_milli = 0;
        }
    }
    out_view->col = cols[segment];
    out_view->row = rows[segment];
    out_view->next_col = moving ? cols[segment + 1] : cols[last];
    out_view->next_row = moving ? rows[segment + 1] : rows[last];
    out_view->dir = agent_direction(out_view->col, out_view->row,
                                    out_view->next_col, out_view->next_row);
    out_view->progress_milli = route_milli;
    out_view->segment_milli = segment_milli;
    out_view->moving = moving;
    return SIMCORE_OK;
}
