/* Bevölkerung: 48 Startpersonen, 150er-Prüfbestand, Kapazität und Tagesration.

   Dieselben Regeln wie im Spiel: der Kern hält Personen, ihre Bedürfnisse wachsen
   je Tick, und die Tagesration der Siedlung deckelt die Mahlzeiten. Die Werte der
   Startpersonen sind fest je Kennung, damit ein Replay nicht würfelt. */
#include "test_harness.h"

#define START_PEOPLE 48
#define STOCK_PEOPLE 150
#define DAY_TICKS 144
#define EAT_AT_HUNGER 700
#define RATION_MILLI 875

/* Verteilung aus preview/server.py: Id 1..48 beginnt in diesem Zustand. */
static int start_hunger(int index) {
    return 120 + (index * 37) % 560;
}

static int start_rest(int index, int count) {
    if (index == count - 1) {
        return 250;
    }
    return 900 - (index * 29) % 620;
}

static int seed_people(simcore_world_t *world, int count) {
    for (int index = 0; index < count; ++index) {
        if (!add_citizen(world, index + 1, start_hunger(index), start_rest(index, count))) {
            return 0;
        }
    }
    return 1;
}

/* Kennungen 1..count in Reihenfolge: genau das heißt hier keine Identitätsdrift. */
static int ids_are_1_to(simcore_world_t *world, int count) {
    simcore_citizen_view_t view = {0};
    uint32_t total = 0;
    if (simcore_get_citizen_count(world, &total) != SIMCORE_OK || (int)total != count) {
        return 0;
    }
    for (int index = 0; index < count; ++index) {
        if (!citizen(world, index, &view) || view.id != (uint32_t)(index + 1)) {
            return 0;
        }
    }
    return 1;
}

static int save_to_buffer(simcore_world_t *world, uint8_t **out_buffer, size_t *out_size) {
    *out_buffer = NULL;
    *out_size = 0;
    if (simcore_save_size(world, out_size) != SIMCORE_OK || *out_size == 0) {
        return 0;
    }
    *out_buffer = (uint8_t *)malloc(*out_size);
    if (!*out_buffer) {
        return 0;
    }
    return simcore_save(world, *out_buffer, *out_size) == SIMCORE_OK;
}

void run_population_tests(void) {
    simcore_citizen_view_t view = {0};
    uint32_t total = 0;
    int64_t berries = 0;

    /* Startlage: 48 Personen, keine davon beginnt hungrig. */
    simcore_world_t *start = new_world(20261128);
    int sated = start && add_site(start, 1, SIMCORE_SITE_STORE_TENT, 0, 0)
        && add_lot(start, 1, SIMCORE_RES_BERRY, 42000 * 100)
        && seed_people(start, START_PEOPLE);
    for (int index = 0; sated && index < START_PEOPLE; ++index) {
        if (!citizen(start, index, &view) || view.hunger >= EAT_AT_HUNGER) {
            sated = 0;
        }
    }
    CHECK("48 Startpersonen stehen im Kern",
        sated && ids_are_1_to(start, START_PEOPLE));
    CHECK("Zehn Spieltage ändern keine Identität",
        tick_to(start, DAY_TICKS * 10) && ids_are_1_to(start, START_PEOPLE));

    uint8_t *buffer = NULL;
    size_t size = 0;
    int saved = save_to_buffer(start, &buffer, &size);
    simcore_world_t *reloaded = new_world(20261128);
    CHECK("48 Personen überleben das Neuladen",
        saved && reloaded && simcore_load(reloaded, buffer, size) == SIMCORE_OK
        && ids_are_1_to(reloaded, START_PEOPLE) && hashes_equal(start, reloaded));
    free(buffer);
    buffer = NULL;

    /* Prüfbestand: 150 Individuen halten dieselben Regeln, zehn Tage lang. */
    simcore_world_t *stock = new_world(4242);
    CHECK("Der 150er-Prüfbestand passt in den Kern",
        stock && add_site(stock, 1, SIMCORE_SITE_STORE_TENT, 0, 0)
        && add_lot(stock, 1, SIMCORE_RES_BERRY, 42000 * 100)
        && seed_people(stock, STOCK_PEOPLE) && ids_are_1_to(stock, STOCK_PEOPLE));
    CHECK("150 Personen halten zehn Tage ohne Identitätsdrift",
        tick_to(stock, DAY_TICKS * 10) && ids_are_1_to(stock, STOCK_PEOPLE));
    saved = save_to_buffer(stock, &buffer, &size);
    simcore_world_t *stock_loaded = new_world(4242);
    CHECK("150 Personen überleben das Neuladen",
        saved && stock_loaded && simcore_load(stock_loaded, buffer, size) == SIMCORE_OK
        && ids_are_1_to(stock_loaded, STOCK_PEOPLE) && hashes_equal(stock, stock_loaded));
    free(buffer);
    buffer = NULL;

    /* Grenzen: Kapazität, doppelte Kennung, ungültiger Zustand. */
    simcore_world_t *full = new_world(777);
    int filled = full && add_site(full, 1, SIMCORE_SITE_STORE_TENT, 0, 0)
        && seed_people(full, SIMCORE_MAX_CITIZENS);
    simcore_command_t_payload overflow = { SIMCORE_CMD_CREATE_CITIZEN, SIMCORE_MAX_CITIZENS + 1, 100, 900, 0 };
    CHECK("Die Person über der Kapazität wird abgewiesen",
        filled && simcore_get_citizen_count(full, &total) == SIMCORE_OK
        && (int)total == SIMCORE_MAX_CITIZENS
        && simcore_dispatch(full, &overflow) == SIMCORE_ERR_SITE_LIMIT
        && simcore_get_citizen_count(full, &total) == SIMCORE_OK
        && (int)total == SIMCORE_MAX_CITIZENS);

    simcore_command_t_payload duplicate = { SIMCORE_CMD_CREATE_CITIZEN, 2, 100, 900, 0 };
    simcore_command_t_payload beyond = { SIMCORE_CMD_CREATE_CITIZEN, 500, 1001, 900, 0 };
    CHECK("Doppelte Kennung und ungültiger Hunger werden abgewiesen",
        simcore_dispatch(full, &duplicate) == SIMCORE_ERR_SITE_EXISTS
        && simcore_dispatch(full, &beyond) == SIMCORE_ERR_INVALID_ARG
        && simcore_get_citizen_count(full, &total) == SIMCORE_OK
        && (int)total == SIMCORE_MAX_CITIZENS);

    /* Tagesration: 48 Mahlzeiten zu je 875 Milli sind genau 42000. Ein Tag mit
       vollem Lager darf deshalb keine zweite Buchung und keinen Hunger ergeben. */
    simcore_world_t *meals = new_world(2718);
    int hungry_start = meals && add_site(meals, 1, SIMCORE_SITE_STORE_TENT, 0, 0)
        && add_lot(meals, 1, SIMCORE_RES_BERRY, START_PEOPLE * RATION_MILLI);
    for (int index = 0; hungry_start && index < START_PEOPLE; ++index) {
        hungry_start = add_citizen(meals, index + 1, EAT_AT_HUNGER, 900);
    }
    CHECK("48 Mahlzeiten zählen genau gegen die Tagesration",
        hungry_start && tick_to(meals, DAY_TICKS)
        && simcore_get_site_resource(meals, 1, SIMCORE_RES_BERRY, &berries) == SIMCORE_OK
        && berries == 0 && hunger_of(meals) == 0);

    /* Ohne Vorrat isst niemand: der Tag wird als Hunger gezählt, der Bestand
       bleibt bei null statt negativ. */
    simcore_world_t *empty = new_world(2718);
    int without_stock = empty && add_site(empty, 1, SIMCORE_SITE_STORE_TENT, 0, 0)
        && seed_people(empty, START_PEOPLE);
    CHECK("Ohne Vorrat bleibt der Bestand bei null",
        without_stock && tick_to(empty, DAY_TICKS)
        && simcore_get_site_resource(empty, 1, SIMCORE_RES_BERRY, &berries) == SIMCORE_OK
        && berries == 0 && hunger_of(empty) == 1);

    if (start) simcore_destroy(start);
    if (reloaded) simcore_destroy(reloaded);
    if (stock) simcore_destroy(stock);
    if (stock_loaded) simcore_destroy(stock_loaded);
    if (full) simcore_destroy(full);
    if (meals) simcore_destroy(meals);
    if (empty) simcore_destroy(empty);
}
