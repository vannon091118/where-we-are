/* Überfall: der Zug einer Fremdmacht auf der Weltkarte.

   Geprüft wird der ganze Weg: Die Macht steht am Rand, solange kein Land
   gehalten wird. Mit dem ersten Anspruch zieht sie los, ein Tag ist ein Schritt,
   und am Ankunftstag fordert sie ihre Toten. Wachen halten den Zug auf; sie
   stehen dafür nicht am Arbeitsplatz. Die Zahl der Wachen überlebt das Laden,
   der Tod steht in derselben Bilanz wie der Hunger und bleibt stehen. */
#include "test_harness.h"

#define DAY_TICKS 144
#define RAID_PEOPLE 12
#define RAID_FOOD (42000 * 100)

static simcore_threat_view_t threat_of(simcore_world_t *world) {
    simcore_threat_view_t view = { 0 };
    simcore_get_threat(world, &view);
    return view;
}

static int citizen_total(simcore_world_t *world) {
    uint32_t count = 0;
    if (simcore_get_citizen_count(world, &count) != SIMCORE_OK) {
        return -1;
    }
    return (int)count;
}

static int deaths_of(simcore_world_t *world) {
    simcore_provisions_view_t provisions = { 0 };
    if (simcore_get_provisions(world, &provisions) != SIMCORE_OK) {
        return -1;
    }
    return (int)provisions.deaths;
}

static int set_watch(simcore_world_t *world, int archers) {
    simcore_command_t_payload command = { SIMCORE_CMD_SET_WATCH, archers, 0, 0, 0 };
    return (int)simcore_dispatch(world, &command);
}

static int make_peace(simcore_world_t *world) {
    simcore_command_t_payload command = { SIMCORE_CMD_MAKE_PEACE, 0, 0, 0, 0 };
    return (int)simcore_dispatch(world, &command);
}

static int64_t store_stone(simcore_world_t *world) {
    int64_t amount = 0;
    if (simcore_get_site_resource(world, 1, SIMCORE_RES_STONE, &amount) != SIMCORE_OK) {
        return -1;
    }
    return amount;
}

static int64_t store_food(simcore_world_t *world) {
    int64_t amount = 0;
    if (simcore_get_site_resource(world, 1, SIMCORE_RES_BERRY, &amount) != SIMCORE_OK) {
        return -1;
    }
    return amount;
}

/* Siedlung mit Vorrat und Bürgern; auf Wunsch mit dem ersten Stück Land, denn
   erst dann gibt es etwas zu nehmen. */
static simcore_world_t *raid_world(uint64_t seed, int with_claim) {
    simcore_world_t *world = new_world(seed);
    if (!world) {
        return NULL;
    }
    if (!add_site(world, 1, SIMCORE_SITE_STORE_TENT, 0, 0)
        || !add_lot(world, 1, SIMCORE_RES_BERRY, RAID_FOOD)
        || !add_lot(world, 1, SIMCORE_RES_STONE, 500000)) {
        simcore_destroy(world);
        return NULL;
    }
    for (int index = 0; index < RAID_PEOPLE; ++index) {
        if (!add_citizen(world, index + 1, 120, 900)) {
            simcore_destroy(world);
            return NULL;
        }
    }
    if (with_claim) {
        uint32_t count = 0;
        simcore_get_region_count(world, &count);
        int claimed = 0;
        for (uint32_t i = 0; i < count && !claimed; ++i) {
            simcore_region_view_t region = { 0 };
            if (simcore_get_region(world, i, &region) != SIMCORE_OK) {
                continue;
            }
            if (region.faction == (int32_t)SIMCORE_FACTION_PLAYER
                || !region.neighbour_of_player) {
                continue;
            }
            simcore_command_t_payload claim = {
                SIMCORE_CMD_CLAIM_REGION, (int)region.id, 0, 0, 0
            };
            claimed = simcore_dispatch(world, &claim) == SIMCORE_OK;
        }
        if (!claimed) {
            simcore_destroy(world);
            return NULL;
        }
    }
    return world;
}

void run_raid_tests(void) {
    /* Ohne gehaltenes Land steht die Macht am Rand: der Zug ist zu sehen,
       zieht aber nicht. */
    simcore_world_t *quiet = raid_world(20261128, 0);
    simcore_threat_view_t quiet_view = quiet ? threat_of(quiet) : (simcore_threat_view_t){ 0 };
    CHECK("Ohne Land zieht kein Zug",
        quiet && quiet_view.active == 0
        && quiet_view.state == SIMCORE_THREAT_NEUTRAL
        && quiet_view.region == quiet_view.from
        && quiet_view.from != quiet_view.target
        && quiet_view.distance > 0
        && quiet_view.arrives_day == SIMCORE_RAID_FIRST_DAY + quiet_view.distance);
    int quiet_still = quiet && tick_to(quiet, DAY_TICKS * 12);
    CHECK("Ohne Land bleibt die Siedlung unangetastet",
        quiet_still && citizen_total(quiet) == RAID_PEOPLE && deaths_of(quiet) == 0);
    simcore_destroy(quiet);

    /* Mit dem ersten Anspruch und nach dem ersten Tag zieht der Zug los. */
    simcore_world_t *world = raid_world(20261128, 1);
    simcore_threat_view_t plan = world ? threat_of(world) : (simcore_threat_view_t){ 0 };
    uint32_t home = 0;
    int home_known = world && simcore_get_home_region(world, &home) == SIMCORE_OK;
    CHECK("Der Zug kennt Start, Ziel und Ankunft",
        home_known && plan.distance > 0 && plan.target == (int)home + 1
        && plan.arrives_day == SIMCORE_RAID_FIRST_DAY + plan.distance
        && plan.strength == SIMCORE_RAID_BASE_STRENGTH
        && plan.losses == SIMCORE_RAID_BASE_STRENGTH
        && plan.wave == 1);

    int started = world && tick_to(world, DAY_TICKS * SIMCORE_RAID_FIRST_DAY);
    simcore_threat_view_t march = world ? threat_of(world) : (simcore_threat_view_t){ 0 };
    CHECK("Am ersten Tag zieht der Zug los",
        started && march.active == 1 && march.state == SIMCORE_THREAT_MARCH
        && march.travelled == 0 && march.region == march.from);

    int stepped = world && tick_to(world, DAY_TICKS);
    simcore_threat_view_t march_one = world ? threat_of(world) : (simcore_threat_view_t){ 0 };
    CHECK("Ein Tag ist ein Schritt auf der Karte",
        stepped && march_one.travelled == 1 && march_one.region != march_one.from);

    /* Ankunft ohne Wachen: Y Bürger sterben und bleiben tot. */
    int before = citizen_total(world);
    int remaining_days = march_one.arrives_day - (SIMCORE_RAID_FIRST_DAY + 1);
    int to_arrival = world && remaining_days >= 0
        && tick_to(world, remaining_days * DAY_TICKS);
    simcore_threat_view_t arrival = world ? threat_of(world) : (simcore_threat_view_t){ 0 };
    CHECK("Am Ankunftstag steht der Zug in der Heimat",
        to_arrival && arrival.travelled == arrival.distance
        && arrival.state == SIMCORE_THREAT_ARRIVED
        && arrival.region == arrival.target);
    CHECK("Ohne Wachen sterben Y Bürger",
        to_arrival && citizen_total(world) == before - arrival.strength
        && deaths_of(world) == arrival.strength);

    int day_after = world && tick_to(world, DAY_TICKS * 3);
    CHECK("Der Tod bleibt stehen",
        day_after && citizen_total(world) == before - arrival.strength
        && deaths_of(world) == arrival.strength);
    int same_hash = 0;
    if (world) {
        size_t size = 0;
        uint8_t *buffer = NULL;
        if (simcore_save_size(world, &size) == SIMCORE_OK
            && (buffer = (uint8_t *)malloc(size)) != NULL
            && simcore_save(world, buffer, size) == SIMCORE_OK) {
            simcore_world_t *loaded = new_world(20261128);
            same_hash = loaded && simcore_load(loaded, buffer, size) == SIMCORE_OK
                && hashes_equal(world, loaded);
            simcore_destroy(loaded);
        }
        free(buffer);
    }
    CHECK("Tote und Wachen überleben das Laden", same_hash);
    simcore_destroy(world);

    /* Wachen: sie halten den Zug auf. Volle Wache heißt kein Toter. */
    simcore_world_t *held = raid_world(20261128, 1);
    simcore_threat_view_t plan_held = held ? threat_of(held) : (simcore_threat_view_t){ 0 };
    int held_set = held && set_watch(held, plan_held.strength) == SIMCORE_OK;
    simcore_threat_view_t armed = held ? threat_of(held) : (simcore_threat_view_t){ 0 };
    CHECK("Wachen senken die erwarteten Verluste",
        held_set && armed.archers == plan_held.strength && armed.losses == 0);
    int held_ticked = held && tick_to(held, plan_held.arrives_day * DAY_TICKS);
    simcore_threat_view_t held_view = held ? threat_of(held) : (simcore_threat_view_t){ 0 };
    CHECK("Volle Wache hält den Zug ab",
        held_ticked && held_view.state == SIMCORE_THREAT_HELD
        && citizen_total(held) == RAID_PEOPLE && deaths_of(held) == 0);
    simcore_destroy(held);

    /* Halbe Wache: der Rest kommt durch. */
    simcore_world_t *partial = raid_world(20261128, 1);
    simcore_threat_view_t plan_partial = partial ? threat_of(partial) : (simcore_threat_view_t){ 0 };
    int half = plan_partial.strength / 2;
    int partial_set = partial && set_watch(partial, half) == SIMCORE_OK;
    int partial_ticked = partial && tick_to(partial, plan_partial.arrives_day * DAY_TICKS);
    CHECK("Halbe Wache halbiert die Toten",
        partial_set && partial_ticked
        && citizen_total(partial) == RAID_PEOPLE - (plan_partial.strength - half)
        && deaths_of(partial) == plan_partial.strength - half);
    simcore_destroy(partial);

    /* Wache ist eine Bindung: wer Wache hält, arbeitet nicht. */
    simcore_world_t *bound = raid_world(20261128, 1);
    int work_done = bound && add_site(bound, 2, SIMCORE_SITE_TREE, 3, 0);
    if (work_done) {
        simcore_command_t_payload work = { SIMCORE_CMD_ASSIGN_WORK, 1, 2, 0, 0 };
        work_done = simcore_dispatch(bound, &work) == SIMCORE_OK;
    }
    simcore_citizen_view_t worker = { 0 };
    work_done = work_done && citizen(bound, 0, &worker) && worker.workplace == 2;
    int bound_set = work_done && set_watch(bound, RAID_PEOPLE) == SIMCORE_OK;
    simcore_citizen_view_t after = { 0 };
    int still_worker = bound_set && citizen(bound, 0, &after) && after.workplace == 2;
    CHECK("Wachen werden von der Arbeit gelöst",
        work_done && bound_set && !still_worker
        && threat_of(bound).archers == RAID_PEOPLE);
    CHECK("Mehr Wachen als Bürger weist der Kern ab",
        bound && set_watch(bound, RAID_PEOPLE + 1) == SIMCORE_ERR_CITIZEN_LIMIT);
    simcore_destroy(bound);

        /* Anschluss statt Kampf: der Zug kehrt gegen Tribut um. */
    int peace_status = 0;
    simcore_world_t *peace_world = raid_world(20261128, 1);
    if (peace_world) {
        simcore_command_t_payload command = { SIMCORE_CMD_MAKE_PEACE, 0, 0, 0, 0 };
        peace_status = (int)simcore_dispatch(peace_world, &command);
    }
    CHECK("Anschluss braucht einen laufenden Zug",
        peace_world && peace_status == SIMCORE_ERR_NO_RAID);

    simcore_threat_view_t plan_peace = peace_world ? threat_of(peace_world) : (simcore_threat_view_t){ 0 };
    int march_day = SIMCORE_RAID_FIRST_DAY + 1;
    int to_march = peace_world && tick_to(peace_world, march_day * DAY_TICKS);
    simcore_threat_view_t marching_peace = peace_world ? threat_of(peace_world) : (simcore_threat_view_t){ 0 };
    int64_t stone_before = peace_world ? store_stone(peace_world) : -1;
    int paid_status = peace_world && marching_peace.state == SIMCORE_THREAT_MARCH
        ? make_peace(peace_world) : -99;
    simcore_threat_view_t bought = peace_world ? threat_of(peace_world) : (simcore_threat_view_t){ 0 };
    int64_t stone_after = peace_world ? store_stone(peace_world) : -1;
    CHECK("Anschluss zahlt Tribut und dreht den Zug um",
        to_march && paid_status == SIMCORE_OK
        && bought.state == SIMCORE_THREAT_TRIBUTE && bought.active == 0
        && bought.losses == 0 && bought.paid == plan_peace.price
        && stone_before - stone_after == plan_peace.price);

    /* Der Tag, an dem ohne Befehl Bürger stürben, ist mit Anschluss ein Tag
       ohne Toten. */
    int peace_to_arrival = peace_world
        && tick_to(peace_world, (plan_peace.arrives_day - march_day) * DAY_TICKS);
    simcore_threat_view_t peaceful = peace_world ? threat_of(peace_world) : (simcore_threat_view_t){ 0 };
    CHECK("Mit Anschluss stirbt am Ankunftstag niemand",
        peace_to_arrival && peaceful.state == SIMCORE_THREAT_TRIBUTE
        && citizen_total(peace_world) == RAID_PEOPLE && deaths_of(peace_world) == 0);

    /* Der Anschluss ist Weltzustand: er überlebt das Laden samt Tribut. */
    int peace_reload = 0;
    if (peace_world) {
        size_t size = 0;
        uint8_t *buffer = NULL;
        if (simcore_save_size(peace_world, &size) == SIMCORE_OK
            && (buffer = (uint8_t *)malloc(size)) != NULL
            && simcore_save(peace_world, buffer, size) == SIMCORE_OK) {
            simcore_world_t *loaded = new_world(20261128);
            if (loaded && simcore_load(loaded, buffer, size) == SIMCORE_OK
                && hashes_equal(peace_world, loaded)) {
                simcore_threat_view_t back = threat_of(loaded);
                peace_reload = back.paid == bought.paid
                    && back.state == SIMCORE_THREAT_TRIBUTE;
            }
            simcore_destroy(loaded);
        }
        free(buffer);
    }
    CHECK("Anschluss und Tribut überleben das Laden", peace_reload);

    /* Der Frieden gilt eine Welle: danach zieht der nächste Zug wieder los. */
    int next_wave_day = SIMCORE_RAID_FIRST_DAY + SIMCORE_RAID_PERIOD_DAYS + 1;
    int to_next = peace_world
        && tick_to(peace_world, (next_wave_day - plan_peace.arrives_day) * DAY_TICKS);
    simcore_threat_view_t second = peace_world ? threat_of(peace_world) : (simcore_threat_view_t){ 0 };
    CHECK("Die nächste Welle zieht wieder los",
        to_next && second.state == SIMCORE_THREAT_MARCH && second.wave == 2
        && second.price == SIMCORE_TRIBUTE_BASE + SIMCORE_TRIBUTE_PER_WAVE);
    simcore_destroy(peace_world);

    /* Zu wenig Vorrat wird abgelehnt, nicht als Schuld gebucht. */
    simcore_world_t *poor = raid_world(20261128, 1);
    int poor_ok = poor && tick_to(poor, march_day * DAY_TICKS);
    int64_t poor_stone = poor ? store_stone(poor) : 0;
    if (poor && poor_stone > 5) {
        simcore_command_t_payload drain = {
            SIMCORE_CMD_CONSUME_LOT, 1, SIMCORE_RES_STONE, (int)(poor_stone - 5), 0
        };
        poor_ok = poor_ok && simcore_dispatch(poor, &drain) == SIMCORE_OK;
    }
    int64_t poor_left = poor ? store_stone(poor) : -1;
    int poor_status = poor ? make_peace(poor) : -99;
    simcore_threat_view_t poor_view = poor ? threat_of(poor) : (simcore_threat_view_t){ 0 };
    CHECK("Ohne Vorrat wird der Anschluss abgelehnt",
        poor_ok && poor_status == SIMCORE_ERR_INSUFFICIENT_RESOURCE
        && store_stone(poor) == poor_left && poor_view.paid == 0
        && poor_view.state == SIMCORE_THREAT_MARCH);
    simcore_destroy(poor);

    /* Zwei Todesquellen, eine Bilanz: erst der Überfall, danach der Hunger.
       Jeder entfernte Bürger zählt genau einmal, auch wenn beide Regeln im
       selben Lauf schreiben. */
    simcore_world_t *both = raid_world(20261128, 1);
    simcore_threat_view_t both_plan = both ? threat_of(both) : (simcore_threat_view_t){ 0 };
    int both_ready = both && tick_to(both, both_plan.arrives_day * DAY_TICKS);
    int after_raid = both ? citizen_total(both) : -1;
    int after_raid_deaths = both ? deaths_of(both) : -1;
    int64_t food = both ? store_food(both) : -1;
    if (both_ready && food > 0) {
        simcore_command_t_payload drain = {
            SIMCORE_CMD_CONSUME_LOT, 1, SIMCORE_RES_BERRY, (int)food, 0
        };
        both_ready = simcore_dispatch(both, &drain) == SIMCORE_OK;
    }
    int starved = both_ready && tick_to(both, DAY_TICKS * 2);
    CHECK("Überfall und Hunger zählen jeden Toten genau einmal",
        starved && citizen_total(both) == 0
        && deaths_of(both) == RAID_PEOPLE
        && after_raid == RAID_PEOPLE - both_plan.strength
        && after_raid_deaths == both_plan.strength);
    simcore_destroy(both);

    /* Nach der Ankunft gibt es nichts mehr zu kaufen. */
    simcore_world_t *late = raid_world(20261128, 1);
    simcore_threat_view_t late_plan = late ? threat_of(late) : (simcore_threat_view_t){ 0 };
    int late_ok = late && tick_to(late, late_plan.arrives_day * DAY_TICKS);
    CHECK("Nach der Ankunft wird kein Anschluss mehr verkauft",
        late_ok && make_peace(late) == SIMCORE_ERR_NO_RAID);
    simcore_destroy(late);

    /* Derselbe Lauf ergibt denselben Stand: der Zug ist keine Zufallsquelle. */
    simcore_world_t *left = raid_world(4242, 1);
    simcore_world_t *right = raid_world(4242, 1);
    simcore_threat_view_t left_plan = left ? threat_of(left) : (simcore_threat_view_t){ 0 };
    int same_run = left && right && set_watch(left, 1) == SIMCORE_OK
        && set_watch(right, 1) == SIMCORE_OK
        && tick_to(left, left_plan.arrives_day * DAY_TICKS)
        && tick_to(right, left_plan.arrives_day * DAY_TICKS)
        && hashes_equal(left, right);
    CHECK("Zwei gleiche Läufe ergeben denselben Stand", same_run);
    simcore_destroy(left);
    simcore_destroy(right);
}
