/* Optionale Blöcke hinter dem festen Save-Teil. Wird von
   world_internal.h nach den Grundtypen eingebunden. */
#ifndef WORLD_BLOCKS_INTERNAL_H
#define WORLD_BLOCKS_INTERNAL_H

/* Lage der optionalen Blöcke hinter dem festen Teil eines Saves. `fixed_size`
   ist die feste Größe samt Prüfsumme, `payload_size` deren Ende ohne die acht
   Byte Prüfsumme. */
typedef struct {
    size_t population_offset;
    size_t projectile_size;
    uint32_t archers;
    uint32_t peace_wave;
    uint32_t tribute;
    size_t wear_offset;
    int has_population;
    int has_projectiles;
    int has_wear;
} simcore_blocks_t;
simcore_result_t world_parse_blocks(const uint8_t *buffer, size_t buffer_size,
                                    size_t fixed_size, size_t payload_size,
                                    uint32_t version, simcore_blocks_t *out);

#endif /* WORLD_BLOCKS_INTERNAL_H */
