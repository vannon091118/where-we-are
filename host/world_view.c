/* P4-Weltbild. Die Karte kommt als materialisierte Kern-View; der Host backt
   sie chunkweise in Texturen und zeichnet Stätten, Streuung und Figuren nach
   Fusslinie. Kamera, Auswahl und Tageslicht sind Anzeigezustand. */
#include "world_view.h"
#include "world_chunks.h"
#include "world_rooms_view.h"
#include "world_hud.h"
#include "generated_content.h"
#include "view.h"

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

/* Stätten werden aus der Kernkarte ermittelt, nicht aus der Startaufstellung.
   Der vollständige Rasterscan läuft nur bei Weltwechsel oder geänderter Menge. */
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

static void add_sites(host_world_view_t *view, simcore_world_t *world,
                      world_entity_t *entities, int *count, float elapsed) {
    if (!refresh_site_cache(view, world)) return;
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
        add_entity(entities, count, entity);
    }
}

static const char *citizen_clip_action(int action) {
    switch (action) {
    case SIMCORE_CITIZEN_WORK: return "work";
    case SIMCORE_CITIZEN_TO_FOOD: return "walk";
    case SIMCORE_CITIZEN_EATING: return "eat";
    case SIMCORE_CITIZEN_TO_REST: return "walk";
    case SIMCORE_CITIZEN_RESTING: return "rest";
    case SIMCORE_CITIZEN_BLOCKED: return "idle";
    default: return "idle";
    }
}

static const char *citizen_clip_direction(const simcore_world_t *world,
                                           uint32_t citizen_index,
                                           const simcore_agent_view_t *agent) {
    if (!agent) return "south";
    switch (agent->dir) {
    case 1: return "north";
    case 2: return "east";
    case 3: return "south";
    case 4: return "west";
    default:
        break;
    }
    /* Arbeitende Bürger richten die Darstellung zur Arbeitsstätte aus. */
    if (world && agent->action == SIMCORE_CITIZEN_WORK) {
        simcore_citizen_view_t citizen = { 0 };
        uint32_t type = 0;
        int32_t sx = 0, sy = 0, span_x = 0, span_y = 0;
        if (simcore_get_citizen(world, citizen_index, &citizen) == SIMCORE_OK
            && citizen.workplace != 0
            && simcore_get_site_info(world, citizen.workplace,
                                     &type, &sx, &sy) == SIMCORE_OK
            && simcore_get_site_span(world, citizen.workplace,
                                     &span_x, &span_y) == SIMCORE_OK) {
            float dx = (float)sx + (float)span_x * 0.5f
                - ((float)agent->col + 0.5f);
            float dy = (float)sy + (float)span_y * 0.5f
                - ((float)agent->row + 0.5f);
            if (fabsf(dx) > fabsf(dy)) return dx > 0.0f ? "east" : "west";
            if (fabsf(dy) > 0.01f) return dy > 0.0f ? "south" : "north";
        }
    }
    return "south";
}

/* M6.5: LOD ist reine Anzeige; nah jede Figur, mittel jede zweite, fern jede achte. */
static int agent_lod_stride(float zoom) {
    if (zoom >= 1.0f) return 1;
    if (zoom >= 0.5f) return 2;
    return 8;
}

static void add_citizens(host_world_view_t *view, simcore_world_t *world,
                         world_entity_t *entities, int *count, float elapsed) {
    uint32_t citizens = 0;
    if (simcore_get_citizen_count(world, &citizens) != SIMCORE_OK) return;
    int stride = agent_lod_stride(view->camera.zoom);
    view->agent_lod_stride = stride;
    for (uint32_t i = 0; i < citizens && i < SIMCORE_MAX_CITIZENS; ++i) {
        simcore_agent_view_t agent = { 0 };
        if (simcore_get_agent(world, i, &agent) != SIMCORE_OK) continue;
        const host_clip_t *clip = host_clip_find(
            &view->clips, citizen_clip_action(agent.action),
            citizen_clip_direction(world, i, &agent));
        if (!clip) continue;
        const host_asset_t *asset = NULL;
        uint32_t variant = agent.id % 4u;
        if (variant != 0u) {
            char variant_id[HOST_ASSET_ID];
            int written = snprintf(variant_id, sizeof(variant_id), "%s-v%u",
                                   clip->asset, variant);
            if (written > 0 && (size_t)written < sizeof(variant_id)) {
                asset = host_asset_find(view->assets, variant_id);
            }
        }
        if (!asset) asset = host_asset_find(view->assets, clip->asset);
        if (!asset) continue;
        /* Position kommt aus der Kernroute; der Host interpoliert nur den
           Bruchteil zwischen zwei Kernfeldern. */
        float fraction = (float)agent.segment_milli / 1000.0f;
        float col = (float)agent.col
            + (float)(agent.next_col - agent.col) * fraction;
        float row = (float)agent.row
            + (float)(agent.next_row - agent.row) * fraction;
        Vector2 screen = host_camera_world_to_view(
            &view->camera, (col + 0.5f) * FIELD_WORLD,
            (row + 1.0f) * FIELD_WORLD);
        if (screen.x < -32.0f || screen.x > (float)HOST_VIEW_W + 32.0f
            || screen.y < -48.0f || screen.y > (float)HOST_VIEW_H + 48.0f) {
            continue;
        }
        view->agents_visible++;
        if ((i % (uint32_t)stride) != 0) continue;
        /* Im Fern-LOD ist das Dach solid: die Figur darunter wird nicht
           gezeichnet. Das ist Anzeige, keine Simpositionsänderung. */
        if (view->camera.zoom <= HOST_ROOF_ZOOM
            && host_world_rooms_roof_at(world, agent.col, agent.row)) {
            view->roof_suppressed++;
            continue;
        }
        world_entity_t entity = {
            asset,
            host_clip_frame(clip, elapsed + (float)agent.id * 0.23f),
            (col + 0.5f) * FIELD_WORLD,
            (row + 1.0f) * FIELD_WORLD,
            true,
            false,
            0,
        };
        if (add_entity(entities, count, entity)) view->agents_drawn++;
    }
}

static void draw_selection(const host_world_view_t *view,
                           simcore_world_t *world) {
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

bool host_world_view_init(host_world_view_t *view, const host_assets_t *assets) {
    if (!view || !assets) return false;
    memset(view, 0, sizeof(*view));
    view->assets = assets;
    host_clips_from_content(&view->clips);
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
    view->roof_suppressed = 0;
    view->roofs_after_actors = true;
    view->agents_visible = 0;
    view->agents_drawn = 0;
    host_world_chunks_ensure(view, &field, world);

    BeginTextureMode(view->target);
    ClearBackground((Color){ 12, 18, 22, 255 });
    host_world_chunks_draw(view);
    host_world_chunks_draw_animated(view, &field, elapsed_seconds);
    /* Reihenfolge M5.3: Grundriss, Figuren, danach das Dach. Die Preview
       zeichnet Dächer vor Actors; das ist der Fehler, nicht die Regel. */
    host_world_rooms_draw(view, world);

    static world_entity_t entities[WORLD_ENTITY_MAX];
    int count = 0;
    add_sites(view, world, entities, &count, elapsed_seconds);
    add_citizens(view, world, entities, &count, elapsed_seconds);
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
    host_world_rooms_draw_roofs(view, world);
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
    host_world_hud_draw(view, world);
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

void host_world_view_input(host_world_view_t *view, host_layout_t layout) {
    if (!view) return;
    float wheel = host_input_wheel();
    if (wheel != 0.0f) {
        Vector2 virtual_mouse = { (float)HOST_VIEW_W * 0.5f,
                                  (float)HOST_VIEW_H * 0.5f };
        host_screen_to_virtual(host_input_mouse(), layout, &virtual_mouse);
        Vector2 anchor = host_camera_view_to_world(&view->camera, virtual_mouse);
        host_camera_zoom(&view->camera, wheel * 0.20f, anchor.x, anchor.y);
    }

    /* Pan in Weltpunkten, bezogen auf die sichtbare Breite: bei hohem Zoom
       wird die Schrittweite kleiner, die Bewegung bleibt gleich schnell. */
    float scale = host_camera_vpx_per_world(&view->camera);
    if (scale <= 0.0f) return;
    float step = (350.0f / scale) * host_input_frame_time();
    if (host_input_key_down(KEY_LEFT) || host_input_key_down(KEY_A)) host_camera_pan(&view->camera, -step, 0.0f);
    if (host_input_key_down(KEY_RIGHT) || host_input_key_down(KEY_D)) host_camera_pan(&view->camera, step, 0.0f);
    if (host_input_key_down(KEY_UP) || host_input_key_down(KEY_W)) host_camera_pan(&view->camera, 0.0f, -step);
    if (host_input_key_down(KEY_DOWN) || host_input_key_down(KEY_S)) host_camera_pan(&view->camera, 0.0f, step);
}
