/* Kanonische Bytefolge: Größe, Serialisierung und Hash der Welt.
   Reine Abbildung des Zustands — keine Spielregel. */
#include "world_internal.h"

#include <string.h>
#include <stdlib.h>

uint32_t world_save_version(const simcore_world_t *world) {
    return world->terrain_version ? SAVE_VERSION : SAVE_VERSION_WITHOUT_FIELD;
}

size_t serialized_size_version(uint32_t version, uint32_t site_count,
                               uint32_t citizen_count, uint32_t room_count) {
    size_t citizen_record = (size_t)CITIZEN_RECORD_SIZE;
    if (version == SAVE_VERSION_WITHOUT_WORK) {
        citizen_record = (size_t)CITIZEN_RECORD_SIZE_LEGACY;
    } else if (version == SAVE_VERSION_WITHOUT_RECIPE) {
        citizen_record = (size_t)CITIZEN_RECORD_SIZE_WITHOUT_RECIPE;
    } else if (version <= SAVE_VERSION_WITHOUT_PHYSICS) {
        citizen_record = (size_t)CITIZEN_RECORD_SIZE_WITHOUT_PHYSICS;
    }
    size_t knowledge = 0;
    if (SAVE_IS_CURRENT(version) || version == SAVE_VERSION_WITHOUT_FIELD
        || version == SAVE_VERSION_WITHOUT_PEACE
        || version == SAVE_VERSION_WITHOUT_WATCH) {
        knowledge = (size_t)SAVE_KNOWLEDGE_SIZE;
    } else if (version == SAVE_VERSION_WITHOUT_SKILL) {
        knowledge = (size_t)SAVE_KNOWLEDGE_SIZE_V9;
    }
    size_t field = SAVE_IS_CURRENT(version) ? SAVE_FIELD_SIZE : 0;
    /* Wasser wird nur gespeichert, wenn das Gelände generiert wurde
       (terrain_version gesetzt) und die Wasser-Simulation initialisiert ist.
       SAVE_WATER_SIZE ist eine reine Konstante (Feldmaße). */
    size_t water = (SAVE_IS_CURRENT(version)) ? SAVE_WATER_SIZE : 0;
    return (size_t)SAVE_BASE_SIZE
        + (size_t)site_count * (size_t)SITE_RECORD_SIZE
        + (size_t)citizen_count * citizen_record
        + (size_t)room_count * (size_t)ROOM_RECORD_SIZE
        + (size_t)SAVE_WORLD_BLOCK
        + field
        + water
        + knowledge
        + 8;
}

size_t serialized_size(uint32_t site_count, uint32_t citizen_count, uint32_t room_count) {
    return serialized_size_version(SAVE_VERSION, site_count, citizen_count, room_count);
}

size_t serialize_world(const simcore_world_t *world, uint8_t *out) {
    size_t pos = 0;

    write_u32_le(out + pos, SAVE_MAGIC);
    pos += 4;
    write_u32_le(out + pos, world_save_version(world));
    pos += 4;
    write_u64_le(out + pos, world->seed);
    pos += 8;
    write_i64_le(out + pos, world->tick);
    pos += 8;
    /* Slot 24 trug den früheren RNG-Zähler. Er ist keine zweite Uhr: der Wert
       spiegelt den Tick, damit Layout und Hashes alter Stände gleich bleiben.
       Der Load verlangt Gleichheit und weist einen zweiten Zeitstand ab. */
    write_u64_le(out + pos, (uint64_t)world->tick);
    pos += 8;
    write_u32_le(out + pos, world->site_count);
    pos += 4;
    write_u32_le(out + pos, world->citizen_count);
    pos += 4;
    write_i32_le(out + pos, world->ticks_per_day);
    pos += 4;
    write_i64_le(out + pos, world->food_per_day_milli);
    pos += 8;
    write_i32_le(out + pos, world->food_resource);
    pos += 4;
    write_u32_le(out + pos, world->hunger_events);
    pos += 4;
    write_i64_le(out + pos, world->citizen_ration_milli);
    pos += 8;
    write_i32_le(out + pos, world->hunger_per_day);
    pos += 4;
    write_i32_le(out + pos, world->rest_per_day);
    pos += 4;
    write_i32_le(out + pos, world->eat_threshold);
    pos += 4;
    write_i32_le(out + pos, world->rest_threshold);
    pos += 4;
    write_i64_le(out + pos, world->citizens_fed_milli);
    pos += 8;
    write_u32_le(out + pos, world->home_region);
    pos += 4;
    write_u32_le(out + pos, world->claim_count);
    pos += 4;
    write_u32_le(out + pos, world->room_count);
    pos += 4;

    for (uint32_t i = 0; i < world->site_count; ++i) {
        const simcore_site_t *site = &world->sites[i];

        write_u32_le(out + pos, site->id);
        pos += 4;
        write_u32_le(out + pos, site->type_id);
        pos += 4;
        write_i32_le(out + pos, site->x);
        pos += 4;
        write_i32_le(out + pos, site->y);
        pos += 4;

        for (int resource = 0; resource < SIMCORE_RES_COUNT; ++resource) {
            write_i64_le(out + pos, site->lots[resource]);
            pos += 8;
        }
        for (int resource = 0; resource < SIMCORE_RES_COUNT; ++resource) {
            write_i64_le(out + pos, site->yield_amount[resource]);
            pos += 8;
        }
        for (int resource = 0; resource < SIMCORE_RES_COUNT; ++resource) {
            write_i64_le(out + pos, site->yield_cap[resource]);
            pos += 8;
        }
    }

    for (uint32_t i = 0; i < world->citizen_count; ++i) {
        const simcore_citizen_t *citizen = &world->citizens[i];
        write_u32_le(out + pos, citizen->id);
        pos += 4;
        write_i32_le(out + pos, citizen->hunger);
        pos += 4;
        write_i32_le(out + pos, citizen->rest);
        pos += 4;
        write_i32_le(out + pos, citizen->action);
        pos += 4;
        write_i32_le(out + pos, citizen->ticks_left);
        pos += 4;
        write_i32_le(out + pos, citizen->work_progress);
        pos += 4;
        write_u32_le(out + pos, citizen->work_cycles);
        pos += 4;
        write_u32_le(out + pos, citizen->accum_hunger);
        pos += 4;
        write_u32_le(out + pos, citizen->accum_rest);
        pos += 4;
        write_u32_le(out + pos, citizen->workplace);
        pos += 4;
        write_u32_le(out + pos, citizen->recipe);
        pos += 4;
        /* Ab Version 14: physische Arbeitskraft des Bürgers. Sie ist erarbeitet
           und überlebt das Laden, anders als die Ressourcen-Physik. */
        write_i32_le(out + pos, citizen->strength_milli);
        pos += 4;
        write_i32_le(out + pos, citizen->stamina_milli);
        pos += 4;
        write_i32_le(out + pos, citizen->fatigue_milli);
        pos += 4;
    }

    for (uint32_t i = 0; i < world->room_count; ++i) {
        const simcore_room_t *room = &world->rooms[i];
        write_u32_le(out + pos, room->id);
        pos += 4;
        write_u32_le(out + pos, (uint32_t)room->type);
        pos += 4;
        write_i32_le(out + pos, room->col);
        pos += 4;
        write_i32_le(out + pos, room->row);
        pos += 4;
        write_i32_le(out + pos, room->w);
        pos += 4;
        write_i32_le(out + pos, room->h);
        pos += 4;
    }

    for (uint32_t i = 0; i < SIMCORE_MAX_REGIONS; ++i) {
        write_u32_le(out + pos, (uint32_t)world->regions[i].faction);
        pos += 4;
    }

    /* Feldkarte ab Version 13: nur wenn das Gelände generiert wurde, sonst
       bleibt der Save (und der Hash) der v12-Variante ohne Feldblock. */
    if (world->terrain_version) {
        write_u32_le(out + pos, FIELD_BLOCK_TAG);
        pos += 4;
        write_u32_le(out + pos, world->terrain_version);
        pos += 4;
        write_i32_le(out + pos, SIMCORE_REGION_FIELD_COLS);
        pos += 4;
        write_i32_le(out + pos, SIMCORE_REGION_FIELD_ROWS);
        pos += 4;
        write_i32_le(out + pos, world->terrain_anchor_x);
        pos += 4;
        write_i32_le(out + pos, world->terrain_anchor_y);
        pos += 4;
        memcpy(out + pos, &world->terrain[0][0], sizeof(world->terrain));
        pos += sizeof(world->terrain);
    }

    /* Wasser-Simulation (M3) ab Version 15: Wasser-Level pro Zelle im Save
       und im Hash. Nur bei der aktuellen Version gespeichert, damit ältere
       Welten byte-identisch bleiben. */
    if (world->terrain_version && world->water.tick_version) {
        pos += world_water_serialize(world, out + pos);
    }

    /* Wissen ab Version 9: Pool je Domäne und die erkannten Verfahren. Es gibt
       keinen zweiten Speicher; ohne Arbeit bleiben alle Pools null. */
    for (int32_t i = 0; i < SIMCORE_DOMAIN_COUNT; ++i) {
        write_i64_le(out + pos, world->practice[i]);
        pos += 8;
    }
    for (uint32_t i = 0; i < SIMCORE_MAX_DISCOVERIES; ++i) {
        out[pos] = world->discovery_known[i] ? 1u : 0u;
        pos += 1;
    }
    write_u32_le(out + pos, world->discovery_events);
    pos += 4;
    write_u32_le(out + pos, world->last_discovery);
    pos += 4;
    /* Ab Version 10: das Können der Siedlung je Domäne. Es ist erarbeitet, nicht
       abgeleitet — deshalb steht es im Save und überlebt das Laden. */
    for (int32_t i = 0; i < SIMCORE_DOMAIN_COUNT; ++i) {
        out[pos] = world->skill[i];
        pos += 1;
    }
    for (int32_t i = 0; i < SIMCORE_DOMAIN_COUNT; ++i) {
        write_u16_le(out + pos, world->skill_work[i]);
        pos += 2;
    }

    /* Geschosse nur, wenn je geschossen wurde: eine Welt ohne Schuss behält
       Byte für Byte ihren alten Stand und damit ihren alten Hash. */
    if (world_has_projectile_history(world)) {
        serialize_projectiles(world, out + pos);
        pos += projectile_block_size(world->projectile_count);
    }

    /* Bevölkerungsbilanz nur, wenn es sie gibt: sonst bleibt der Stand (und der
       Hash) einer Welt ohne Tote und ohne Zuwanderung unverändert. */
    if (world->deaths > 0 || world->arrivals > 0) {
        write_u32_le(out + pos, world->deaths);
        pos += 4;
        write_u32_le(out + pos, world->arrivals);
        pos += 4;
    }

    /* Cargo nur, wenn ein Träger beladen ist. */
    if (world_has_cargo(world)) {
        pos += serialize_cargo(world, out + pos);
    }

    /* Wegeverschleiß nur, wenn er entstanden ist: sonst bleibt der Stand (und
       der Hash) einer Welt ohne Wear bytegleich. */
    if (world_has_wear(world)) {
        write_u32_le(out + pos, WEAR_BLOCK_TAG);
        pos += 4;
        memcpy(out + pos, &world->wear[0][0], sizeof(world->wear));
        pos += sizeof(world->wear);
    }

    /* Wehrblock nur, wenn Wachen gesetzt sind: eine Welt ohne Wache behält
       Byte für Byte ihren Stand. Die Kennung macht den Block im Laden
       eindeutig, auch neben Geschossen und Bilanz. */
    if (world->archers > 0 || world->peace_wave > 0 || world->tribute > 0) {
        write_u32_le(out + pos, RAID_BLOCK_TAG);
        pos += 4;
        write_u32_le(out + pos, world->archers);
        pos += 4;
        write_u32_le(out + pos, world->peace_wave);
        pos += 4;
        write_u32_le(out + pos, world->tribute);
        pos += 4;
        write_u32_le(out + pos, 0);
        pos += 4;
    }

    pos += world_serialize_regions(world, out + pos);
    return pos;
}

size_t serialized_size_world(const simcore_world_t *world) {
    /* Der Wasser-Block ist bereits in serialized_size_version enthalten
       (SAVE_WATER_SIZE für Version 15). Nicht doppelt addieren. */
    size_t size = serialized_size_version(world_save_version(world), world->site_count,
                                          world->citizen_count, world->room_count);
    if (world_has_projectile_history(world)) {
        size += projectile_block_size(world->projectile_count);
    }
    if (world->deaths > 0 || world->arrivals > 0) {
        size += POPULATION_BLOCK_SIZE;
    }
    if (world->archers > 0 || world->peace_wave > 0 || world->tribute > 0) {
        size += RAID_BLOCK_SIZE;
    }
    if (world_has_wear(world)) {
        size += WEAR_BLOCK_SIZE;
    }
    size += world_cargo_block_size(world);
    size += world_region_block_size();
    return size;
}

simcore_result_t world_compute_hash(const simcore_world_t *world, uint8_t out_hash[32]) {
    size_t size = serialized_size_world(world);
    uint8_t *bytes = (uint8_t *)malloc(size);
    if (!bytes) {
        return SIMCORE_ERR_OUT_OF_MEMORY;
    }
    size_t written = serialize_world(world, bytes);
    simcore_result_t r = simcore_sha256(bytes, written, out_hash);
    free(bytes);
    if (r != SIMCORE_OK) return r;
    return SIMCORE_OK;
}
