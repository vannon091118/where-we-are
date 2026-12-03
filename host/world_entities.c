/* Staetten und Streuung als gezeichnete Entitaeten. Die Kernkarte liefert Ort,
   Spanne und Typ; der Host backt nichts nach und aendert keine Simposition. */
#include "world_entities.h"
#include "world_actors.h"

#include <math.h>
#include <string.h>

static const char *site_asset_id(uint32_t type) {
    switch (type) {
    case SIMCORE_SITE_TREE: return "tree";
    case SIMCORE_SITE_STONE_SCATTER: return "stone-scatter";
    case SIMCORE_SITE_BUSH: return "bush-berry";
    case SIMCORE_SITE_ORE_NODE: return "ore-node";
    case SIMCORE_SITE_COAL_NODE: return "coal-node";
    case SIMCORE_SITE_CLEAR_GROUND: return "clear-ground";
    case SIMCORE_SITE_FIELD: return "field";
    case SIMCORE_SITE_FIREPIT: return "firepit";
    case SIMCORE_SITE_STORE_TENT: return "store-tent";
    case SIMCORE_SITE_FORGE: return "forge";
    case SIMCORE_SITE_ENGINEERING_SHOP: return "engineering-shop";
    default: return NULL;
    }
}

/* Der vollstaendige Rasterscan laeuft nur bei Weltwechsel oder geaenderter Menge. */
static bool refresh_site_cache(host_world_view_t *view, simcore_world_t *world) {
    uint32_t core_count = 0;
    if (simcore_get_site_count(world, &core_count) != SIMCORE_OK
        || core_count > SIMCORE_MAX_SITES) {
        return false;
    }
    bool refresh = !view->site_cache_valid
        || view->site_cache_world != world
        || view->site_cache_count != core_count;
    if (!refresh) {
        for (uint32_t i = 0; i < view->site_cache_count; ++i) {
            uint32_t type = 0;
            int32_t x = 0, y = 0;
            if (simcore_get_site_info(world, view->site_cache_ids[i],
                                      &type, &x, &y) != SIMCORE_OK) {
                refresh = true;
                break;
            }
        }
    }
    if (!refresh) return true;

    uint32_t discovered[SIMCORE_MAX_SITES] = { 0 };
    uint32_t found = 0;
    for (int32_t row = 0; row < SIMCORE_REGION_FIELD_ROWS; ++row) {
        for (int32_t col = 0; col < SIMCORE_REGION_FIELD_COLS; ++col) {
            uint32_t id = 0;
            if (simcore_get_site_at(world, col, row, &id) != SIMCORE_OK || id == 0) {
                continue;
            }
            bool seen = false;
            for (uint32_t i = 0; i < found; ++i) {
                if (discovered[i] == id) { seen = true; break; }
            }
            if (seen) continue;
            if (found >= SIMCORE_MAX_SITES) return false;
            discovered[found++] = id;
        }
    }
    if (found != core_count) {
        view->site_cache_valid = false;
        return false;
    }
    memcpy(view->site_cache_ids, discovered, sizeof(discovered));
    view->site_cache_count = found;
    view->site_cache_world = world;
    view->site_cache_valid = true;
    return true;
}

int world_entity_compare(const void *left, const void *right) {
    const world_entity_t *a = (const world_entity_t *)left;
    const world_entity_t *b = (const world_entity_t *)right;
    if (a->foot_y < b->foot_y) return -1;
    if (a->foot_y > b->foot_y) return 1;
    if (a->foot_x < b->foot_x) return -1;
    if (a->foot_x > b->foot_x) return 1;
    return 0;
}

static int add_entity(world_entity_t *entities, int count, int max,
                      world_entity_t entity) {
    if (count >= max) return count;
    entities[count] = entity;
    return count + 1;
}

static int add_sites(host_world_view_t *view, simcore_world_t *world,
                     world_entity_t *entities, int count, int max, float elapsed) {
    if (!refresh_site_cache(view, world)) return count;
    for (uint32_t i = 0; i < view->site_cache_count; ++i) {
        uint32_t site_id = view->site_cache_ids[i];
        uint32_t type = 0;
        int32_t sx = 0, sy = 0;
        if (simcore_get_site_info(world, site_id, &type, &sx, &sy) != SIMCORE_OK) {
            continue;
        }
        if (type == SIMCORE_SITE_CLEAR_GROUND) continue;
        const char *asset_id = site_asset_id(type);
        if (!asset_id) continue;
        const host_asset_t *asset = host_asset_find(view->assets, asset_id);
        if (!asset) continue;
        int32_t span_x = 0, span_y = 0;
        if (simcore_get_site_span(world, site_id, &span_x, &span_y) != SIMCORE_OK) {
            continue;
        }
        world_entity_t entity = {
            asset,
            host_asset_frame(asset, elapsed + (float)site_id * 0.11f),
            ((float)sx + (float)span_x * 0.5f) * FIELD_WORLD,
            ((float)sy + (float)span_y) * FIELD_WORLD,
            span_y >= 1,
            true,
            site_id,
        };
        count = add_entity(entities, count, max, entity);
    }
    return count;
}

int world_entities_collect(host_world_view_t *view, simcore_world_t *world,
                           world_entity_t *entities, int max, float elapsed) {
    if (!view || !world || !entities || max <= 0) return 0;
    int count = add_sites(view, world, entities, 0, max, elapsed);
    return world_actors_collect(view, world, entities, count, max, elapsed);
}

void world_draw_selection(const host_world_view_t *view, simcore_world_t *world) {
    if (view->selected_site == 0) return;
    uint32_t type = 0;
    int32_t sx = 0, sy = 0, span_x = 0, span_y = 0;
    if (simcore_get_site_info(world, view->selected_site,
                              &type, &sx, &sy) != SIMCORE_OK
        || simcore_get_site_span(world, view->selected_site,
                                 &span_x, &span_y) != SIMCORE_OK) {
        return;
    }
    if (!site_asset_id(type)) return;
    Vector2 a = host_camera_world_to_view(
        &view->camera, (float)sx * FIELD_WORLD, (float)sy * FIELD_WORLD);
    Vector2 b = host_camera_world_to_view(
        &view->camera, (float)(sx + span_x) * FIELD_WORLD,
        (float)(sy + span_y) * FIELD_WORLD);
    DrawRectangleLines((int)floorf(a.x) - 1, (int)floorf(a.y) - 1,
                       (int)ceilf(b.x - a.x) + 2, (int)ceilf(b.y - a.y) + 2,
                       (Color){ 232, 196, 108, 255 });
}
