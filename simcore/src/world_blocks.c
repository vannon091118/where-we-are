/* Optionale Blöcke im Save: Geschosse, Bevölkerungsbilanz, Wehr.

   Alle drei sind Zusätze: ein Save ohne sie bleibt gültig, und eine Welt ohne
   Schuss, ohne Tote und ohne Wache schreibt Byte für Byte denselben Stand wie
   vorher. Die Blöcke stehen hinter dem festen Teil, die Prüfsumme zuletzt. Der
   Wehrblock trägt eine Kennung und wird darum von hinten erkannt; die anderen
   beiden unterscheiden sich in der Größe. */
#include "world_internal.h"

#include <string.h>

simcore_result_t world_parse_blocks(
    const uint8_t *buffer,
    size_t buffer_size,
    size_t fixed_size,
    size_t payload_size,
    simcore_blocks_t *out
) {
    memset(out, 0, sizeof(*out));
    size_t expected = fixed_size;
    size_t rest = (buffer_size > expected) ? buffer_size - expected : 0;

    size_t tail = 0;
    if (rest >= (size_t)RAID_BLOCK_SIZE) {
        const uint8_t *head = buffer + buffer_size - 8 - RAID_BLOCK_SIZE;
        if (read_u32_le(head) == RAID_BLOCK_TAG) {
            if (read_u32_le(head + 8) != 0) {
                return SIMCORE_ERR_SAVE_CORRUPT;
            }
            out->archers = read_u32_le(head + 4);
            tail = (size_t)RAID_BLOCK_SIZE;
            rest -= tail;
            expected += tail;
        }
    }

    /* Ende der Blöcke ohne Prüfsumme: dort endet die Bevölkerungsbilanz. */
    size_t blocks_end = buffer_size - 8 - tail;
    if (rest > 0) {
        if (rest == (size_t)POPULATION_BLOCK_SIZE) {
            out->population_offset = blocks_end - POPULATION_BLOCK_SIZE;
            out->has_population = 1;
            expected += POPULATION_BLOCK_SIZE;
        } else {
            if (rest < (size_t)PROJECTILE_BLOCK_HEAD) {
                return SIMCORE_ERR_SAVE_CORRUPT;
            }
            uint32_t count = read_u32_le(buffer + payload_size);
            if (count > SIMCORE_MAX_PROJECTILES) {
                return SIMCORE_ERR_SAVE_CORRUPT;
            }
            size_t shot = projectile_block_size(count);
            if (rest == shot) {
                out->has_projectiles = 1;
                out->projectile_size = shot;
                expected += shot;
            } else if (rest == shot + (size_t)POPULATION_BLOCK_SIZE) {
                /* Beide Blöcke: erst Geschosse, dann die Bilanz. */
                out->has_projectiles = 1;
                out->projectile_size = shot;
                out->population_offset = payload_size + shot;
                out->has_population = 1;
                expected += shot + POPULATION_BLOCK_SIZE;
            } else {
                return SIMCORE_ERR_SAVE_CORRUPT;
            }
        }
    }
    if (buffer_size != expected) {
        return SIMCORE_ERR_SAVE_CORRUPT;
    }
    return SIMCORE_OK;
}
