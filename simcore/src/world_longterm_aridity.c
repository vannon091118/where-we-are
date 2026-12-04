/* Trockenheit als Regionszustand: ein Anfangswert aus dem Seed, danach wandert
   sie zwischen Nachbarn. Was eine Region abgibt, hat die andere; die Summe
   ueber die Welt bleibt gleich. Der Meteor ist deshalb kein Ereignis, sondern
   nur der Startwert einer Region. */
#include "world_longterm_internal.h"
#include "world_regions.h"

/* Ein Achtel des Gefaelles zum Nachbarn. Ganzzahlig, damit die Summe exakt
   erhalten bleibt: der Abgang ist der Zugang. */
static void world_lt_aridity_flow(simcore_region_t *from, simcore_region_t *to) {
    int32_t delta = (to->aridity - from->aridity) / LT_ARIDITY_FLOW;
    if (delta == 0) {
        return;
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

/* Jaehrlicher Transport: nach rechts und nach unten, jede Kante genau einmal. */
void world_lt_aridity_transport(simcore_world_t *world) {
    for (uint32_t i = 0; i < SIMCORE_MAX_REGIONS; ++i) {
        simcore_region_t *from = &world->regions[i];
        if (from->col + 1 < (int32_t)SIMCORE_REGION_COLS) {
            world_lt_aridity_flow(from, &world->regions[i + 1u]);
        }
        if (from->row + 1 < (int32_t)SIMCORE_REGION_ROWS) {
            world_lt_aridity_flow(from, &world->regions[i + SIMCORE_REGION_COLS]);
        }
    }
}

/* Wie viel Tragfaehigkeit die Trockenheit nimmt; nach oben gedeckelt. */
int32_t world_lt_aridity_dryness(const simcore_region_t *region) {
    int32_t dryness = region->aridity / LT_ARIDITY_PER_CAPACITY;
    if (dryness < 0) {
        return 0;
    }
    return dryness > LT_ARIDITY_CAP_DROP ? LT_ARIDITY_CAP_DROP : dryness;
}
