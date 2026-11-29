/* Laden: der Gegenweg zu world_persistence.c. Prüfsumme, Versionsprüfung,
   optionale Blöcke und die Wiederherstellung des Zustands stehen hier; das
   Schreiben bleibt in world_persistence.c. */
#include "world_internal.h"
#include "world_regions.h"

#include <string.h>

simcore_result_t simcore_load(simcore_world_t *world, const uint8_t *buffer, size_t buffer_size) {
    if (!world || !buffer) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    if (buffer_size < SAVE_BASE_SIZE + 8 || read_u32_le(buffer) != SAVE_MAGIC) {
        return SIMCORE_ERR_SAVE_CORRUPT;
    }
    /* Version 10 kennt zusätzlich das Können, Version 9 den Wissensblock,
       Version 8 Arbeitsplatz und Rezept, Version 7 nur den Arbeitsplatz,
       Version 6 keins von beiden. Alle laden; fehlende Felder bleiben 0. */
    uint32_t version = read_u32_le(buffer + 4);
    if (version != SAVE_VERSION && version != SAVE_VERSION_WITHOUT_FIELD
        && version != SAVE_VERSION_WITHOUT_PEACE
        && version != SAVE_VERSION_WITHOUT_WATCH
        && version != SAVE_VERSION_WITHOUT_SKILL
        && version != SAVE_VERSION_WITHOUT_RECIPE
        && version != SAVE_VERSION_WITHOUT_WORK) {
        return SIMCORE_ERR_SAVE_CORRUPT;
    }

    uint64_t seed = read_u64_le(buffer + 8);
    int64_t tick = read_i64_le(buffer + 16);
    uint64_t rng_counter = read_u64_le(buffer + 24);
    uint32_t site_count = read_u32_le(buffer + 32);
    uint32_t citizen_count = read_u32_le(buffer + 36);

    int32_t ticks_per_day = read_i32_le(buffer + 40);
    int64_t food_per_day_milli = read_i64_le(buffer + 44);
    int32_t food_resource = read_i32_le(buffer + 52);
    uint32_t hunger_events = read_u32_le(buffer + 56);
    int64_t citizen_ration_milli = read_i64_le(buffer + 60);
    int32_t hunger_per_day = read_i32_le(buffer + 68);
    int32_t rest_per_day = read_i32_le(buffer + 72);
    int32_t eat_threshold = read_i32_le(buffer + 76);
    int32_t rest_threshold = read_i32_le(buffer + 80);
    int64_t citizens_fed_milli = read_i64_le(buffer + 84);
    uint32_t home_region = read_u32_le(buffer + 92);
    uint32_t claim_count = read_u32_le(buffer + 96);
    uint32_t room_count = read_u32_le(buffer + 100);

    size_t expected_size = serialized_size_version(version, site_count, citizen_count, room_count);
    if (site_count > SIMCORE_MAX_SITES || citizen_count > SIMCORE_MAX_CITIZENS
        || room_count > SIMCORE_MAX_ROOMS
        || tick < 0) {
        return SIMCORE_ERR_SAVE_CORRUPT;
    }
    /* Lage im Puffer: fester Teil, dann die optionalen Blöcke, zuletzt acht
       Byte Prüfsumme. Was fehlt, ist ein Save von vor dem Block und bleibt
       gültig; was da ist, muss genau passen. Die Erkennung steht in
       world_blocks.c, damit dieser Weg lesbar bleibt. */
    size_t world_size = expected_size - 8;
    simcore_blocks_t blocks = { 0 };
    simcore_result_t blocks_ok = world_parse_blocks(
        buffer, buffer_size, expected_size, world_size, version, &blocks);
    if (blocks_ok != SIMCORE_OK) {
        return blocks_ok;
    }
    size_t projectile_size = blocks.projectile_size;
    uint32_t archers = blocks.archers;

    if (citizens_fed_milli < 0 || home_region >= SIMCORE_MAX_REGIONS
        || claim_count > SIMCORE_MAX_REGIONS) {
        return SIMCORE_ERR_SAVE_CORRUPT;
    }
    if (ticks_per_day <= 0 || food_per_day_milli < 0
        || citizen_ration_milli < 0 || hunger_per_day < 0 || rest_per_day < 0
        || eat_threshold < 0 || eat_threshold > 1000
        || rest_threshold < 0 || rest_threshold > 1000
        || (food_per_day_milli > 0
            && (food_resource < 0 || food_resource >= SIMCORE_RES_COUNT))) {
        return SIMCORE_ERR_SAVE_CORRUPT;
    }

    uint8_t hash32[32];
    uint64_t stored_checksum = 0;
    memcpy(&stored_checksum, buffer + buffer_size - 8, 8);
    simcore_result_t r = simcore_sha256(buffer, buffer_size - 8, hash32);
    if (r != SIMCORE_OK) return SIMCORE_ERR_INVALID_ARG;
    uint64_t computed_checksum = 0;
    memcpy(&computed_checksum, hash32, 8);
    if (stored_checksum != computed_checksum) return SIMCORE_ERR_SAVE_CORRUPT;

    simcore_site_t sites[SIMCORE_MAX_SITES];
    memset(sites, 0, sizeof(sites));
    size_t pos = SAVE_BASE_SIZE;

    for (uint32_t i = 0; i < site_count; ++i) {
        sites[i].id = read_u32_le(buffer + pos);
        pos += 4;
        sites[i].type_id = read_u32_le(buffer + pos);
        pos += 4;
        sites[i].x = read_i32_le(buffer + pos);
        pos += 4;
        sites[i].y = read_i32_le(buffer + pos);
        pos += 4;

        if (sites[i].id == 0
            || sites[i].type_id >= SIMCORE_SITE_TYPE_COUNT
            || (i > 0 && sites[i - 1].id >= sites[i].id)) {
            return SIMCORE_ERR_SAVE_CORRUPT;
        }

        for (int resource = 0; resource < SIMCORE_RES_COUNT; ++resource) {
            sites[i].lots[resource] = read_i64_le(buffer + pos);
            pos += 8;
            if (sites[i].lots[resource] < 0) {
                return SIMCORE_ERR_SAVE_CORRUPT;
            }
        }
        for (int resource = 0; resource < SIMCORE_RES_COUNT; ++resource) {
            sites[i].yield_amount[resource] = read_i64_le(buffer + pos);
            pos += 8;
            if (sites[i].yield_amount[resource] < 0) {
                return SIMCORE_ERR_SAVE_CORRUPT;
            }
        }
        for (int resource = 0; resource < SIMCORE_RES_COUNT; ++resource) {
            sites[i].yield_cap[resource] = read_i64_le(buffer + pos);
            pos += 8;
            if (sites[i].yield_cap[resource] < sites[i].yield_amount[resource]) {
                return SIMCORE_ERR_SAVE_CORRUPT;
            }
        }
    }

    simcore_citizen_t citizens[SIMCORE_MAX_CITIZENS];
    memset(citizens, 0, sizeof(citizens));
    /* Bürger-Record-Größe: v6 = 36 Byte (ohne Arbeitsplatz und Rezept),
       v7 = 40 Byte (mit Arbeitsplatz), v8-v13 = 44 Byte (mit Rezept),
       v14 = 56 Byte (plus Stärke, Ausdauer, Ermüdung). */
    size_t citizen_record_size = (version == SAVE_VERSION) ? CITIZEN_RECORD_SIZE
        : (version == SAVE_VERSION_WITHOUT_RECIPE
            ? CITIZEN_RECORD_SIZE_WITHOUT_RECIPE
            : (version == SAVE_VERSION_WITHOUT_WORK
                ? CITIZEN_RECORD_SIZE_LEGACY
                : CITIZEN_RECORD_SIZE_WITHOUT_PHYSICS));
    size_t citizen_block_start = pos;
    for (uint32_t i = 0; i < citizen_count; ++i) {
        size_t record_start = citizen_block_start + (size_t)i * citizen_record_size;
        citizens[i].id = read_u32_le(buffer + record_start);
        record_start += 4;
        citizens[i].hunger = read_i32_le(buffer + record_start);
        record_start += 4;
        citizens[i].rest = read_i32_le(buffer + record_start);
        record_start += 4;
        citizens[i].action = read_i32_le(buffer + record_start);
        record_start += 4;
        citizens[i].ticks_left = read_i32_le(buffer + record_start);
        record_start += 4;
        citizens[i].work_progress = read_i32_le(buffer + record_start);
        record_start += 4;
        citizens[i].work_cycles = read_u32_le(buffer + record_start);
        record_start += 4;
        citizens[i].accum_hunger = read_u32_le(buffer + record_start);
        record_start += 4;
        citizens[i].accum_rest = read_u32_le(buffer + record_start);
        record_start += 4;
        /* Arbeitsplatz erst ab Version 7. */
        if (version != SAVE_VERSION_WITHOUT_WORK) {
            citizens[i].workplace = read_u32_le(buffer + record_start);
            record_start += 4;
        }
        /* Rezept erst ab Version 8. */
        if (version == SAVE_VERSION || version == SAVE_VERSION_WITHOUT_FIELD
            || version == SAVE_VERSION_WITHOUT_SKILL) {
            /* Das Rezept bleibt als Kennung stehen, auch wenn der Host es nicht
               kennt; es wirkt dann nicht. So bleibt der Hash über Save und Load. */
            citizens[i].recipe = read_u32_le(buffer + record_start);
            record_start += 4;
        }
        /* Ab Version 14: physische Arbeitskraft des Bürgers. */
        if (version == SAVE_VERSION) {
            citizens[i].strength_milli = read_i32_le(buffer + record_start);
            record_start += 4;
            citizens[i].stamina_milli = read_i32_le(buffer + record_start);
            record_start += 4;
            citizens[i].fatigue_milli = read_i32_le(buffer + record_start);
            record_start += 4;
        }
        if (citizens[i].id == 0
            || citizens[i].hunger < 0 || citizens[i].hunger > 1000
            || citizens[i].rest < 0 || citizens[i].rest > 1000
            || citizens[i].action < SIMCORE_CITIZEN_WORK
            || citizens[i].action > SIMCORE_CITIZEN_BLOCKED
            || (i > 0 && citizens[i - 1].id >= citizens[i].id)) {
            return SIMCORE_ERR_SAVE_CORRUPT;
        }
        if (citizens[i].workplace != 0) {
            int known = 0;
            for (uint32_t s = 0; s < site_count; ++s) {
                if (sites[s].id == citizens[i].workplace) {
                    known = 1;
                    break;
                }
            }
            if (!known) {
                return SIMCORE_ERR_SAVE_CORRUPT;
            }
        }
    }
    pos = citizen_block_start + (size_t)citizen_count * citizen_record_size;

    simcore_room_t rooms[SIMCORE_MAX_ROOMS];
    memset(rooms, 0, sizeof(rooms));
    for (uint32_t i = 0; i < room_count; ++i) {
        rooms[i].id = read_u32_le(buffer + pos);
        pos += 4;
        rooms[i].type = (int32_t)read_u32_le(buffer + pos);
        pos += 4;
        rooms[i].col = read_i32_le(buffer + pos);
        pos += 4;
        rooms[i].row = read_i32_le(buffer + pos);
        pos += 4;
        rooms[i].w = read_i32_le(buffer + pos);
        pos += 4;
        rooms[i].h = read_i32_le(buffer + pos);
        pos += 4;
        if (rooms[i].id == 0
            || rooms[i].type < 0 || rooms[i].type >= SIMCORE_ROOM_TYPE_COUNT
            || rooms[i].col < 0 || rooms[i].row < 0
            || rooms[i].w <= 0 || rooms[i].h <= 0
            || rooms[i].col + rooms[i].w > SIMCORE_REGION_FIELD_COLS
            || rooms[i].row + rooms[i].h > SIMCORE_REGION_FIELD_ROWS
            || (i > 0 && rooms[i - 1].id >= rooms[i].id)) {
            return SIMCORE_ERR_SAVE_CORRUPT;
        }
    }

    uint32_t factions[SIMCORE_MAX_REGIONS];
    for (uint32_t i = 0; i < SIMCORE_MAX_REGIONS; ++i) {
        factions[i] = read_u32_le(buffer + pos);
        pos += 4;
        if (factions[i] >= (uint32_t)SIMCORE_FACTION_COUNT) {
            return SIMCORE_ERR_SAVE_CORRUPT;
        }
    }
    if (home_region >= SIMCORE_MAX_REGIONS || claim_count > SIMCORE_MAX_REGIONS) {
        return SIMCORE_ERR_SAVE_CORRUPT;
    }

    uint8_t terrain[SIMCORE_REGION_FIELD_ROWS][SIMCORE_REGION_FIELD_COLS];
    uint32_t terrain_version;
    int32_t terrain_anchor_x, terrain_anchor_y;
    simcore_result_t field_ready = world_load_field_block(
        buffer, &pos, version, terrain, &terrain_version,
        &terrain_anchor_x, &terrain_anchor_y);
    if (field_ready != SIMCORE_OK) return field_ready;
    /* Wasser-Simulation (M3) ab Version 15: Wasser-Level pro Zelle laden.
       Ältere Stände initialisieren Wasser aus dem Gelände. */
    if (version == SAVE_VERSION) {
        size_t water_size = world_water_save_size();
        if (buffer_size - pos < water_size) {
            return SIMCORE_ERR_SAVE_CORRUPT;
        }
        simcore_result_t water_ok = world_water_deserialize(world, buffer + pos, water_size);
        if (water_ok != SIMCORE_OK) return water_ok;
        pos += water_size;
    } else {
        world_water_init(world);
    }

    int64_t practice[SIMCORE_DOMAIN_COUNT];
    memset(practice, 0, sizeof(practice));
    uint8_t discovery_known[SIMCORE_MAX_DISCOVERIES];
    memset(discovery_known, 0, sizeof(discovery_known));
    uint32_t discovery_events = 0;
    uint32_t last_discovery = 0;
    uint8_t skill[SIMCORE_DOMAIN_COUNT];
    memset(skill, 0, sizeof(skill));
    uint16_t skill_work[SIMCORE_DOMAIN_COUNT];
    memset(skill_work, 0, sizeof(skill_work));
    if (version == SAVE_VERSION || version == SAVE_VERSION_WITHOUT_FIELD
        || version == SAVE_VERSION_WITHOUT_SKILL) {
        /* Wissen: Pools, erkannte Verfahren, zwei Zähler. Negative Pools und
           fremde Erkenntnisfelder sind ein kaputter Stand, kein Spielstand. */
        for (int32_t i = 0; i < SIMCORE_DOMAIN_COUNT; ++i) {
            practice[i] = read_i64_le(buffer + pos);
            pos += 8;
            if (practice[i] < 0) {
                return SIMCORE_ERR_SAVE_CORRUPT;
            }
        }
        for (uint32_t i = 0; i < SIMCORE_MAX_DISCOVERIES; ++i) {
            discovery_known[i] = buffer[pos];
            pos += 1;
            if (discovery_known[i] > 1) {
                return SIMCORE_ERR_SAVE_CORRUPT;
            }
        }
        discovery_events = read_u32_le(buffer + pos);
        pos += 4;
        last_discovery = read_u32_le(buffer + pos);
        pos += 4;
        /* Version 9 kennt kein Können: dort beginnt die Siedlung bei null. */
        if (version == SAVE_VERSION || version == SAVE_VERSION_WITHOUT_FIELD) {
            for (int32_t i = 0; i < SIMCORE_DOMAIN_COUNT; ++i) {
                skill[i] = buffer[pos];
                pos += 1;
                if (skill[i] > 100) {
                    return SIMCORE_ERR_SAVE_CORRUPT;
                }
            }
            for (int32_t i = 0; i < SIMCORE_DOMAIN_COUNT; ++i) {
                skill_work[i] = read_u16_le(buffer + pos);
                pos += 2;
                if (skill_work[i] > 60000u) {
                    return SIMCORE_ERR_SAVE_CORRUPT;
                }
            }
        }
    }

    world->seed = seed;
    world->tick = tick;
    world->rng_counter = rng_counter;
    world->site_count = site_count;
    world->citizen_count = citizen_count;
    world->ticks_per_day = ticks_per_day;
    world->food_per_day_milli = food_per_day_milli;
    world->food_resource = food_resource;
    world->hunger_events = hunger_events;
    world->citizen_ration_milli = citizen_ration_milli;
    world->hunger_per_day = hunger_per_day;
    world->rest_per_day = rest_per_day;
    world->eat_threshold = eat_threshold;
    world->rest_threshold = rest_threshold;
    world->citizens_fed_milli = citizens_fed_milli;
    world_cache_need_steps(world);
    memcpy(world->sites, sites, (size_t)site_count * sizeof(simcore_site_t));
    world->room_count = room_count;
    memset(world->rooms, 0, sizeof(world->rooms));
    memcpy(world->rooms, rooms, (size_t)room_count * sizeof(simcore_room_t));
    /* Die Belegung ist abgeleitet: sie entsteht aus den geladenen Räumen. */
    world_rebuild_occupancy(world);
    memcpy(world->citizens, citizens, (size_t)citizen_count * sizeof(simcore_citizen_t));
    /* Die Auswahl ist Anzeigezustand: nach dem Laden ist niemand ausgewählt. */
    world->selected_citizen = 0;
    world->deaths = blocks.has_population ? read_u32_le(buffer + blocks.population_offset) : 0;
    world->arrivals = blocks.has_population ? read_u32_le(buffer + blocks.population_offset + 4) : 0;
    if (archers > citizen_count) {
        return SIMCORE_ERR_SAVE_CORRUPT;
    }
    world->archers = archers;
    world->peace_wave = blocks.peace_wave;
    world->tribute = blocks.tribute;
    /* Feldkarte: Version 13 lädt sie; ältere Stände erzeugen sie aus dem Seed
       und stanzen die geladenen Stätten als Constraint. */
    world->terrain_version = terrain_version;
    world->terrain_anchor_x = terrain_anchor_x;
    world->terrain_anchor_y = terrain_anchor_y;
    if (version == SAVE_VERSION) {
        memcpy(world->terrain, terrain, sizeof(world->terrain));
    } else {
        memset(world->terrain, 0, sizeof(world->terrain));
    }
    /* Gelände und Vorgeschichte kommen aus dem Seed; gespeichert ist, wem die
       Regionen gehören. Der Besitz ist die Wahrheit — auch eine verlorene
       Heimat bleibt verloren. */
    world_generate_regions(world);
    for (uint32_t i = 0; i < SIMCORE_MAX_REGIONS; ++i) {
        world->regions[i].faction = (int32_t)factions[i];
    }
    world->home_region = home_region;
    world->claim_count = claim_count;
    /* Wissen gehört zum Stand: Pools und erkannte Verfahren kommen aus dem
       Save, nicht aus dem Seed. Welche Kennung welcher Kandidat ist, meldet der
       Host nach dem Laden erneut an. */
    memcpy(world->practice, practice, sizeof(practice));
    memcpy(world->skill, skill, sizeof(skill));
    memcpy(world->skill_work, skill_work, sizeof(skill_work));
    memcpy(world->discovery_known, discovery_known, sizeof(discovery_known));
    world->discovery_events = discovery_events;
    world->last_discovery = last_discovery;
    world->known_discoveries = 0;
    for (uint32_t i = 0; i < SIMCORE_MAX_DISCOVERIES; ++i) {
        world->known_discoveries += discovery_known[i] ? 1u : 0u;
    }
    if (blocks.has_projectiles) {
        /* Der Block liegt hinter dem Weltblock und ist bereits größen­geprüft. */
        simcore_result_t shot_ready = load_projectiles(
            world, buffer + world_size, projectile_size);
        if (shot_ready != SIMCORE_OK) {
            return shot_ready;
        }
    }
    world->initialized = 1;
    return SIMCORE_OK;
}
