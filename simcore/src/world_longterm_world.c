/* Globale Weltlagen der Langzeit-Welt.
   Eine Seuche trifft alle Regionen, ein Aufschwung füllt Vorräte und trägt
   Bevölkerung. Die Lage wird vor Wetter, Arbeit und Handel angewendet, damit
   die folgenden Module dieselbe veränderte Welt sehen. Kein Kalender: die
   Ziehung hängt an Seed und absoluter Jahreszahl. */
#include "world_longterm_internal.h"
#include "world_regions.h"

void world_lt_world_events(simcore_world_t *world, uint32_t year,
                           simcore_longterm_view_t *view) {
    /* Ein Fenster, höchstens eine Lage: sonst wäre eine Seuche 19 Jahre lang
       jedes Jahr dieselbe Seuche. Der Wurf wählt das Fenster, das Jahr bleibt
       der Auslöser. */
    if (year % 19u != 0u
        || world_pick(world->seed, year / 19u, LT_SALT_WORLD_EVENT) % 100u >= 30u) {
        return;
    }
    uint32_t kind = world_pick(world->seed, year * 3u + 1u, LT_SALT_WORLD_KIND) % 2u;
    view->world_events += 1u;
    for (uint32_t i = 0; i < SIMCORE_MAX_REGIONS; ++i) {
        simcore_region_t *region = &world->regions[i];
        uint32_t roll = world_pick(world->seed, year * 41u + i, LT_SALT_WORLD_EFFECT);
        if (kind == 0u) {
            /* Seuche: Menschen und Vorräte fallen, die Region bleibt bestehen. */
            uint32_t loss = 2u + roll % 6u;
            region->population -= region->population * loss / 100u;
            world_lt_clamp_population(region);
            world_lt_add_resource(&region->food, -(int32_t)(2u + roll % 4u));
            world_lt_add_resource(&region->wood, -(int32_t)(1u + roll % 2u));
            world_lt_add_resource(&region->stone, -(int32_t)(1u + roll % 2u));
            world_lt_add_resource(&region->ore, -(int32_t)(1u + roll % 2u));
        } else {
            /* Aufschwung: Vorräte füllen sich, die Bevölkerung wächst leicht. */
            world_lt_add_resource(&region->food, (int32_t)(3u + roll % 6u));
            world_lt_add_resource(&region->wood, (int32_t)(1u + roll % 3u));
            world_lt_add_resource(&region->stone, (int32_t)(1u + roll % 3u));
            world_lt_add_resource(&region->ore, (int32_t)(1u + roll % 3u));
            region->population += region->population * (1u + roll % 2u) / 100u;
            world_lt_clamp_population(region);
        }
    }
}
