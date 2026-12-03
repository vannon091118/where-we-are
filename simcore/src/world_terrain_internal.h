#ifndef WORLD_TERRAIN_INTERNAL_H
#define WORLD_TERRAIN_INTERNAL_H

#include "world_internal.h"

/* D-81: Das Rauschen ist in x periodisch. Die Zellbreiten teilen die
   Regionsbreite, deshalb schliesst jede Oktave am Rand auf sich selbst. */
uint32_t terrain_hash_at(uint64_t seed, int32_t x, int32_t y, uint32_t salt);
int32_t terrain_value_noise(uint64_t seed, int32_t x, int32_t y, int32_t cell,
                            uint32_t salt);
void terrain_blur_wrapped(
    const int16_t source[SIMCORE_REGION_FIELD_ROWS][SIMCORE_REGION_FIELD_COLS],
    int16_t target[SIMCORE_REGION_FIELD_ROWS][SIMCORE_REGION_FIELD_COLS]);

#endif /* WORLD_TERRAIN_INTERNAL_H */
