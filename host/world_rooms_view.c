/* M5.3: Räume aus simcore_get_room als Boden, Wand, Tür und Dach zeichnen.
   Das Verhalten folgt preview/lib/rooms.js; Größe, Feld und Typ kommen aus dem Kern. */
#include "world_rooms_view.h"
#include "assets.h"

#include <math.h>

#define FIELD_WORLD 32.0f

static const char *floor_asset(int32_t type, int32_t x, int32_t y) {
    if (type == SIMCORE_ROOM_ROAD) return "raum-weg";
    if (type == SIMCORE_ROOM_FIELD) {
        return ((x + y) & 1) ? "karte-acker-2" : "karte-acker-1";
    }
    if (type == SIMCORE_ROOM_WORKSHOP) return "raum-boden-stein";
    return "raum-boden";
}

static const char *roof_asset(int32_t type) {
    if (type == SIMCORE_ROOM_HOUSE) return "dach-stroh";
    if (type == SIMCORE_ROOM_WORKSHOP) return "dach-ziegel";
    if (type == SIMCORE_ROOM_STORAGE) return "dach-schindel";
    return NULL;
}

static void draw_asset(host_world_view_t *view, const char *key,
                       int32_t col, int32_t row, float scale) {
    const host_asset_t *asset = host_asset_find(view->assets, key);
    if (!asset) return;
    Vector2 at = host_camera_world_to_view(
        &view->camera, (float)col * FIELD_WORLD, (float)row * FIELD_WORLD);
    host_asset_draw_f(view->assets, asset, 0, floorf(at.x), floorf(at.y),
                      scale, WHITE);
}

static void draw_room(host_world_view_t *view, const simcore_room_view_t *room,
                      float scale) {
    for (int32_t y = 0; y < room->height; ++y) {
        for (int32_t x = 0; x < room->width; ++x) {
            draw_asset(view, floor_asset(room->type, room->col + x,
                                          room->row + y),
                       room->col + x, room->row + y, scale);
        }
    }
    if (room->type == SIMCORE_ROOM_ROAD) return;

    if (room->type == SIMCORE_ROOM_FIELD) {
        for (int32_t y = 0; y < room->height; ++y) {
            for (int32_t x = 0; x < room->width; ++x) {
                bool edge_x = x == 0 || x == room->width - 1;
                bool edge_y = y == 0 || y == room->height - 1;
                if (edge_x || edge_y) {
                    draw_asset(view, "raum-zaun", room->col + x,
                               room->row + y, scale);
                }
            }
        }
        return;
    }

    int32_t door_x = room->col + room->width / 2;
    for (int32_t y = 0; y < room->height; ++y) {
        for (int32_t x = 0; x < room->width; ++x) {
            int32_t gx = room->col + x;
            int32_t gy = room->row + y;
            if (y == 0) draw_asset(view, "raum-wand-n", gx, gy, scale);
            if (y == room->height - 1) {
                draw_asset(view, x == door_x - room->col ? "raum-tuer"
                                                          : "raum-wand-s",
                           gx, gy, scale);
            }
            if (x == 0) draw_asset(view, "raum-wand-w", gx, gy, scale);
            if (x == room->width - 1) {
                draw_asset(view, "raum-wand-e", gx, gy, scale);
            }
            if ((x == 0 || x == room->width - 1)
                && (y == 0 || y == room->height - 1)) {
                draw_asset(view, "raum-wand-ecke", gx, gy, scale);
            }
        }
    }
}

void host_world_rooms_draw(host_world_view_t *view, simcore_world_t *world) {
    if (!view || !world) return;
    uint32_t count = 0;
    if (simcore_get_room_count(world, &count) != SIMCORE_OK) return;
    for (uint32_t i = 0; i < count; ++i) {
        simcore_room_view_t room = { 0 };
        if (simcore_get_room(world, i, &room) != SIMCORE_OK) continue;
        draw_room(view, &room, view->camera.zoom);
    }
}

void host_world_rooms_draw_roofs(host_world_view_t *view,
                                 simcore_world_t *world) {
    if (!view || !world || view->camera.zoom > HOST_ROOF_ZOOM) return;
    uint32_t count = 0;
    if (simcore_get_room_count(world, &count) != SIMCORE_OK) return;
    for (uint32_t i = 0; i < count; ++i) {
        simcore_room_view_t room = { 0 };
        if (simcore_get_room(world, i, &room) != SIMCORE_OK) continue;
        const char *roof = roof_asset(room.type);
        if (!roof) continue;
        for (int32_t y = 0; y < room.height; ++y) {
            for (int32_t x = 0; x < room.width; ++x) {
                draw_asset(view, roof, room.col + x, room.row + y,
                           view->camera.zoom);
            }
        }
    }
}

uint32_t host_world_rooms_pick(const simcore_world_t *world,
                               int32_t col, int32_t row) {
    if (!world) return 0;
    if (simcore_room_occupied(world, col, row) != SIMCORE_OK) return 0;
    uint32_t count = 0;
    if (simcore_get_room_count(world, &count) != SIMCORE_OK) return 0;
    for (uint32_t i = 0; i < count; ++i) {
        simcore_room_view_t room = { 0 };
        if (simcore_get_room(world, i, &room) != SIMCORE_OK) continue;
        if (col >= room.col && col < room.col + room.width
            && row >= room.row && row < room.row + room.height) {
            return room.id;
        }
    }
    return 0;
}

bool host_world_rooms_roof_at(const simcore_world_t *world,
                              int32_t col, int32_t row) {
    if (!world) return false;
    if (simcore_room_occupied(world, col, row) != SIMCORE_OK) return false;
    uint32_t count = 0;
    if (simcore_get_room_count(world, &count) != SIMCORE_OK) return false;
    for (uint32_t i = 0; i < count; ++i) {
        simcore_room_view_t room = { 0 };
        if (simcore_get_room(world, i, &room) != SIMCORE_OK) continue;
        if (col < room.col || col >= room.col + room.width
            || row < room.row || row >= room.row + room.height) continue;
        if (roof_asset(room.type)) return true;
    }
    return false;
}
