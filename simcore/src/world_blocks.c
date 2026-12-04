/* Optionale Blöcke im Save: Geschosse, Bevölkerungsbilanz, Wehr.

   Alle drei sind Zusätze: ein Save ohne sie bleibt gültig, und eine Welt ohne
   Schuss, ohne Tote und ohne Wache schreibt Byte für Byte denselben Stand wie
   vorher. Die Blöcke stehen hinter dem festen Teil, die Prüfsumme zuletzt. Der
   Wehrblock trägt eine Kennung und wird darum von hinten erkannt; die anderen
   beiden unterscheiden sich in der Größe. */
#include "world_internal.h"
#include "world_save_internal.h"

#include <string.h>

simcore_result_t world_parse_blocks(
    const uint8_t *buffer,
    size_t buffer_size,
    size_t fixed_size,
    size_t payload_size,
    uint32_t version,
    simcore_blocks_t *out
) {
    memset(out, 0, sizeof(*out));
    size_t expected = fixed_size;
    size_t rest = (buffer_size > expected) ? buffer_size - expected : 0;

    /* Der Regionenblock steht ganz hinten. Drei Fassungen sind gueltig: RGN3
       mit der grossen Chronik, RGN2 und RGN (beide mit zwoelf Zeilen und
       eingefrorener Groesse). Erkannt wird von hinten ueber die Groesse. */
    size_t region_bytes = 0;
    if (rest >= SAVE_REGION_SIZE_V4) {
        const uint8_t *head = buffer + buffer_size - 8 - SAVE_REGION_SIZE_V4;
        if (read_u32_le(head) == REGION_BLOCK_TAG_V4) {
            out->has_regions = 1;
            out->has_year = 1;
            out->regions_offset = (size_t)(head - buffer);
            region_bytes = SAVE_REGION_SIZE_V4;
        }
    }
    if (region_bytes == 0 && rest >= SAVE_REGION_SIZE) {
        const uint8_t *head = buffer + buffer_size - 8 - SAVE_REGION_SIZE;
        if (read_u32_le(head) == REGION_BLOCK_TAG_V3) {
            out->has_regions = 1;
            out->has_year = 1;
            out->regions_offset = (size_t)(head - buffer);
            region_bytes = SAVE_REGION_SIZE;
        }
    }
    if (region_bytes == 0 && rest >= SAVE_REGION_SIZE_V2) {
        const uint8_t *head = buffer + buffer_size - 8 - SAVE_REGION_SIZE_V2;
        if (read_u32_le(head) == REGION_BLOCK_TAG_V2) {
            out->has_regions = 1;
            out->has_year = 1;
            out->regions_offset = (size_t)(head - buffer);
            region_bytes = SAVE_REGION_SIZE_V2;
        }
    }
    if (region_bytes == 0 && rest >= SAVE_REGION_SIZE_V1) {
        const uint8_t *head = buffer + buffer_size - 8 - SAVE_REGION_SIZE_V1;
        if (read_u32_le(head) == REGION_BLOCK_TAG) {
            out->has_regions = 1;
            out->regions_offset = (size_t)(head - buffer);
            region_bytes = SAVE_REGION_SIZE_V1;
        }
    }
    if (region_bytes > 0) {
        rest -= region_bytes;
        expected += region_bytes;
    }
    /* Alle weiteren Blöcke werden von hinten erkannt; das Ende liegt jetzt vor
       dem Regionenblock. */
    size_t rest_end = out->has_regions ? buffer_size - region_bytes : buffer_size;

    /* Der Wehrblock trägt seine Kennung und wird von hinten erkannt. Version 11
       schrieb zwölf Byte (nur Wachen), ab Version 12 sind es zwanzig mit
       Anschluss und Tribut. Beide werden gelesen. */
    size_t tail = 0;
    if (rest >= (size_t)RAID_BLOCK_SIZE) {
        const uint8_t *head = buffer + rest_end - 8 - RAID_BLOCK_SIZE;
        if (read_u32_le(head) == RAID_BLOCK_TAG) {
            if (read_u32_le(head + 16) != 0) {
                return SIMCORE_ERR_SAVE_CORRUPT;
            }
            out->archers = read_u32_le(head + 4);
            out->peace_wave = read_u32_le(head + 8);
            out->tribute = read_u32_le(head + 12);
            tail = (size_t)RAID_BLOCK_SIZE;
            rest -= tail;
            expected += tail;
        }
    }
    if (tail == 0 && version <= SAVE_VERSION_WITHOUT_PEACE
        && rest >= (size_t)RAID_BLOCK_SIZE_V11) {
        const uint8_t *head = buffer + rest_end - 8 - RAID_BLOCK_SIZE_V11;
        if (read_u32_le(head) == RAID_BLOCK_TAG) {
            if (read_u32_le(head + 8) != 0) {
                return SIMCORE_ERR_SAVE_CORRUPT;
            }
            out->archers = read_u32_le(head + 4);
            tail = (size_t)RAID_BLOCK_SIZE_V11;
            rest -= tail;
            expected += tail;
        }
    }

    /* Ende der Blöcke ohne Prüfsumme: dort endet die Bevölkerungsbilanz. */
    size_t blocks_end = rest_end - 8 - tail;
    /* Der Wear-Block steht vor dem Wehrblock und wird von hinten erkannt. */
    if (rest >= (size_t)WEAR_BLOCK_SIZE) {
        const uint8_t *head = buffer + blocks_end - WEAR_BLOCK_SIZE;
        if (read_u32_le(head) == WEAR_BLOCK_TAG) {
            out->has_wear = 1;
            out->wear_offset = (size_t)(head - buffer);
            rest -= (size_t)WEAR_BLOCK_SIZE;
            expected += (size_t)WEAR_BLOCK_SIZE;
            blocks_end -= (size_t)WEAR_BLOCK_SIZE;
        }
    }
    /* Der Cargo-Block steht vor dem Wear-Block; seine Anzahl steht am Ende. */
    if (rest >= (size_t)CARGO_BLOCK_HEAD) {
        uint32_t count = read_u32_le(buffer + blocks_end - 4);
        size_t cargo_size = (size_t)CARGO_BLOCK_HEAD
            + (size_t)count * (size_t)CARGO_RECORD_SIZE;
        if (count <= SIMCORE_MAX_CITIZENS && rest >= cargo_size) {
            const uint8_t *head = buffer + blocks_end - cargo_size;
            if (read_u32_le(head) == CARGO_BLOCK_TAG) {
                out->has_cargo = 1;
                out->cargo_offset = (size_t)(head - buffer);
                out->cargo_size = cargo_size;
                rest -= cargo_size;
                expected += cargo_size;
                blocks_end -= cargo_size;
            }
        }
    }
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
