/* Figuren fuer das Weltbild: Clip je Aktion und Richtung, Variante je Agent,
   LOD-Stufe nach Zoom. Reine Darstellung, kein Simzustand. */
#include "world_actors.h"
#include "world_rooms_view.h"

#include <math.h>
#include <stdio.h>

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
    /* Arbeitende Buerger richten die Darstellung zur Arbeitsstaette aus. */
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

/* M6.5: nah jede Figur, mittel jede zweite, fern jede achte. */
static int agent_lod_stride(float zoom) {
    if (zoom >= 1.0f) return 1;
    if (zoom >= 0.5f) return 2;
    return 8;
}

int world_actors_collect(host_world_view_t *view, simcore_world_t *world,
                         world_entity_t *entities, int count, int max,
                         float elapsed) {
    uint32_t citizens = 0;
    if (simcore_get_citizen_count(world, &citizens) != SIMCORE_OK) return count;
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
        /* Position aus der Kernroute; interpoliert wird nur der Bruchteil. */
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
           gezeichnet. Das ist Anzeige, keine Simpositionsaenderung. */
        if (view->camera.zoom <= HOST_ROOF_ZOOM
            && host_world_rooms_roof_at(world, agent.col, agent.row)) {
            view->roof_suppressed++;
            continue;
        }
        if (count >= max) break;
        world_entity_t entity = {
            asset,
            host_clip_frame(clip, elapsed + (float)agent.id * 0.23f),
            (col + 0.5f) * FIELD_WORLD,
            (row + 1.0f) * FIELD_WORLD,
            true,
            false,
            0,
        };
        entities[count++] = entity;
        view->agents_drawn++;
    }
    return count;
}
