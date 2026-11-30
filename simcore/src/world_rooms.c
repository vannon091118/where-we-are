#include "world_internal.h"

#include <string.h>

/* Räume der Siedlung: Rechtecke auf dem Bauraster einer Region.
   Die Maße und Kosten stehen hier, weil der Kern sie durchsetzt; die Anzeige
   liest sie über die Read-Views, nicht aus einer eigenen Tabelle. */

static const int32_t ROOM_SPAN[SIMCORE_ROOM_TYPE_COUNT][2] = {
    { 3, 3 }, /* Haus */
    { 4, 4 }, /* Acker */
    { 4, 3 }, /* Werkstatt */
    { 3, 3 }, /* Lager */
    { 1, 1 }, /* Weg */
};

static const int32_t ROOM_COST_BRANCH[SIMCORE_ROOM_TYPE_COUNT] = { 4, 2, 5, 3, 1 };
static const int32_t ROOM_COST_STONE[SIMCORE_ROOM_TYPE_COUNT] = { 3, 0, 4, 2, 0 };

/* Vorratssite, aus der gebaut wird: das erste Lager der Siedlung. */
static simcore_site_t *build_store(simcore_world_t *world) {
    for (uint32_t i = 0; i < world->site_count; ++i) {
        if (world->sites[i].type_id == SIMCORE_SITE_STORE_TENT) {
            return &world->sites[i];
        }
    }
    return NULL;
}

static const simcore_site_t *build_store_readonly(const simcore_world_t *world) {
    for (uint32_t i = 0; i < world->site_count; ++i) {
        if (world->sites[i].type_id == SIMCORE_SITE_STORE_TENT) {
            return &world->sites[i];
        }
    }
    return NULL;
}

static int room_free(const simcore_world_t *world, int32_t col, int32_t row,
                     int32_t w, int32_t h) {
    for (int32_t y = row; y < row + h; ++y) {
        for (int32_t x = col; x < col + w; ++x) {
            if (world->occupied[y][x]) {
                return 0;
            }
        }
    }
    return 1;
}

static void room_mark(simcore_world_t *world, int32_t col, int32_t row,
                      int32_t w, int32_t h, uint8_t value) {
    for (int32_t y = row; y < row + h; ++y) {
        for (int32_t x = col; x < col + w; ++x) {
            world->occupied[y][x] = value;
        }
    }
}

// DOC-010: Innenraum und Tuer sind begehbar; occupied bleibt Bau-Sperre.
static int room_cell_inside(const simcore_room_t *room, int32_t col,
                            int32_t row) {
    return col >= room->col && col < room->col + room->w
        && row >= room->row && row < room->row + room->h;
}

static int room_cell_interior(const simcore_room_t *room, int32_t col,
                              int32_t row) {
    return col > room->col && col < room->col + room->w - 1
        && row > room->row && row < room->row + room->h - 1;
}

static int room_cell_door(const simcore_room_t *room, int32_t col,
                          int32_t row) {
    return col == room->col + room->w / 2
        && row == room->row + room->h - 1;
}

int world_room_cell_walkable(const simcore_world_t *world, int32_t col,
                             int32_t row) {
    if (!world || col < 0 || row < 0
        || col >= SIMCORE_REGION_FIELD_COLS || row >= SIMCORE_REGION_FIELD_ROWS) {
        return 0;
    }
    if (!world->occupied[row][col]) return 1;
    for (uint32_t i = 0; i < world->room_count; ++i) {
        const simcore_room_t *room = &world->rooms[i];
        if (!room_cell_inside(room, col, row)) continue;
        if (room->type == SIMCORE_ROOM_ROAD) return 1;
        if (room->type == SIMCORE_ROOM_FIELD) return 0;
        return room_cell_interior(room, col, row)
            || room_cell_door(room, col, row);
    }
    return 0;
}

int world_room_house_interior(const simcore_world_t *world, int32_t col,
                              int32_t row) {
    if (!world) return 0;
    for (uint32_t i = 0; i < world->room_count; ++i) {
        const simcore_room_t *room = &world->rooms[i];
        if (room->type == SIMCORE_ROOM_HOUSE
            && room_cell_interior(room, col, row)) {
            return 1;
        }
    }
    return 0;
}

void world_clear_rooms(simcore_world_t *world) {
    world->room_count = 0;
    memset(world->rooms, 0, sizeof(world->rooms));
    memset(world->occupied, 0, sizeof(world->occupied));
    memset(world->wear, 0, sizeof(world->wear));
    memset(world->cargo, 0, sizeof(world->cargo));
}

/* Nach dem Laden entsteht die Belegung aus den Räumen: sie ist abgeleitet,
   nicht gespeichert, damit beide nicht auseinanderlaufen können. */
void world_rebuild_occupancy(simcore_world_t *world) {
    memset(world->occupied, 0, sizeof(world->occupied));
    for (uint32_t i = 0; i < world->room_count; ++i) {
        const simcore_room_t *room = &world->rooms[i];
        room_mark(world, room->col, room->row, room->w, room->h, 1u);
    }
}

simcore_result_t simcore_get_room_type(int32_t type, simcore_room_type_view_t *out_view) {
    if (!out_view || type < 0 || type >= SIMCORE_ROOM_TYPE_COUNT) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    out_view->type = type;
    out_view->width = ROOM_SPAN[type][0];
    out_view->height = ROOM_SPAN[type][1];
    out_view->cost_branch = ROOM_COST_BRANCH[type];
    out_view->cost_stone = ROOM_COST_STONE[type];
    return SIMCORE_OK;
}

/* Die eine Bauprüfung: Grenzen, Belegung, Lager und Material. Bauen und
   Trockenlauf rufen sie beide auf, damit sie nie auseinanderlaufen. */
static simcore_result_t room_rule(const simcore_world_t *world, int32_t type,
                                  int32_t col, int32_t row,
                                  int32_t *out_w, int32_t *out_h,
                                  int32_t *out_branch, int32_t *out_stone) {
    if (type < 0 || type >= SIMCORE_ROOM_TYPE_COUNT) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    int32_t w = ROOM_SPAN[type][0];
    int32_t h = ROOM_SPAN[type][1];
    if (col < 0 || row < 0
        || col + w > SIMCORE_REGION_FIELD_COLS
        || row + h > SIMCORE_REGION_FIELD_ROWS) {
        return SIMCORE_ERR_ROOM_BLOCKED;
    }
    for (int32_t y = row; y < row + h; ++y) {
        for (int32_t x = col; x < col + w; ++x) {
            if (!world_field_buildable(world, x, y)) {
                return SIMCORE_ERR_ROOM_BLOCKED;
            }
        }
    }
    if (!room_free(world, col, row, w, h)) {
        return SIMCORE_ERR_ROOM_BLOCKED;
    }
    const simcore_site_t *store = build_store_readonly(world);
    if (!store) {
        return SIMCORE_ERR_SITE_NOT_FOUND;
    }
    int32_t branch = ROOM_COST_BRANCH[type];
    int32_t stone = ROOM_COST_STONE[type];
    if (store->lots[SIMCORE_RES_BRANCH] < branch
        || store->lots[SIMCORE_RES_STONE] < stone) {
        return SIMCORE_ERR_INSUFFICIENT_RESOURCE;
    }
    if (out_w) *out_w = w;
    if (out_h) *out_h = h;
    if (out_branch) *out_branch = branch;
    if (out_stone) *out_stone = stone;
    return SIMCORE_OK;
}

simcore_result_t simcore_plan_room(const simcore_world_t *world, int32_t type,
                                   int32_t col, int32_t row,
                                   int32_t *out_branch, int32_t *out_stone) {
    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) {
        return ready;
    }
    if (world->room_count >= SIMCORE_MAX_ROOMS) {
        return SIMCORE_ERR_ROOM_LIMIT;
    }
    return room_rule(world, type, col, row, NULL, NULL, out_branch, out_stone);
}

simcore_result_t simcore_build_room(simcore_world_t *world, uint32_t room_id,
                                    int32_t type, int32_t col, int32_t row) {
    if (!world) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) {
        return ready;
    }
    if (type < 0 || type >= SIMCORE_ROOM_TYPE_COUNT || room_id == 0) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    if (world->room_count >= SIMCORE_MAX_ROOMS) {
        return SIMCORE_ERR_ROOM_LIMIT;
    }
    for (uint32_t i = 0; i < world->room_count; ++i) {
        if (world->rooms[i].id == room_id) {
            return SIMCORE_ERR_ROOM_EXISTS;
        }
    }

    int32_t w = 0;
    int32_t h = 0;
    int32_t branch = 0;
    int32_t stone = 0;
    simcore_result_t rule = room_rule(world, type, col, row, &w, &h, &branch, &stone);
    if (rule != SIMCORE_OK) {
        return rule;
    }
    simcore_site_t *store = build_store(world);
    if (!store) {
        return SIMCORE_ERR_SITE_NOT_FOUND;
    }
    /* Beide Prüfungen vor der ersten Änderung: ein Fehlschlag ist atomar. */
    store->lots[SIMCORE_RES_BRANCH] -= branch;
    store->lots[SIMCORE_RES_STONE] -= stone;

    uint32_t insert_at = 0;
    while (insert_at < world->room_count && world->rooms[insert_at].id < room_id) {
        ++insert_at;
    }
    if (insert_at < world->room_count) {
        memmove(&world->rooms[insert_at + 1], &world->rooms[insert_at],
                (size_t)(world->room_count - insert_at) * sizeof(simcore_room_t));
    }
    simcore_room_t *room = &world->rooms[insert_at];
    memset(room, 0, sizeof(*room));
    room->id = room_id;
    room->type = type;
    room->col = col;
    room->row = row;
    room->w = w;
    room->h = h;
    world->room_count++;
    room_mark(world, col, row, w, h, 1u);
    return SIMCORE_OK;
}

simcore_result_t simcore_get_room_count(const simcore_world_t *world, uint32_t *out_count) {
    if (!out_count) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) {
        return ready;
    }
    *out_count = world->room_count;
    return SIMCORE_OK;
}

simcore_result_t simcore_get_room(const simcore_world_t *world, uint32_t index,
                                  simcore_room_view_t *out_view) {
    if (!out_view) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) {
        return ready;
    }
    if (index >= world->room_count) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    const simcore_room_t *room = &world->rooms[index];
    out_view->id = room->id;
    out_view->type = room->type;
    out_view->col = room->col;
    out_view->row = room->row;
    out_view->width = room->w;
    out_view->height = room->h;
    return SIMCORE_OK;
}

simcore_result_t simcore_room_occupied(const simcore_world_t *world, int32_t col,
                                       int32_t row) {
    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) {
        return ready;
    }
    if (col < 0 || row < 0
        || col >= SIMCORE_REGION_FIELD_COLS || row >= SIMCORE_REGION_FIELD_ROWS) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    return world->occupied[row][col] ? SIMCORE_OK : SIMCORE_ERR_ROOM_BLOCKED;
}
