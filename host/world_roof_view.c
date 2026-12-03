/* M5.3: Dächer aus Kern-Raum-Views als Fläche, First und Traufe zeichnen.
   Die Konstruktion folgt preview/lib/rooms.js; Größe, Feld und Typ kommen
   aus dem Kern. */
#include "world_rooms_view.h"
#include "assets.h"
#include "field_geometry.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    const char *field;
    const char *ridge;
    const char *eave;
    int32_t first[3];
    int32_t eave_color[3];
} roof_style_t;

static const roof_style_t *roof_style(int32_t type) {
    static const roof_style_t straw = {
        "dach-stroh", "dach-stroh-first", "dach-stroh-traufe",
        { 160, 100, 56 }, { 26, 22, 18 }
    };
    static const roof_style_t tile = {
        "dach-ziegel", "dach-ziegel-first", "dach-ziegel-traufe",
        { 26, 22, 18 }, { 26, 22, 18 }
    };
    static const roof_style_t shingle = {
        "dach-schindel", "dach-schindel-first", "dach-schindel-traufe",
        { 26, 22, 18 }, { 26, 22, 18 }
    };
    if (type == SIMCORE_ROOM_HOUSE) return &straw;
    if (type == SIMCORE_ROOM_WORKSHOP) return &tile;
    if (type == SIMCORE_ROOM_STORAGE) return &shingle;
    return NULL;
}

static const char *roof_asset(int32_t type) {
    const roof_style_t *style = roof_style(type);
    return style ? style->field : NULL;
}

bool host_world_rooms_roof_plan(const simcore_room_view_t *room,
                                host_roof_plan_t *out) {
    if (!room || !out || !roof_style(room->type)) return false;
    out->gable = room->type != SIMCORE_ROOM_STORAGE;
    out->horizontal = room->width >= room->height;
    out->depth = out->horizontal ? room->height : room->width;
    out->ridge = out->gable ? (out->depth - 1) / 2 : -1;
    return out->depth > 0;
}

static void draw_asset_turned(host_world_view_t *view, const char *key,
                              int32_t col, int32_t row, float scale,
                              int quarter_turns) {
    const host_asset_t *asset = host_asset_find(view->assets, key);
    if (!asset) return;
    Vector2 at = host_camera_world_to_view(
        &view->camera, (float)col * FIELD_WORLD, (float)row * FIELD_WORLD);
    float width = (float)asset->frame_w * scale;
    float height = (float)asset->frame_h * scale;
    if (width <= 0.0f || height <= 0.0f) return;
    Rectangle source = { (float)asset->x, (float)asset->y,
                         (float)asset->frame_w, (float)asset->frame_h };
    Rectangle dest = { floorf(at.x) + width * 0.5f,
                       floorf(at.y) + height * 0.5f, width, height };
    DrawTexturePro(view->assets->texture, source, dest,
                   (Vector2){ width * 0.5f, height * 0.5f },
                   90.0f * (float)quarter_turns, WHITE);
}

static void draw_roof_mark(host_world_view_t *view, int32_t col, int32_t row,
                           bool horizontal, const int32_t color[3]) {
    Vector2 at = host_camera_world_to_view(
        &view->camera, (float)col * FIELD_WORLD, (float)row * FIELD_WORLD);
    int32_t length = (int32_t)ceilf(FIELD_WORLD
        * host_camera_vpx_per_world(&view->camera));
    if (length <= 0) return;
    if (horizontal) {
        DrawRectangle((int32_t)floorf(at.x), (int32_t)floorf(at.y), length, 1,
                      (Color){ (unsigned char)color[0],
                               (unsigned char)color[1],
                               (unsigned char)color[2], 255 });
    } else {
        DrawRectangle((int32_t)floorf(at.x), (int32_t)floorf(at.y), 1, length,
                      (Color){ (unsigned char)color[0],
                               (unsigned char)color[1],
                               (unsigned char)color[2], 255 });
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
        host_roof_plan_t plan;
        const roof_style_t *style = roof_style(room.type);
        if (!style || !host_world_rooms_roof_plan(&room, &plan)) continue;
        for (int32_t y = 0; y < room.height; ++y) {
            for (int32_t x = 0; x < room.width; ++x) {
                int32_t along = plan.horizontal ? y : x;
                const char *key = style->field;
                int turn = 0;
                if (plan.gable && along == plan.ridge) {
                    key = style->ridge;
                    turn = plan.horizontal ? 0 : 1;
                } else if (plan.gable && along == 0) {
                    key = style->eave;
                    turn = plan.horizontal ? 2 : 1;
                } else if (along == plan.depth - 1) {
                    key = style->eave;
                    turn = plan.horizontal ? 0 : 3;
                }
                draw_asset_turned(view, key, room.col + x, room.row + y,
                                  view->camera.zoom, turn);
                if (key != style->field) {
                    const int32_t *mark = key == style->ridge
                        ? style->first : style->eave_color;
                    draw_roof_mark(view, room.col + x, room.row + y,
                                   plan.horizontal, mark);
                }
            }
        }
        if (room.type == SIMCORE_ROOM_STORAGE) {
            /* Die Luke sitzt mittig auf dem Schindeldach. */
            draw_asset_turned(view, "dach-luke",
                              room.col + room.width / 2,
                              room.row + room.height / 2,
                              view->camera.zoom, 0);
        } else if (room.type == SIMCORE_ROOM_HOUSE
                   || room.type == SIMCORE_ROOM_WORKSHOP) {
            /* Ein Schornstein sitzt nahe dem hinteren Firstende. */
            int32_t chimney_col = plan.horizontal
                ? room.col + room.width - 2
                : room.col + plan.ridge;
            int32_t chimney_row = plan.horizontal
                ? room.row + plan.ridge
                : room.row + room.height - 2;
            draw_asset_turned(view, "dach-schornstein",
                              chimney_col, chimney_row,
                              view->camera.zoom, 0);
        }
    }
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

static void add_roof_rect(const host_world_view_t *view, host_layout_t layout,
                          int32_t col, int32_t row, int32_t width,
                          int32_t height, int32_t red, int32_t green,
                          int32_t blue, host_roof_rect_t *rects, int *count) {
    if (!view || !rects || !count || *count >= HOST_ROOF_RECTS) return;
    Vector2 top = host_camera_world_to_view(
        &view->camera, (float)col * FIELD_WORLD, (float)row * FIELD_WORLD);
    Vector2 bottom = host_camera_world_to_view(
        &view->camera, (float)(col + width) * FIELD_WORLD,
        (float)(row + height) * FIELD_WORLD);
    int32_t x = layout.x + (int32_t)floorf(top.x * (float)layout.scale);
    int32_t y = layout.y + (int32_t)floorf(top.y * (float)layout.scale);
    int32_t w = (int32_t)ceilf((bottom.x - top.x) * (float)layout.scale);
    int32_t h = (int32_t)ceilf((bottom.y - top.y) * (float)layout.scale);
    if (w <= 0 || h <= 0) return;
    host_roof_rect_t *out = &rects[*count];
    out->x = x; out->y = y; out->w = w; out->h = h;
    out->color[0] = red; out->color[1] = green; out->color[2] = blue;
    ++*count;
}

bool host_world_rooms_roof_evidence(const simcore_world_t *world,
                                    const host_camera_t *camera,
                                    host_layout_t layout,
                                    host_roof_evidence_t *out) {
    if (!world || !camera || !out) return false;
    memset(out, 0, sizeof(*out));
    uint32_t count = 0;
    if (simcore_get_room_count(world, &count) != SIMCORE_OK) return false;
    host_world_view_t view = { 0 };
    view.camera = *camera;
    for (uint32_t i = 0; i < count; ++i) {
        simcore_room_view_t room = { 0 };
        if (simcore_get_room(world, i, &room) != SIMCORE_OK) continue;
        host_roof_plan_t plan;
        const roof_style_t *style = roof_style(room.type);
        if (!style || !host_world_rooms_roof_plan(&room, &plan)) continue;
        const int32_t *first = style->first;
        const int32_t *eave = style->eave_color;
        if (plan.gable) {
            if (plan.horizontal) {
                add_roof_rect(&view, layout, room.col, room.row + plan.ridge,
                              room.width, 1, first[0], first[1], first[2],
                              out->first, &out->first_count);
                add_roof_rect(&view, layout, room.col, room.row, room.width,
                              1, eave[0], eave[1], eave[2], out->eave,
                              &out->eave_count);
                add_roof_rect(&view, layout, room.col,
                              room.row + plan.depth - 1, room.width, 1,
                              eave[0], eave[1], eave[2], out->eave,
                              &out->eave_count);
            } else {
                add_roof_rect(&view, layout, room.col + plan.ridge, room.row,
                              1, room.height, first[0], first[1], first[2],
                              out->first, &out->first_count);
                add_roof_rect(&view, layout, room.col, room.row, 1,
                              room.height, eave[0], eave[1], eave[2],
                              out->eave, &out->eave_count);
                add_roof_rect(&view, layout, room.col + plan.depth - 1,
                              room.row, 1, room.height, eave[0], eave[1],
                              eave[2], out->eave, &out->eave_count);
            }
        } else if (plan.horizontal) {
            add_roof_rect(&view, layout, room.col, room.row + plan.depth - 1,
                          room.width, 1, eave[0], eave[1], eave[2], out->eave,
                          &out->eave_count);
        } else {
            add_roof_rect(&view, layout, room.col + plan.depth - 1, room.row,
                          1, room.height, eave[0], eave[1], eave[2], out->eave,
                          &out->eave_count);
        }
    }
    return true;
}

void host_roof_evidence_write(FILE *file,
                              const host_roof_evidence_t *evidence) {
    if (!file || !evidence) return;
    fprintf(file, "  \"roofConstruction\": {\"canvas\": \"480x270\",\n"
                  "    \"firstRects\": [");
    for (int i = 0; i < evidence->first_count; ++i) {
        const host_roof_rect_t *r = &evidence->first[i];
        fprintf(file, "%s{\"rect\":[%d,%d,%d,%d],\"color\":[%d,%d,%d]}",
                i ? "," : "", r->x, r->y, r->w, r->h, r->color[0],
                r->color[1], r->color[2]);
    }
    fprintf(file, "],\n    \"eaveRects\": [");
    for (int i = 0; i < evidence->eave_count; ++i) {
        const host_roof_rect_t *r = &evidence->eave[i];
        fprintf(file, "%s{\"rect\":[%d,%d,%d,%d],\"color\":[%d,%d,%d]}",
                i ? "," : "", r->x, r->y, r->w, r->h, r->color[0],
                r->color[1], r->color[2]);
    }
    fprintf(file, "]\n  },\n");
}
