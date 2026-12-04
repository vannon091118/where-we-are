/* Trockenheit als Regionszustand: ein Anfangswert aus dem Seed, danach wandert
   sie zwischen Nachbarn. Was eine Region abgibt, hat die andere; die Summe
   ueber die Welt bleibt gleich. Der Meteor ist deshalb kein Ereignis, sondern
   nur der Startwert einer Region. */
#include "world_longterm_internal.h"
#include "world_regions.h"

/* Ein Achtel des Gefaelles zum Nachbarn, aufgerundet: ein Gefaelle von einer
   Einheit wandert ganz, sonst erstarrt das Feld bei sieben Einheiten Rest. Der
   Abgang ist der Zugang, also bleibt die Summe exakt erhalten. */
static void world_lt_aridity_flow(simcore_region_t *from, simcore_region_t *to) {
    int32_t gap = to->aridity - from->aridity;
    int32_t delta = gap / LT_ARIDITY_FLOW;
    if (delta == 0) {
        if (gap == 0) {
            return;
        }
        delta = gap > 0 ? 1 : -1;
    }
    from->aridity += delta;
    to->aridity -= delta;
}

/* Startwert je (Seed, Region); eine Region startet mit dem Meteor. */
void world_lt_aridity_seed(simcore_world_t *world) {
    for (uint32_t i = 0; i < SIMCORE_MAX_REGIONS; ++i) {
        int32_t value = (int32_t)(world_pick(world->seed, i, LT_SALT_ARIDITY) % LT_ARIDITY_BASE);
        world->regions[i].aridity = value;
    }
    uint32_t hit = world_pick(world->seed, LT_SALT_METEOR, LT_SALT_METEOR) % SIMCORE_MAX_REGIONS;
    world->regions[hit].aridity += LT_METEOR_ARIDITY;
}

/* Jaehrlicher Transport: jede Kante genau einmal, Nachbarschaft aus der
   gemeinsamen Regel (world_regions_adjacent), nicht aus eigener Arithmetik. */
void world_lt_aridity_transport(simcore_world_t *world) {
    for (uint32_t i = 0; i < SIMCORE_MAX_REGIONS; ++i) {
        for (uint32_t j = i + 1u; j < SIMCORE_MAX_REGIONS; ++j) {
            if (world_regions_adjacent(&world->regions[i], &world->regions[j])) {
                world_lt_aridity_flow(&world->regions[i], &world->regions[j]);
            }
        }
    }
}
