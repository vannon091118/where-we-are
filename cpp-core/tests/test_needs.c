/* Bedürfnisse: Hunger, Erholung, Handlung, Mahlzeit, Ruhe und Grenzfälle. */
#include "test_harness.h"

void run_needs_tests(void) {
    int64_t amount = 0;
    size_t save_size = 0;
    uint8_t *save = NULL;
    simcore_world_t *loaded = new_world(2024);

    /* Bürger: Bedürfnisse, Handlung, Mahlzeit, Ruhe, Grenzfälle. */
    simcore_citizen_view_t first = {0};
    uint32_t citizen_total = 0;

    simcore_world_t *rise = new_world(31415);
    CHECK("citizen world builds",
        rise && add_site(rise, 1, SIMCORE_SITE_STORE_TENT, 0, 0)
        && add_citizen(rise, 1, 100, 900)
        && citizen(rise, 0, &first) && first.hunger == 100 && first.rest == 900);
    CHECK("hunger rises with the clock",
        tick_to(rise, 20) && citizen(rise, 0, &first) && first.hunger > 100);

    simcore_world_t *needs = new_world(31415);
    CHECK("hungry citizen walks to the fire",
        needs && add_site(needs, 1, SIMCORE_SITE_STORE_TENT, 0, 0)
        && add_site(needs, 8, SIMCORE_SITE_FIREPIT, 0, 1)
        && add_lot(needs, 1, SIMCORE_RES_BERRY, 42000)
        && add_citizen(needs, 1, 700, 900)
        && tick_to(needs, 1) && citizen(needs, 0, &first)
        && first.action == SIMCORE_CITIZEN_TO_FOOD);
    CHECK("citizen eats at the fire",
        tick_to(needs, 6) && citizen(needs, 0, &first)
        && first.action == SIMCORE_CITIZEN_EATING);
    CHECK("meal pays from the store and lowers hunger",
        tick_to(needs, 8) && citizen(needs, 0, &first)
        && first.action == SIMCORE_CITIZEN_WORK && first.hunger == 0
        && simcore_get_site_resource(needs, 1, SIMCORE_RES_BERRY, &amount) == SIMCORE_OK
        && amount == 42000 - 875);
    CHECK("sated citizen does not eat",
        tick_to(needs, 10) && citizen(needs, 0, &first)
        && first.action == SIMCORE_CITIZEN_WORK
        && simcore_get_site_resource(needs, 1, SIMCORE_RES_BERRY, &amount) == SIMCORE_OK
        && amount == 42000 - 875);

    simcore_world_t *ravenous = new_world(2718);
    CHECK("meal price follows hunger",
        ravenous && add_site(ravenous, 1, SIMCORE_SITE_STORE_TENT, 0, 0)
        && add_lot(ravenous, 1, SIMCORE_RES_BERRY, 42000)
        && add_citizen(ravenous, 1, 1000, 900)
        && tick_to(ravenous, 15) && citizen(ravenous, 0, &first)
        && first.hunger == 0
        && simcore_get_site_resource(ravenous, 1, SIMCORE_RES_BERRY, &amount) == SIMCORE_OK
        && amount == 42000 - 1750);

    simcore_world_t *empty = new_world(1618);
    CHECK("empty store blocks instead of vanishing",
        empty && add_site(empty, 1, SIMCORE_SITE_STORE_TENT, 0, 0)
        && add_citizen(empty, 1, 900, 900)
        && tick_to(empty, 15) && citizen(empty, 0, &first)
        && first.action == SIMCORE_CITIZEN_BLOCKED && first.hunger >= 900
        && simcore_get_site_resource(empty, 1, SIMCORE_RES_BERRY, &amount) == SIMCORE_OK
        && amount == 0);

    simcore_world_t *fed = new_world(1111);
    simcore_world_t *slow = new_world(1111);
    simcore_citizen_view_t fed_view = {0};
    simcore_citizen_view_t slow_view = {0};
    CHECK("hungry work is slower",
        fed && slow
        && add_citizen(fed, 1, 100, 900) && add_citizen(slow, 1, 699, 900)
        && tick_to(fed, 10) && tick_to(slow, 10)
        && citizen(fed, 0, &fed_view) && citizen(slow, 0, &slow_view)
        && fed_view.work_progress > slow_view.work_progress);
    simcore_destroy(fed);
    simcore_destroy(slow);

    simcore_world_t *tired = new_world(2222);
    CHECK("tired citizen rests at the fire",
        tired && add_site(tired, 8, SIMCORE_SITE_FIREPIT, 0, 1)
        && add_citizen(tired, 1, 100, 200)
        && tick_to(tired, 1) && citizen(tired, 0, &first)
        && first.action == SIMCORE_CITIZEN_TO_REST
        && tick_to(tired, 6) && citizen(tired, 0, &first)
        && first.action == SIMCORE_CITIZEN_RESTING
        && tick_to(tired, 10) && citizen(tired, 0, &first)
        && first.action == SIMCORE_CITIZEN_WORK && first.rest > 200);
    simcore_destroy(tired);

    /* Tagesrest: 48 modellierte Bürger decken die Tagesration vollständig ab,
       deshalb darf am leeren Lager keine Siedlungs-Hungermeldung entstehen. */
    simcore_world_t *modeled = new_world(4444);
    int modeled_ok = modeled && add_site(modeled, 1, SIMCORE_SITE_STORE_TENT, 0, 0)
        && add_lot(modeled, 1, SIMCORE_RES_BERRY, 42000);
    for (int id = 1; id <= 48; ++id) {
        modeled_ok = modeled_ok && add_citizen(modeled, id, 0, 1000);
    }
    CHECK("modeled citizens cover the day ration",
        modeled_ok && tick_to(modeled, 144) && hunger_of(modeled) == 0
        && simcore_get_site_resource(modeled, 1, SIMCORE_RES_BERRY, &amount) == SIMCORE_OK
        && amount == 0);
    simcore_destroy(modeled);

    CHECK("citizens survive save and load",
        simcore_save_size(needs, &save_size) == SIMCORE_OK
        && (save = (uint8_t *)malloc(save_size)) != NULL
        && simcore_save(needs, save, save_size) == SIMCORE_OK
        && simcore_load(loaded, save, save_size) == SIMCORE_OK
        && hashes_equal(needs, loaded)
        && simcore_get_citizen_count(loaded, &citizen_total) == SIMCORE_OK
        && citizen_total == 1);
    free(save);
    simcore_destroy(ravenous);
    simcore_destroy(empty);
    simcore_destroy(rise);
    simcore_destroy(needs);

    simcore_world_t *plain = NULL;
    simcore_command_t_payload declare = { SIMCORE_CMD_INIT_WORLD, 7, 144, 42000, SIMCORE_RES_BERRY };
    CHECK("citizens need configured needs",
        simcore_create(&plain) == SIMCORE_OK
        && simcore_dispatch(plain, &declare) == SIMCORE_OK
        && !add_citizen(plain, 1, 500, 500));
    simcore_destroy(plain);

    /* Ernte und Mahlzeiten im selben Tag: die Ernte wird nicht von der
       Tagesverrechnung aufgezehrt, weil die Bürger gegen die Tagesration zählen. */
    simcore_world_t *mixed = new_world(7777);
    CHECK("harvest survives the same day as meals",
        mixed && add_site(mixed, 1, SIMCORE_SITE_STORE_TENT, 0, 0)
        && add_site(mixed, 4, SIMCORE_SITE_BUSH, 3, 0)
        && add_lot(mixed, 1, SIMCORE_RES_BERRY, 42000)
        && add_lot(mixed, 4, SIMCORE_RES_BERRY, 50000)
        && add_citizen(mixed, 1, 100, 900)
        && tick_to(mixed, 20)
        && transfer_lot(mixed, 4, 1, SIMCORE_RES_BERRY, 50000)
        && tick_to(mixed, 124)
        && simcore_get_site_resource(mixed, 1, SIMCORE_RES_BERRY, &amount) == SIMCORE_OK
        && amount == 50000
        && hunger_of(mixed) == 0);
    simcore_destroy(mixed);

    simcore_destroy(loaded);
}

