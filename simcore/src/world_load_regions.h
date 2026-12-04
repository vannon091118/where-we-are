#ifndef WORLD_LOAD_REGIONS_H
#define WORLD_LOAD_REGIONS_H

#include "world_internal.h"

/* Liest den Regionen- und Geschichtsblock und ueberschreibt die aus dem Seed
   erzeugte Welt. Nur Felder, die im Block stehen, werden gesetzt. */
simcore_result_t world_load_regions(simcore_world_t *world, const uint8_t *buffer,
                                   const simcore_blocks_t *blocks);

/* Alles hinter dem festen Teil: Wegeverschleiss, Traeger, Regionen. */
simcore_result_t world_load_tail(simcore_world_t *world, const uint8_t *buffer,
                                const simcore_blocks_t *blocks);

#endif /* WORLD_LOAD_REGIONS_H */
