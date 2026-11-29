#include "world_internal.h"
#include "world_regions.h"
#include "world_work.h"

#include <string.h>

/* Command implementations */
simcore_result_t create_site(
    simcore_world_t *world,
    uint32_t site_id,
    uint32_t site_type_id,
    int32_t x,
    int32_t y
) {
    if (site_id == 0 || site_type_id >= SIMCORE_SITE_TYPE_COUNT) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    if (find_site(world, site_id)) {
        return SIMCORE_ERR_SITE_EXISTS;
    }
    /* Ein Lager je Siedlung: sonst steht das zweite Zelt da, wird aber nie
       beliefert und nie geleert — ein Bauplatz ohne Wirkung. */
    if (site_type_id == (uint32_t)SIMCORE_SITE_STORE_TENT && settlement_store(world)) {
        return SIMCORE_ERR_STORE_EXISTS;
    }
    if (world->site_count >= SIMCORE_MAX_SITES) {
        return SIMCORE_ERR_SITE_LIMIT;
    }
    int32_t footprint_w = 0;
    int32_t footprint_h = 0;
    world_site_span(site_type_id, &footprint_w, &footprint_h);
    simcore_result_t footprint = world_validate_site_footprint(
        world, x, y, footprint_w, footprint_h);
    if (footprint != SIMCORE_OK) {
        return footprint;
    }

    uint32_t insert_at = 0;
    while (insert_at < world->site_count && world->sites[insert_at].id < site_id) {
        ++insert_at;
    }

    if (insert_at < world->site_count) {
        memmove(
            &world->sites[insert_at + 1],
            &world->sites[insert_at],
            (size_t)(world->site_count - insert_at) * sizeof(simcore_site_t)
        );
    }

    simcore_site_t *site = &world->sites[insert_at];
    memset(site, 0, sizeof(*site));
    site->id = site_id;
    site->type_id = site_type_id;
    site->x = x;
    site->y = y;
    world->site_count++;
    /* Der Footprint ist Constraint der Karte: der Kern macht ihn begehbar,
       damit keine zweite Bauregel in der Anzeige entsteht. */
    world_terrain_stamp_site(world, x, y, footprint_w, footprint_h);
    return SIMCORE_OK;
}

/* Seeding-Fenster: Vor dem ersten Tick darf Startbestand gesetzt werden.
   Danach entsteht Bestand nur durch Transfer oder Produktion. */
static int is_seeding_window(const simcore_world_t *world) {
    return world->tick == 0;
}

simcore_result_t simcore_dispatch(simcore_world_t *world, const simcore_command_t_payload *command) {
    if (!world || !command) {
        return SIMCORE_ERR_INVALID_ARG;
    }

    if (command->cmd == SIMCORE_CMD_INIT_WORLD) {
        if (world->initialized) {
            return SIMCORE_ERR_ALREADY_INITIALIZED;
        }
        if (command->arg2 <= 0 || command->arg3 < 0
            || (command->arg3 > 0
                && (command->arg4 < 0 || command->arg4 >= SIMCORE_RES_COUNT))) {
            return SIMCORE_ERR_INVALID_ARG;
        }
        world->ticks_per_day = (int32_t)command->arg2;
        world->food_per_day_milli = command->arg3;
        world->food_resource = (int32_t)command->arg4;
        world->hunger_events = 0;
        /* Ohne Bedürfnis-Konfiguration keine Bürger: der Befehl kann sie nicht liefern. */
        world->citizen_ration_milli = 0;
        world->hunger_per_day = 0;
        world->rest_per_day = 0;
        world->eat_threshold = 0;
        world->rest_threshold = 0;
        world->citizen_count = 0;
        world->archers = 0;
        world->peace_wave = 0;
        world->tribute = 0;
        memset(world->citizens, 0, sizeof(world->citizens));
        world->seed = (uint64_t)command->arg1;
        world->rng_counter = 0;
        world->tick = 0;
        world->site_count = 0;
        memset(world->sites, 0, sizeof(world->sites));
        world_clear_rooms(world);
        world_generate_regions(world);
        world_terrain_generate(world);
        world_water_init(world);
        world->initialized = 1;
        return SIMCORE_OK;
    }

    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) {
        return ready;
    }

    switch (command->cmd) {
    case SIMCORE_CMD_CREATE_SITE:
        if (command->arg1 <= 0 || command->arg1 > UINT32_MAX
            || command->arg2 < 0 || command->arg2 >= SIMCORE_SITE_TYPE_COUNT
            || command->arg3 < INT32_MIN || command->arg3 > INT32_MAX
            || command->arg4 < INT32_MIN || command->arg4 > INT32_MAX) {
            return SIMCORE_ERR_INVALID_ARG;
        }
        return create_site(
            world,
            (uint32_t)command->arg1,
            (uint32_t)command->arg2,
            (int32_t)command->arg3,
            (int32_t)command->arg4
        );

    case SIMCORE_CMD_ADD_LOT: {
        /* Nur im Seeding-Fenster: danach entsteht kein Bestand aus dem Nichts. */
        if (!is_seeding_window(world)) {
            return SIMCORE_ERR_INVALID_ARG;
        }
        if (command->arg1 <= 0 || command->arg1 > UINT32_MAX) {
            return SIMCORE_ERR_INVALID_ARG;
        }
        return add_lot(world, (uint32_t)command->arg1, command->arg2, command->arg3);
    }

    case SIMCORE_CMD_CONSUME_LOT:
        if (command->arg1 <= 0 || command->arg1 > UINT32_MAX) {
            return SIMCORE_ERR_INVALID_ARG;
        }
        return consume_lot(world, (uint32_t)command->arg1, command->arg2, command->arg3);

    case SIMCORE_CMD_TRANSFER_LOT:
        if (command->arg1 <= 0 || command->arg1 > UINT32_MAX
            || command->arg2 <= 0 || command->arg2 > UINT32_MAX) {
            return SIMCORE_ERR_INVALID_ARG;
        }
        return transfer_lot(
            world,
            (uint32_t)command->arg1,
            (uint32_t)command->arg2,
            command->arg3,
            command->arg4
        );

    case SIMCORE_CMD_TICK: {
        if (command->arg1 < 1 || command->arg1 > INT32_MAX) {
            return SIMCORE_ERR_INVALID_ARG;
        }

        int64_t count = command->arg1;
        if (world->tick > INT64_MAX - count
            || world->rng_counter > UINT64_MAX - (uint64_t)count) {
            return SIMCORE_ERR_OVERFLOW;
        }

        /* Ein Tick ist ein Schritt. Faellt eine Tagesgrenze, laeuft die
           Tagesregel genau einmal. */
        for (int64_t step = 0; step < count; ++step) {
            world->tick += 1;
            world->rng_counter += 1;
            world_step_citizens(world);
            /* Geschosse nach den Bürgern, vor der Tagesregel: feste Reihenfolge,
               damit derselbe Tick immer dieselbe Trefferlage ergibt. */
            world_step_projectiles(world);
            /* Auftrieb nach den Geschossen, vor der Tagesregel: Wasser und
               schwimmende Objekte entwickeln sich mit jedem Tick. */
            world_buoyancy_tick(world);
            if (world->ticks_per_day > 0 && world->tick % world->ticks_per_day == 0) {
                world_step_day(world);
            }
        }
        return SIMCORE_OK;
    }

    case SIMCORE_CMD_CREATE_CITIZEN: {
        if (!is_seeding_window(world)) {
            return SIMCORE_ERR_INVALID_ARG;
        }
        return create_citizen(
            world,
            (uint32_t)command->arg1,
            (int32_t)command->arg2,
            (int32_t)command->arg3
        );
    }

    case SIMCORE_CMD_SET_SITE_YIELD: {
        /* Wie ADD_LOT nur im Seeding-Fenster: Ertraege sind Startregeln, kein
           Mittel, mitten im Spiel Bestand zu erzeugen. */
        if (!is_seeding_window(world)) {
            return SIMCORE_ERR_INVALID_ARG;
        }
        if (command->arg1 <= 0 || command->arg1 > UINT32_MAX) {
            return SIMCORE_ERR_INVALID_ARG;
        }
        return set_site_yield(
            world,
            (uint32_t)command->arg1,
            command->arg2,
            command->arg3,
            command->arg4
        );
    }

    case SIMCORE_CMD_BUILD_ROOM:
        if (command->arg1 <= 0 || command->arg1 > UINT32_MAX
            || command->arg2 < 0 || command->arg2 >= SIMCORE_ROOM_TYPE_COUNT
            || command->arg3 < 0 || command->arg3 > SIMCORE_REGION_FIELD_COLS
            || command->arg4 < 0 || command->arg4 > SIMCORE_REGION_FIELD_ROWS) {
            return SIMCORE_ERR_INVALID_ARG;
        }
        return simcore_build_room(
            world,
            (uint32_t)command->arg1,
            (int32_t)command->arg2,
            (int32_t)command->arg3,
            (int32_t)command->arg4
        );

    case SIMCORE_CMD_ASSIGN_WORK:
        /* Erlaubt mitten im Spiel: Arbeit zuzuweisen ist Führung, kein Seeding. */
        if (command->arg1 <= 0 || command->arg1 > UINT32_MAX
            || command->arg2 < 0 || command->arg2 > UINT32_MAX) {
            return SIMCORE_ERR_INVALID_ARG;
        }
        return assign_workplace(world, (uint32_t)command->arg1, (uint32_t)command->arg2);

    case SIMCORE_CMD_SELECT:
        /* Anzeigezustand über den Command-Pfad: Touch und Maus schicken dasselbe. */
        if (command->arg1 < 0 || command->arg1 > UINT32_MAX) {
            return SIMCORE_ERR_INVALID_ARG;
        }
        return simcore_select_citizen(world, (uint32_t)command->arg1);

    case SIMCORE_CMD_ASSIGN_RECIPE:
        /* Nur während des Spiels sinnvoll, aber nicht auf das Seeding beschränkt. */
        if (command->arg1 <= 0 || command->arg1 > UINT32_MAX
            || command->arg2 < 0 || command->arg2 > UINT32_MAX) {
            return SIMCORE_ERR_INVALID_ARG;
        }
        return simcore_assign_recipe(world, (uint32_t)command->arg1, (uint32_t)command->arg2);

    case SIMCORE_CMD_FIRE:
        /* Erlaubt mitten im Spiel: der Bogen schießt, sobald es beide Stätten
           gibt. arg3 ist die Geschwindigkeit in Festkomma, 0 heißt Vorgabe. */
        if (command->arg1 <= 0 || command->arg1 > UINT32_MAX
            || command->arg2 <= 0 || command->arg2 > UINT32_MAX
            || command->arg3 < 0) {
            return SIMCORE_ERR_INVALID_ARG;
        }
        return world_fire_projectile(world, (uint32_t)command->arg1,
                                     (uint32_t)command->arg2, command->arg3);

    case SIMCORE_CMD_RECRUIT: {
        /* Zuwanderung mitten im Spiel: der Kern entscheidet über Aufnahme. */
        if (command->arg1 <= 0 || command->arg1 > UINT32_MAX) {
            return SIMCORE_ERR_INVALID_ARG;
        }
        return simcore_recruit(world, (uint32_t)command->arg1, NULL);
    }

    case SIMCORE_CMD_SET_NPC_POLICY: {
        /* Arbeitssuche ist Führung: sie darf jederzeit ein- oder ausgeschaltet
           werden. arg2 ist 0 (aus der Welt) oder ein Volk. */
        if (command->arg1 < 0 || command->arg1 > 1
            || command->arg2 < 0 || command->arg2 >= SIMCORE_FACTION_COUNT) {
            return SIMCORE_ERR_INVALID_ARG;
        }
        simcore_result_t status = simcore_set_npc_autonomy(world, (int32_t)command->arg1);
        return status != SIMCORE_OK
            ? status : simcore_set_npc_tendency(world, (int32_t)command->arg2);
    }

    case SIMCORE_CMD_SET_WATCH: {
        /* Wachen sind Bürger: mehr als die Siedlung trägt, geht nicht. */
        if (command->arg1 < 0) {
            return SIMCORE_ERR_INVALID_ARG;
        }
        return simcore_set_watch(world, (uint32_t)command->arg1);
    }

    case SIMCORE_CMD_MAKE_PEACE:
        /* Anschluss: der Zug kehrt gegen Tribut um. Der Befehl braucht keinen
           Zeiger — er liest den Zug aus dem Zustand und bucht ins Lager. */
        return simcore_make_peace(world);

    case SIMCORE_CMD_CLAIM_REGION:
        if (command->arg1 <= 0 || command->arg1 > SIMCORE_MAX_REGIONS) {
            return SIMCORE_ERR_INVALID_ARG;
        }
        return claim_region(world, (uint32_t)command->arg1);

    case SIMCORE_CMD_SET_SEED:
        if (!is_seeding_window(world)) {
            return SIMCORE_ERR_INVALID_ARG;
        }
        world->seed = (uint64_t)command->arg1;
        world->rng_counter = 0;
        return SIMCORE_OK;

    case SIMCORE_CMD_DEFINE_RESOURCE: {
        /* Ressourcen-Physik wird vom Host nach content/resources.json
           angemeldet, wie Rezepte. Nicht auf das Seeding-Fenster beschränkt,
           aber vor der ersten Arbeitssitzung sinnvoll. */
        if (command->arg1 < 0 || command->arg1 >= SIMCORE_RES_COUNT
            || command->arg2 < 0 || command->arg3 < 0) {
            return SIMCORE_ERR_INVALID_ARG;
        }
        return define_resource(
            world,
            (uint32_t)command->arg1,
            command->arg2,
            command->arg3
        );
    }

    case SIMCORE_CMD_WORK_ORDER: {
        /* Einzelarbeit: eine Person versucht, eine Last an einer Stätte zu
           bewegen (lift/carry/push/pull). Der Kern rechnet Kraft aus Masse,
           Reibung und Grund und prüft, ob die Person stark und ausdauernd
           genug ist. Eine überlastete Order schlägt fehl statt still
           weiterzurechnen. */
        if (command->arg1 <= 0 || command->arg1 > UINT32_MAX
            || command->arg2 <= 0 || command->arg2 > UINT32_MAX
            || command->arg3 < 0 || command->arg3 > 3) {
            return SIMCORE_ERR_INVALID_ARG;
        }
        return work_order(
            world,
            (uint32_t)command->arg1,
            (uint32_t)command->arg2,
            (uint32_t)command->arg3
        );
    }

    case SIMCORE_CMD_SHARED_WORK: {
        /* Gemeinsame Arbeit: mehrere Bürger bewegen gemeinsam eine Last.
           arg1 = erste Bürger-ID, arg2 = Anzahl aufeinanderfolgender Bürger,
           arg3 = Stätten-ID, arg4 = Modus (0=heben, 1=tragen, 2=schieben, 3=ziehen).
           Die Kräfte addieren sich, Ermüdung wird verteilt. */
        if (command->arg1 <= 0 || command->arg1 > UINT32_MAX
            || command->arg2 < 1 || command->arg2 > 16
            || command->arg3 <= 0 || command->arg3 > UINT32_MAX
            || command->arg4 < 0 || command->arg4 > 3) {
            return SIMCORE_ERR_INVALID_ARG;
        }
        return shared_work(
            world,
            (uint32_t)command->arg1,
            (uint32_t)command->arg2,
            (uint32_t)command->arg3,
            (uint32_t)command->arg4
        );
    }

    default:
        return SIMCORE_ERR_INVALID_ARG;
    }
}

simcore_result_t simcore_tick(simcore_world_t *world, int32_t count) {
    simcore_command_t_payload command = { SIMCORE_CMD_TICK, count, 0, 0, 0 };
    return simcore_dispatch(world, &command);
}
