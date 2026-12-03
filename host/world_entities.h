#ifndef HOST_WORLD_ENTITIES_H_INCLUDED
#define HOST_WORLD_ENTITIES_H_INCLUDED

#include "raylib.h"
#include "simcore.h"
#include "assets.h"
#include "world_view.h"
#include "field_geometry.h"

#include <stdbool.h>
#include <stdint.h>

/* Ein Feld ist 32 Weltpunkte breit; die Kernkarte bleibt das Mass. */
#define WORLD_ENTITY_MAX 1024

typedef struct {
    const host_asset_t *asset;
    int frame;
    float foot_x;
    float foot_y;
    bool shadow;
    bool site;
    uint32_t site_id;
} world_entity_t;

/* Sammelt Staetten und Figuren, sortiert nach Fusslinie. Reine Anzeige. */
int world_entities_collect(host_world_view_t *view, simcore_world_t *world,
                           world_entity_t *entities, int max, float elapsed);

int world_entity_compare(const void *left, const void *right);

void world_draw_selection(const host_world_view_t *view, simcore_world_t *world);

#endif /* HOST_WORLD_ENTITIES_H_INCLUDED */
