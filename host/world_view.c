/* P4-Weltbild. Die Karte kommt als materialisierte Kern-View; der Host backt
   sie chunkweise in Texturen und zeichnet Stätten, Streuung und Figuren nach
   Fusslinie. Kamera, Auswahl und Tageslicht sind Anzeigezustand. */
#include "world_view.h"
#include "world_chunks.h"
#include "generated_content.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define WORLD_ENTITY_MAX 1024
#define FIELD_WORLD 32.0f

typedef struct {
    const host_asset_t *asset;
    int frame;
    float foot_x;
    float foot_y;
    bool shadow;
    bool site;
    uint32_t site_id;
} world_entity_t;

static uint32_t mix(uint32_t x, uint32_t y, uint32_t salt) {
    uint32_t h = x * 374761393u + y * 668265263u + salt * 2246822519u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}

static void site_key(const char *type_key, char *out, size_t cap) {
    size_t index = 0;
    if (!cap) return;
    for (; type_key && type_key[index] && index + 1 < cap; ++index) {
        out[index] = type_key[index] == '_' ? '-' : type_key[index];
    }
    out[index] = '\0';
}

static const char *scatter_asset(uint8_t type, int32_t x, int32_t y,
                                 bool *shadow) {
    uint32_t h = mix((uint32_t)x, (uint32_t)y, 91);
    *shadow = false;
    if (type == SIMCORE_FIELD_FOREST) {
        if (h % 7u == 0u) {
            *shadow = true;
            return (h & 1u) ? "tree" : "tree-pine";
        }
        return NULL;
    }
    if (type == SIMCORE_FIELD_GRASS || type == SIMCORE_FIELD_GRASS_TUFT
        || type == SIMCORE_FIELD_GRASS_DRY) {
        if (h % 97u == 0u) {
            *shadow = true;
            return (h & 1u) ? "tree" : "tree-pine";
        }
        if (h % 83u == 0u) return "bush";
        if (h % 151u == 0u) return "stone-scatter";
        return NULL;
    }
    if (type == SIMCORE_FIELD_SAND || type == SIMCORE_FIELD_SHORE_N
        || type == SIMCORE_FIELD_SHORE_E || type == SIMCORE_FIELD_SHORE_S
        || type == SIMCORE_FIELD_SHORE_W) {
        if (h % 61u == 0u) return "reed";
    }
    return NULL;
}

static int compare_entity(const void *left, const void *right) {
    const world_entity_t *a = (const world_entity_t *)left;
    const world_entity_t *b = (const world_entity_t *)right;
    if (a->foot_y < b->foot_y) return -1;
    if (a->foot_y > b->foot_y) return 1;
    if (a->foot_x < b->foot_x) return -1;
    if (a->foot_x > b->foot_x) return 1;
    return 0;
}

static bool add_entity(world_entity_t *entities, int *count,
                       world_entity_t entity) {
    if (*count >= WORLD_ENTITY_MAX) return false;
    entities[*count] = entity;
    (*count)++;
    return true;
}

static void mark_sites(uint8_t mask[SIMCORE_REGION_FIELD_ROWS]
                                [SIMCORE_REGION_FIELD_COLS]) {
    memset(mask, 0, SIMCORE_REGION_FIELD_ROWS * SIMCORE_REGION_FIELD_COLS);
}

static const char *site_type_key(uint32_t type) {
    for (size_t i = 0; i < HOST_SITE_COUNT; ++i) {
        if ((uint32_t)HOST_SITES[i].type == type) return HOST_SITES[i].type_key;
    }
    return NULL;
}

static void add_sites(host_world_view_t *view, simcore_world_t *world,
                      world_entity_t *entities, int *count,
                      uint8_t mask[SIMCORE_REGION_FIELD_ROWS]
                                [SIMCORE_REGION_FIELD_COLS],
                      float elapsed) {
    for (size_t i = 0; i < HOST_SITE_COUNT; ++i) {
        uint32_t type = 0;
        int32_t sx = 0, sy = 0;
        if (simcore_get_site_info(world, HOST_SITES[i].id, &type, &sx, &sy)
            != SIMCORE_OK) {
            continue;
        }
        const char *key_name = site_type_key(type);
        if (!key_name) continue;
        char key[40];
        site_key(key_name, key, sizeof(key));
        const host_asset_t *asset = host_asset_find(view->assets, key);
        if (!asset) continue;
        int span_x = asset->frame_w >= 32 ? 2 : 1;
        int span_y = asset->frame_h >= 32 ? 2 : 1;
        for (int y = sy - 1; y <= sy + span_y; ++y) {
            for (int x = sx - 1; x <= sx + span_x; ++x) {
                if (x >= 0 && y >= 0 && x < SIMCORE_REGION_FIELD_COLS
                    && y < SIMCORE_REGION_FIELD_ROWS) {
                    mask[y][x] = 1;
                }
            }
        }
        if (strcmp(key_name, "clear_ground") == 0) continue;
        world_entity_t entity = {
            asset,
            host_asset_frame(asset, elapsed + (float)i * 0.11f),
            ((float)sx + (float)span_x * 0.5f) * FIELD_WORLD,
            ((float)sy + (float)span_y) * FIELD_WORLD,
            span_y >= 1,
            true,
            HOST_SITES[i].id,
        };
        add_entity(entities, count, entity);
    }
}

static const char *citizen_asset(int action) {
    switch (action) {
    case SIMCORE_CITIZEN_WORK: return "human-worker-carry";
    case SIMCORE_CITIZEN_TO_FOOD: return "human-worker-walk";
    case SIMCORE_CITIZEN_EATING: return "human-worker-eat";
    case SIMCORE_CITIZEN_TO_REST: return "human-worker-walk";
    case SIMCORE_CITIZEN_RESTING: return "human-worker-rest";
    default: return "human-worker-idle";
    }
}

static void add_citizens(host_world_view_t *view, simcore_world_t *world,
                         world_entity_t *entities, int *count,
                         const simcore_field_view_t *field, float elapsed) {
    static const float spots[][2] = {
        {2.2f, 2.4f}, {0.9f, 2.9f}, {3.1f, 2.7f}, {1.5f, 1.4f}, {2.7f, 3.3f}
    };
    uint32_t citizens = 0;
    if (simcore_get_citizen_count(world, &citizens) != SIMCORE_OK) return;
    for (uint32_t i = 0; i < citizens && i < 5; ++i) {
        simcore_citizen_view_t citizen = { 0 };
        if (simcore_get_citizen(world, i, &citizen) != SIMCORE_OK) continue;
        const host_asset_t *asset =
            host_asset_find(view->assets, citizen_asset(citizen.action));
        if (!asset) continue;
        world_entity_t entity = {
            asset,
            host_asset_frame(asset, elapsed + (float)i * 0.23f),
            ((float)field->settlement_x + spots[i][0]) * FIELD_WORLD,
            ((float)field->settlement_y + spots[i][1]) * FIELD_WORLD,
            true,
            false,
            0,
        };
        add_entity(entities, count, entity);
    }
}

static void add_scatter(host_world_view_t *view, world_entity_t *entities,
                        int *count,
                        const uint8_t mask[SIMCORE_REGION_FIELD_ROWS]
                                         [SIMCORE_REGION_FIELD_COLS],
                        const simcore_field_view_t *field) {
    Rectangle bounds = host_camera_world_bounds(&view->camera);
    int x0 = (int)floorf(bounds.x / FIELD_WORLD) - 1;
    int y0 = (int)floorf(bounds.y / FIELD_WORLD) - 1;
    int x1 = (int)floorf((bounds.x + bounds.width) / FIELD_WORLD) + 1;
    int y1 = (int)floorf((bounds.y + bounds.height) / FIELD_WORLD) + 1;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 >= field->width) x1 = field->width - 1;
    if (y1 >= field->height) y1 = field->height - 1;
    for (int y = y0; y <= y1; ++y) {
        for (int x = x0; x <= x1; ++x) {
            if (mask[y][x]) continue;
            bool shadow = false;
            const char *key = scatter_asset(
                field->cells[y * field->width + x], x, y, &shadow);
            if (!key) continue;
            const host_asset_t *asset = host_asset_find(view->assets, key);
            if (!asset) continue;
            uint32_t h = mix((uint32_t)x, (uint32_t)y, 155);
            float jitter_x = ((float)(h & 255u) / 255.0f - 0.5f) * 10.0f;
            float jitter_y = ((float)((h >> 8) & 255u) / 255.0f - 0.5f) * 6.0f;
            world_entity_t entity = {
                asset,
                0,
                ((float)x + 0.5f) * FIELD_WORLD + jitter_x,
                ((float)y + 0.95f) * FIELD_WORLD + jitter_y,
                shadow,
                false,
                0,
            };
            if (!add_entity(entities, count, entity)) return;
        }
    }
}

static void draw_selection(const host_world_view_t *view,
                           simcore_world_t *world) {
    if (view->selected_site == 0) return;
    for (size_t i = 0; i < HOST_SITE_COUNT; ++i) {
        if (HOST_SITES[i].id != view->selected_site) continue;
        uint32_t type = 0;
        int32_t sx = 0, sy = 0;
        if (simcore_get_site_info(world, HOST_SITES[i].id, &type, &sx, &sy)
            != SIMCORE_OK) return;
        const char *key_name = site_type_key(type);
        if (!key_name) return;
        char key[40];
        site_key(key_name, key, sizeof(key));
        const host_asset_t *asset = host_asset_find(view->assets, key);
        int span_x = asset && asset->frame_w >= 32 ? 2 : 1;
        int span_y = asset && asset->frame_h >= 32 ? 2 : 1;
        Vector2 a = host_camera_world_to_view(
            &view->camera, (float)sx * FIELD_WORLD,
            (float)sy * FIELD_WORLD);
        Vector2 b = host_camera_world_to_view(
            &view->camera, (float)(sx + span_x) * FIELD_WORLD,
            (float)(sy + span_y) * FIELD_WORLD);
        DrawRectangleLines((int)floorf(a.x) - 1, (int)floorf(a.y) - 1,
                           (int)ceilf(b.x - a.x) + 2, (int)ceilf(b.y - a.y) + 2,
                           (Color){ 232, 196, 108, 255 });
    }
}

bool host_world_view_init(host_world_view_t *view, const host_assets_t *assets) {
    if (!view || !assets) return false;
    memset(view, 0, sizeof(*view));
    view->assets = assets;
    view->light_phase = 0.5f;
    view->target = LoadRenderTexture(HOST_VIEW_W, HOST_VIEW_H);
    if (view->target.texture.id == 0) return false;
    SetTextureFilter(view->target.texture, TEXTURE_FILTER_POINT);
    return true;
}

void host_world_view_unload(host_world_view_t *view) {
    if (!view) return;
    for (int y = 0; y < HOST_CHUNK_ROWS; ++y) {
        for (int x = 0; x < HOST_CHUNK_COLS; ++x) {
            if (view->chunk_ready[y][x]) {
                UnloadRenderTexture(view->chunks[y][x]);
            }
        }
    }
    if (view->target.texture.id != 0) UnloadRenderTexture(view->target);
    memset(view, 0, sizeof(*view));
}

void host_world_view_draw(host_world_view_t *view, simcore_world_t *world,
                          float elapsed_seconds) {
    if (!view || !world) return;
    simcore_field_view_t field = { 0 };
    if (simcore_get_field_terrain(world, &field) != SIMCORE_OK) return;
    host_world_chunks_ensure(view, &field);

    BeginTextureMode(view->target);
    ClearBackground((Color){ 12, 18, 22, 255 });
    host_world_chunks_draw(view);
    host_world_chunks_draw_animated(view, &field, elapsed_seconds);

    static world_entity_t entities[WORLD_ENTITY_MAX];
    static uint8_t mask[SIMCORE_REGION_FIELD_ROWS][SIMCORE_REGION_FIELD_COLS];
    int count = 0;
    mark_sites(mask);
    add_sites(view, world, entities, &count, mask, elapsed_seconds);
    add_citizens(view, world, entities, &count, &field, elapsed_seconds);
    add_scatter(view, entities, &count, mask, &field);
    qsort(entities, (size_t)count, sizeof(entities[0]), compare_entity);

    float scale = view->camera.zoom;
    for (int i = 0; i < count; ++i) {
        if (!entities[i].shadow) continue;
        Vector2 at = host_camera_world_to_view(&view->camera,
                                               entities[i].foot_x,
                                               entities[i].foot_y);
        host_asset_draw_shadow_f(view->assets, entities[i].asset,
                                 entities[i].frame, floorf(at.x), floorf(at.y),
                                 scale);
    }
    for (int i = 0; i < count; ++i) {
        Vector2 at = host_camera_world_to_view(&view->camera,
                                               entities[i].foot_x,
                                               entities[i].foot_y);
        host_asset_draw_foot_f(view->assets, entities[i].asset,
                               entities[i].frame, floorf(at.x), floorf(at.y),
                               scale, WHITE);
    }
    draw_selection(view, world);

    float phase = view->light_phase;
    if (phase < 0.0f) phase = 0.0f;
    if (phase > 1.0f) phase = 1.0f;
    float daylight = 0.5f - 0.5f * cosf(phase * 6.2831853f);
    int alpha = (int)((1.0f - daylight) * 120.0f);
    if (alpha > 0) {
        DrawRectangle(0, 0, HOST_VIEW_W, HOST_VIEW_H,
                      (Color){ 10, 16, 38, (unsigned char)alpha });
    }
    EndTextureMode();
}

void host_world_view_present(const host_world_view_t *view, host_layout_t layout) {
    if (!view) return;
    host_present(view->target, layout);
}

uint32_t host_world_view_pick(host_world_view_t *view, simcore_world_t *world,
                              Vector2 view_point) {
    view->selected_site = 0;
    Vector2 world_point = host_camera_view_to_world(&view->camera, view_point);
    int32_t col = (int32_t)floorf(world_point.x / FIELD_WORLD);
    int32_t row = (int32_t)floorf(world_point.y / FIELD_WORLD);
    uint32_t site = 0;
    if (simcore_get_site_at(world, col, row, &site) == SIMCORE_OK) {
        view->selected_site = site;
        return site;
    }
    return 0;
}
