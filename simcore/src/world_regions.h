#ifndef SIMCORE_WORLD_REGIONS_H
#define SIMCORE_WORLD_REGIONS_H

/* Weltkarte: Regionen, Karawanen, Ereignisse und Expansion.

   Alles hier ist reine Rechnung aus Seed und Tick. Die Regionen entstehen bei
   `simcore_init` aus dem Seed, gespeichert wird nur, wem eine Region gehört.
   Karawanen und Ereignisse werden bei jeder Abfrage aus dem Tick neu berechnet:
   derselbe Tick ergibt dieselbe Position, vor und nach einem Neuladen. */

#include "world_internal.h"

void world_generate_regions(simcore_world_t *world);
/* Vorgeschichte: Zivilisationen setzen, Jahre simulieren, ausgleichen. */
void world_simulate_history(simcore_world_t *world);
/* Bausteine der Vorgeschichte, die beide Geschichtsdateien teilen. */
int world_faction_is_civ(int32_t faction);
int world_regions_adjacent(const simcore_region_t *a, const simcore_region_t *b);
int32_t world_region_wealth(const simcore_region_t *region);
int32_t world_terrain_capacity(const simcore_region_t *region);
uint32_t world_civ_region_count(const simcore_world_t *world, int32_t faction);
void world_history_push(simcore_world_t *world, int32_t year, int32_t kind, int32_t region, int32_t faction);
void world_balance_powers(simcore_world_t *world);
void world_choose_home(simcore_world_t *world);
/* Mischfunktion ohne Zufallsstrom: gleiche Eingabe, gleiche Zahl. */
uint32_t world_pick(uint64_t seed, uint32_t index, uint32_t salt);
simcore_result_t claim_region(simcore_world_t *world, uint32_t region_id);
/* Garnison, wie sie heute zählt: Zurückbleiben lässt Nachbarn aufrüsten. */
uint32_t world_region_garrison(const simcore_world_t *world, const simcore_region_t *region);
uint32_t region_claim_stone_cost(const simcore_world_t *world, const simcore_region_t *region);
/* Liegt die Region neben einer Region der Siedlung? */
int world_region_neighbour_of_player(const simcore_world_t *world, const simcore_region_t *region);
int64_t world_store_total(const simcore_world_t *world, int64_t resource_id);

#endif /* SIMCORE_WORLD_REGIONS_H */
