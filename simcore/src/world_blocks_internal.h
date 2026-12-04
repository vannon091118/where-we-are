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
    size_t cargo_offset;
    size_t cargo_size;
    int has_population;
    int has_projectiles;
    int has_wear;
    int has_cargo;
    size_t regions_offset;
    int has_regions;
    int has_year;
} simcore_blocks_t;
simcore_result_t world_parse_blocks(const uint8_t *buffer, size_t buffer_size,
                                    size_t fixed_size, size_t payload_size,
                                    uint32_t version, simcore_blocks_t *out);
int world_has_cargo(const simcore_world_t *world);
size_t world_cargo_block_size(const simcore_world_t *world);
size_t serialize_cargo(const simcore_world_t *world, uint8_t *out);
simcore_result_t world_load_cargo(simcore_world_t *world, const uint8_t *buffer,
                                  const simcore_blocks_t *blocks);

#endif /* WORLD_BLOCKS_INTERNAL_H */
