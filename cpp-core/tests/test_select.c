/* Auswahl einer Person: derselbe Command-Pfad für Touch und Maus.

   Die Auswahl ist Anzeigezustand. Sie darf die Simulation nicht verändern, nicht
   im Hash stehen und nicht im Save landen — sonst würde ein Klick den Weltzustand
   verschieben und zwei Läufe wären nicht mehr vergleichbar. Genau das prüfen
   diese Tests. */
#include "test_harness.h"

#define DAY_TICKS 144

static int select_person(simcore_world_t *world, int id) {
    simcore_command_t_payload command = { SIMCORE_CMD_SELECT, id, 0, 0, 0 };
    return simcore_dispatch(world, &command);
}

static int selected(simcore_world_t *world) {
    uint32_t id = UINT32_MAX;
    if (simcore_get_selected_citizen(world, &id) != SIMCORE_OK) {
        return -1;
    }
    return (int)id;
}

static int hash_of(simcore_world_t *world, uint8_t out[32]) {
    return simcore_get_hash(world, out);
}

/* Siedlung mit Lager, Wald und zwei Personen: genug, um Auswahl und Arbeit zu
   unterscheiden. */
static simcore_world_t *settlement(uint64_t seed) {
    simcore_world_t *world = new_world(seed);
    if (!world) {
        return NULL;
    }
    int built = add_site(world, 1, SIMCORE_SITE_STORE_TENT, 0, 0)
        && add_lot(world, 1, SIMCORE_RES_BERRY, 42000 * 10)
        && add_site(world, 2, SIMCORE_SITE_TREE, 3, 0)
        && add_citizen(world, 1, 150, 900)
        && add_citizen(world, 2, 200, 900);
    if (!built) {
        simcore_destroy(world);
        return NULL;
    }
    return world;
}

void run_select_tests(void) {
    simcore_world_t *world = settlement(401);
    CHECK("Am Anfang ist niemand ausgewählt", world && selected(world) == 0);

    /* Auswählen und aufheben. */
    CHECK("Eine Person lässt sich auswählen",
          world && select_person(world, 2) == SIMCORE_OK && selected(world) == 2);
    CHECK("Null hebt die Auswahl auf",
          world && select_person(world, 0) == SIMCORE_OK && selected(world) == 0);

    /* Ablehnung lässt die alte Auswahl stehen, sonst verschwände sie stillschweigend. */
    int kept = world && select_person(world, 1) == SIMCORE_OK
        && select_person(world, 99) == SIMCORE_ERR_CITIZEN_NOT_FOUND
        && selected(world) == 1;
    CHECK("Eine unbekannte Person wird abgewiesen und lässt die Auswahl stehen", kept);

    /* Die Auswahl darf den Simulationsstand nicht anfassen. */
    uint8_t before[32];
    uint8_t after[32];
    int hashed = world && hash_of(world, before) == SIMCORE_OK
        && select_person(world, 2) == SIMCORE_OK && hash_of(world, after) == SIMCORE_OK;
    CHECK("Die Auswahl verändert den Hash nicht", hashed && memcmp(before, after, 32) == 0);

    simcore_citizen_view_t view = { 0 };
    int untouched = world && select_person(world, 2) == SIMCORE_OK
        && simcore_tick(world, DAY_TICKS) == SIMCORE_OK
        && selected(world) == 2 && citizen(world, 0, &view);
    CHECK("Die Auswahl überlebt Ticks und ändert die Person nicht", untouched && view.id == 1);

    /* Zwei Läufe: einer mit Klick, einer ohne. Der Weltzustand muss gleich sein. */
    simcore_world_t *quiet = settlement(402);
    simcore_world_t *clicked = settlement(402);
    uint8_t quiet_hash[32];
    uint8_t clicked_hash[32];
    int comparable = quiet && clicked
        && simcore_tick(quiet, DAY_TICKS) == SIMCORE_OK
        && select_person(clicked, 1) == SIMCORE_OK
        && simcore_tick(clicked, DAY_TICKS) == SIMCORE_OK
        && hash_of(quiet, quiet_hash) == SIMCORE_OK
        && hash_of(clicked, clicked_hash) == SIMCORE_OK;
    CHECK("Zwei Läufe mit und ohne Klick ergeben denselben Hash",
          comparable && memcmp(quiet_hash, clicked_hash, 32) == 0);
    simcore_destroy(quiet);
    simcore_destroy(clicked);

    /* Save und Load: der geladene Stand kennt keine Auswahl, der Hash bleibt.
       Geladen wird in eine Welt, die schon jemanden ausgewählt hat — sonst wäre
       die Prüfung auch dann grün, wenn das Laden die Auswahl gar nicht anfasst. */
    size_t size = 0;
    int round_trip = world && select_person(world, 2) == SIMCORE_OK
        && simcore_save_size(world, &size) == SIMCORE_OK && size > 0;
    uint8_t *blob = round_trip ? malloc(size) : NULL;
    uint8_t saved_hash[32];
    uint8_t loaded_hash[32];
    simcore_world_t *loaded = settlement(401);
    round_trip = round_trip && loaded && select_person(loaded, 1) == SIMCORE_OK
        && selected(loaded) == 1
        && simcore_save(world, blob, size) == SIMCORE_OK
        && hash_of(world, saved_hash) == SIMCORE_OK
        && simcore_load(loaded, blob, size) == SIMCORE_OK
        && hash_of(loaded, loaded_hash) == SIMCORE_OK;
    CHECK("Save und Load setzen die Auswahl zurück",
          round_trip && selected(loaded) == 0);
    CHECK("Save und Load erhalten den Hash",
          round_trip && memcmp(saved_hash, loaded_hash, 32) == 0);

    /* Arbeitsplatz und Auswahl sind getrennt: beides gleichzeitig ist erlaubt. */
    simcore_command_t_payload work = { SIMCORE_CMD_ASSIGN_WORK, 1, 2, 0, 0 };
    int both = world && select_person(world, 1) == SIMCORE_OK
        && simcore_dispatch(world, &work) == SIMCORE_OK
        && selected(world) == 1 && citizen(world, 0, &view) && view.workplace == 2;
    CHECK("Auswahl und Arbeitsplatz stehen nebeneinander", both);

    free(blob);
    if (loaded) {
        simcore_destroy(loaded);
    }
    if (world) {
        simcore_destroy(world);
    }
}
