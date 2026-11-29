/* Zuwanderung, Vorratslage und Tod: die drei Regeln, die aus dem Vorrat kein
   Spielende machen.

   Geprüft wird über die öffentliche API: der Kern nimmt nur so viele Personen
   auf, wie Lager und Vorrat tragen; die Vorratslage steigt in Stufen von ruhig
   bis Sterben; wer am Tageswechsel am Hungeranschlag steht, stirbt und wird
   gezählt; Tote und Ankünfte überstehen Save und Load. */
#include "test_harness.h"

#define RATION 875
#define STORE 1
/* Bevölkerungsbilanz im Save: Tote und Ankünfte, zwei 32-Bit-Felder. */
#define LEDGER_BYTES 8u

static uint32_t citizens_of(simcore_world_t *world) {
    uint32_t count = 99;
    if (simcore_get_citizen_count(world, &count) != SIMCORE_OK) {
        return 99;
    }
    return count;
}

static int64_t store_of(simcore_world_t *world) {
    int64_t amount = -1;
    if (simcore_get_site_resource(world, STORE, SIMCORE_RES_BERRY, &amount) != SIMCORE_OK) {
        return -1;
    }
    return amount;
}

static simcore_provisions_view_t provisions_of(simcore_world_t *world) {
    simcore_provisions_view_t view = { 0 };
    simcore_get_provisions(world, &view);
    return view;
}

static uint32_t plan_possible(simcore_world_t *world) {
    uint32_t possible = 99;
    simcore_plan_recruit(world, &possible, NULL);
    return possible;
}

static int recruit(simcore_world_t *world, uint32_t want, uint32_t *arrived) {
    return (int)simcore_recruit(world, want, arrived);
}

void run_migration_tests(void) {
    uint32_t arrived = 0;

    /* Ohne Lager gibt es keine Zuwanderung. */
    simcore_world_t *camp = new_world(7001);
    CHECK("Zuwanderung ohne Lager wird abgelehnt",
        camp && plan_possible(camp) == 0
        && recruit(camp, 3, &arrived) == SIMCORE_ERR_SITE_NOT_FOUND
        && citizens_of(camp) == 0);

    /* Mit Lager, aber ohne Vorrat: keine Ankunft, kein Zustandswechsel. */
    simcore_world_t *bare = new_world(7002);
    CHECK("Zuwanderung ohne Vorrat wird abgelehnt",
        bare && add_site(bare, STORE, SIMCORE_SITE_STORE_TENT, 0, 0)
        && plan_possible(bare) == 0
        && recruit(bare, 3, &arrived) == SIMCORE_ERR_INSUFFICIENT_RESOURCE
        && citizens_of(bare) == 0 && store_of(bare) == 0);

    /* Vorrat begrenzt die Zahl: drei Rationen plus Rest decken genau drei. */
    simcore_world_t *gate = new_world(7003);
    CHECK("Vorrat begrenzt die Aufnahme",
        gate && add_site(gate, STORE, SIMCORE_SITE_STORE_TENT, 0, 0)
        && add_lot(gate, STORE, SIMCORE_RES_BERRY, 3 * RATION + 10)
        && plan_possible(gate) == 3);
    CHECK("Zuwanderer kommen an und kosten je eine Ration",
        recruit(gate, 5, &arrived) == SIMCORE_OK && arrived == 3
        && citizens_of(gate) == 3 && store_of(gate) == 10
        && provisions_of(gate).arrivals == 3);
    simcore_citizen_view_t first_new = { 0 };
    simcore_citizen_view_t third_new = { 0 };
    CHECK("Kennungen laufen aufsteigend weiter",
        citizen(gate, 0, &first_new) && citizen(gate, 2, &third_new)
        && first_new.id == 1 && third_new.id == 3);
    CHECK("Ohne Vorrat keine zweite Welle",
        recruit(gate, 1, &arrived) == SIMCORE_ERR_INSUFFICIENT_RESOURCE
        && citizens_of(gate) == 3);
    CHECK("Ohne Wunsch keine Ankunft",
        recruit(gate, 0, &arrived) == SIMCORE_ERR_INVALID_ARG
        && citizens_of(gate) == 3);

    /* Vorratslage steigt in Stufen, nicht sprunghaft. */
    simcore_world_t *quiet = new_world(7004);
    CHECK("Volle Ration heißt ruhig",
        quiet && add_site(quiet, STORE, SIMCORE_SITE_STORE_TENT, 0, 0)
        && add_lot(quiet, STORE, SIMCORE_RES_BERRY, 84000)
        && provisions_of(quiet).level == 0
        && provisions_of(quiet).missing_milli == 0);

    simcore_world_t *thin = new_world(7005);
    CHECK("Unter der Tagesration wird es knapp",
        thin && add_site(thin, STORE, SIMCORE_SITE_STORE_TENT, 0, 0)
        && add_lot(thin, STORE, SIMCORE_RES_BERRY, 40000)
        && provisions_of(thin).level == 1
        && provisions_of(thin).missing_milli == 2000);

    simcore_world_t *empty = new_world(7006);
    CHECK("Leeres Lager ist Hunger, kein Ende",
        empty && add_site(empty, STORE, SIMCORE_SITE_STORE_TENT, 0, 0)
        && provisions_of(empty).level == 2
        && provisions_of(empty).missing_milli == 42000);

    simcore_world_t *weak = new_world(7007);
    CHECK("Hungernde Personen zeigen Schwäche",
        weak && add_site(weak, STORE, SIMCORE_SITE_STORE_TENT, 0, 0)
        && add_citizen(weak, 1, 950, 900)
        && provisions_of(weak).level == 3
        && provisions_of(weak).critical == 1
        && provisions_of(weak).hungry == 1);

    simcore_world_t *doomed = new_world(7008);
    CHECK("Am Anschlag steht die letzte Stufe",
        doomed && add_site(doomed, STORE, SIMCORE_SITE_STORE_TENT, 0, 0)
        && add_citizen(doomed, 1, 1000, 900)
        && provisions_of(doomed).level == 4);

    /* Der Tod kommt am Tageswechsel, nicht mitten im Tag. */
    simcore_world_t *dying = new_world(7009);
    CHECK("Am Anschlag stirbt niemand mitten im Tag",
        dying && add_site(dying, STORE, SIMCORE_SITE_STORE_TENT, 0, 0)
        && add_citizen(dying, 1, 1000, 900)
        && tick_to(dying, 100) && citizens_of(dying) == 1
        && provisions_of(dying).deaths == 0);
    CHECK("Ein Tag ohne Ration tötet noch nicht",
        tick_to(dying, 144) && citizens_of(dying) == 1
        && provisions_of(dying).deaths == 0
        && provisions_of(dying).level == 4);
    CHECK("Der zweite Tag ohne Mahlzeit tötet",
        tick_to(dying, 288) && citizens_of(dying) == 0
        && provisions_of(dying).deaths == 1);
    CHECK("Ein Toter bleibt tot",
        tick_to(dying, 432) && citizens_of(dying) == 0
        && provisions_of(dying).deaths == 1);

    simcore_world_t *fed = new_world(7010);
    CHECK("Mit Vorrat überlebt der Tageswechsel",
        fed && add_site(fed, STORE, SIMCORE_SITE_STORE_TENT, 0, 0)
        && add_lot(fed, STORE, SIMCORE_RES_BERRY, 42000)
        && add_citizen(fed, 1, 500, 900)
        && tick_to(fed, 144) && citizens_of(fed) == 1
        && provisions_of(fed).deaths == 0);

    /* Tote und Ankünfte gehören in den Save, sonst wäre der Stand nach dem
       Laden ein anderer. Zuwanderer schreiben genau die Bilanz mehr als
       dieselben Personen, die beim Seeding angekommen sind. */
    simcore_world_t *ledger = new_world(7011);
    simcore_world_t *control = new_world(7011);
    int built = ledger && control
        && add_site(ledger, STORE, SIMCORE_SITE_STORE_TENT, 0, 0)
        && add_lot(ledger, STORE, SIMCORE_RES_BERRY, 6 * RATION)
        && add_site(control, STORE, SIMCORE_SITE_STORE_TENT, 0, 0)
        && add_lot(control, STORE, SIMCORE_RES_BERRY, 6 * RATION)
        && add_citizen(control, 1, 0, 800)
        && add_citizen(control, 2, 0, 800);
    size_t control_size = 0;
    size_t ledger_size = 0;
    CHECK("Ankunft schreibt die Bilanz in den Save",
        built && simcore_save_size(control, &control_size) == SIMCORE_OK
        && recruit(ledger, 2, &arrived) == SIMCORE_OK && arrived == 2
        && simcore_save_size(ledger, &ledger_size) == SIMCORE_OK
        && ledger_size == control_size + LEDGER_BYTES);

    /* Trauerfall: leeres Lager, eine Person am Anschlag, ein Tageswechsel. */
    simcore_world_t *grieving = new_world(7012);
    int mourned = grieving && add_site(grieving, STORE, SIMCORE_SITE_STORE_TENT, 0, 0)
        && add_citizen(grieving, 1, 1000, 900)
        && tick_to(grieving, 288);
    CHECK("Der Tod wird gezählt und die Person entfernt",
        mourned && provisions_of(grieving).deaths == 1
        && provisions_of(grieving).citizens == 0);
    simcore_provisions_view_t before = provisions_of(grieving);
    simcore_world_t *reloaded = new_world(7012);
    size_t bytes = 0;
    uint8_t *blob = NULL;
    int saved = mourned && simcore_save_size(grieving, &bytes) == SIMCORE_OK
        && (blob = (uint8_t *)malloc(bytes)) != NULL
        && simcore_save(grieving, blob, bytes) == SIMCORE_OK
        && reloaded && simcore_load(reloaded, blob, bytes) == SIMCORE_OK;
    CHECK("Bilanz überlebt das Laden",
        saved && provisions_of(reloaded).deaths == before.deaths
        && provisions_of(reloaded).arrivals == before.arrivals
        && provisions_of(reloaded).citizens == before.citizens
        && hashes_equal(grieving, reloaded));
    free(blob);
    if (reloaded) {
        simcore_destroy(reloaded);
    }
    /* Slot 24 ist ein Spiegel des Ticks. Ein manipulierter Stand mit einem
       abweichenden Wert ist kein zweiter Zeitstand, sondern defekt. */
    simcore_world_t *tampered = new_world(7012);
    size_t tampered_bytes = 0;
    uint8_t *tampered_blob = NULL;
    int tampered_ready = mourned
        && simcore_save_size(grieving, &tampered_bytes) == SIMCORE_OK
        && (tampered_blob = (uint8_t *)malloc(tampered_bytes)) != NULL
        && simcore_save(grieving, tampered_blob, tampered_bytes) == SIMCORE_OK;
    if (tampered_ready) {
        tampered_blob[24] ^= 1u;
        uint8_t digest[32];
        if (simcore_sha256(tampered_blob, tampered_bytes - 8, digest) == SIMCORE_OK) {
            memcpy(tampered_blob + tampered_bytes - 8, digest, 8);
        } else {
            tampered_ready = 0;
        }
    }
    CHECK("Ein abweichender Zeitspiegel wird abgewiesen",
        tampered_ready && tampered
        && simcore_load(tampered, tampered_blob, tampered_bytes)
            == SIMCORE_ERR_SAVE_CORRUPT);
    free(tampered_blob);
    if (tampered) {
        simcore_destroy(tampered);
    }
    if (control) {
        simcore_destroy(control);
    }
    if (grieving) {
        simcore_destroy(grieving);
    }

    if (camp) simcore_destroy(camp);
    if (bare) simcore_destroy(bare);
    if (gate) simcore_destroy(gate);
    if (quiet) simcore_destroy(quiet);
    if (thin) simcore_destroy(thin);
    if (empty) simcore_destroy(empty);
    if (weak) simcore_destroy(weak);
    if (doomed) simcore_destroy(doomed);
    if (dying) simcore_destroy(dying);
    if (fed) simcore_destroy(fed);
    if (ledger) simcore_destroy(ledger);
}
