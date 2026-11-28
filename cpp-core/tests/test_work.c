/* Arbeit am Ort: Person an eine Sammelstätte binden, Ertrag ins Lager buchen.

   Die Prüfungen laufen über die öffentliche API. Nur das Format der alten
   Save-Version 6 ist fest verdrahtet: es ist Geschichte und darf sich nicht
   still ändern. */
#include "test_harness.h"

#define DAY_TICKS 144
#define WORK_YIELD 1000
#define EAT_AT_HUNGER 700
#define RATION_MILLI 875

/* Save-Format Version 6, wie es ausgeliefert wurde: ohne Arbeitsplatz. */
#define V6_BASE 104u
#define V6_SITE_RECORD 568u
#define V6_CITIZEN_RECORD 36u
#define V6_ROOM_RECORD 24u
#define V6_WORLD_BLOCK 48u

static int assign(simcore_world_t *world, int citizen_id, int site_id) {
    simcore_command_t_payload command = { SIMCORE_CMD_ASSIGN_WORK, citizen_id, site_id, 0, 0 };
    return simcore_dispatch(world, &command);
}

static int workplace_of(simcore_world_t *world, int index) {
    simcore_citizen_view_t view = {0};
    if (!citizen(world, index, &view)) {
        return -1;
    }
    return (int)view.workplace;
}

static int cycles_of(simcore_world_t *world, int index) {
    simcore_citizen_view_t view = {0};
    if (!citizen(world, index, &view)) {
        return -1;
    }
    return (int)view.work_cycles;
}

static int64_t lot_of(simcore_world_t *world, int site, int resource) {
    int64_t amount = -1;
    if (simcore_get_site_resource(world, (uint32_t)site, (simcore_resource_t)resource, &amount)
        != SIMCORE_OK) {
        return -1;
    }
    return amount;
}

/* Welt ohne Tagesration: dann misst der Test nur die Arbeit, nicht das Essen. */
static simcore_world_t *world_without_meals(uint64_t seed) {
    simcore_world_t *world = NULL;
    simcore_config_t config = { seed, 10, DAY_TICKS, 0, SIMCORE_RES_BERRY, 875, 1000, 400, 700, 300 };
    if (simcore_create(&world) != SIMCORE_OK) {
        return NULL;
    }
    if (simcore_init(world, &config) != SIMCORE_OK) {
        simcore_destroy(world);
        return NULL;
    }
    return world;
}

void run_work_tests(void) {
    /* Zuweisung: annehmen, anzeigen, aufheben, ablehnen. */
    simcore_world_t *site_world = new_world(101);
    int built = site_world && add_site(site_world, 1, SIMCORE_SITE_STORE_TENT, 0, 0)
        && add_site(site_world, 2, SIMCORE_SITE_TREE, 3, 0)
        && add_site(site_world, 3, SIMCORE_SITE_FIREPIT, 0, 1)
        && add_citizen(site_world, 1, 150, 900);
    CHECK("Eine Person nimmt eine Arbeit am Ort an",
        built && assign(site_world, 1, 2) == SIMCORE_OK && workplace_of(site_world, 0) == 2);
    CHECK("Arbeit lässt sich wieder aufheben",
        assign(site_world, 1, 0) == SIMCORE_OK && workplace_of(site_world, 0) == 0);
    CHECK("Unbekannte Person und unbekannter Ort werden abgewiesen",
        assign(site_world, 99, 2) == SIMCORE_ERR_CITIZEN_NOT_FOUND
        && assign(site_world, 1, 99) == SIMCORE_ERR_SITE_NOT_FOUND);
    CHECK("Eine Feuerstelle ist kein Arbeitsplatz",
        assign(site_world, 1, 3) == SIMCORE_ERR_NO_WORKPLACE
        && assign(site_world, 1, 1) == SIMCORE_ERR_NO_WORKPLACE
        && workplace_of(site_world, 0) == 0);

    /* Ohne Arbeitsplatz entsteht kein Ertrag. */
    simcore_world_t *idle = world_without_meals(202);
    int idle_ready = idle && add_site(idle, 1, SIMCORE_SITE_STORE_TENT, 0, 0)
        && add_site(idle, 2, SIMCORE_SITE_TREE, 3, 0)
        && add_lot(idle, 2, SIMCORE_RES_BRANCH, 24000)
        && add_citizen(idle, 1, 150, 900);
    CHECK("Ohne Arbeitsplatz bleibt der Ertrag am Ort",
        idle_ready && tick_to(idle, 60)
        && lot_of(idle, 2, SIMCORE_RES_BRANCH) == 24000
        && lot_of(idle, 1, SIMCORE_RES_BRANCH) == 0
        && workplace_of(idle, 0) == 0);

    /* Mit Arbeitsplatz: je Zyklus genau eine Ladung ins Lager, nichts doppelt. */
    simcore_world_t *work = world_without_meals(202);
    int work_ready = work && add_site(work, 1, SIMCORE_SITE_STORE_TENT, 0, 0)
        && add_site(work, 2, SIMCORE_SITE_TREE, 3, 0)
        && add_lot(work, 2, SIMCORE_RES_BRANCH, 24000)
        && add_citizen(work, 1, 150, 900)
        && assign(work, 1, 2) == SIMCORE_OK;
    int cycles = 0;
    int delivered = 0;
    int conserved = 0;
    if (work_ready && tick_to(work, 60)) {
        cycles = cycles_of(work, 0);
        int64_t store = lot_of(work, 1, SIMCORE_RES_BRANCH);
        int64_t site = lot_of(work, 2, SIMCORE_RES_BRANCH);
        delivered = (cycles > 0 && store == (int64_t)cycles * WORK_YIELD
            && site == 24000 - (int64_t)cycles * WORK_YIELD);
        conserved = (store >= 0 && site >= 0 && store + site == 24000);
    }
    CHECK("Arbeit bringt je Zyklus eine Ladung ins Lager", work_ready && cycles > 0 && delivered);
    CHECK("Arbeit erzeugt keinen zweiten Bestand", work_ready && conserved);

    /* Leere Stätte: gearbeitet wird, geliefert nicht, und nichts wird negativ. */
    simcore_world_t *empty = world_without_meals(303);
    int empty_ready = empty && add_site(empty, 1, SIMCORE_SITE_STORE_TENT, 0, 0)
        && add_site(empty, 2, SIMCORE_SITE_TREE, 3, 0)
        && add_citizen(empty, 1, 150, 900)
        && assign(empty, 1, 2) == SIMCORE_OK;
    CHECK("Eine leere Stätte liefert nichts und bleibt bei null",
        empty_ready && tick_to(empty, 60)
        && cycles_of(empty, 0) > 0
        && lot_of(empty, 2, SIMCORE_RES_BRANCH) == 0
        && lot_of(empty, 1, SIMCORE_RES_BRANCH) == 0);

    /* Doppelte Arbeit an derselben Stätte: zwei Personen, zwei Ladungen. */
    simcore_world_t *pair = world_without_meals(404);
    int pair_ready = pair && add_site(pair, 1, SIMCORE_SITE_STORE_TENT, 0, 0)
        && add_site(pair, 2, SIMCORE_SITE_STONE_SCATTER, 4, 0)
        && add_lot(pair, 2, SIMCORE_RES_STONE, 16000)
        && add_citizen(pair, 1, 150, 900) && add_citizen(pair, 2, 150, 900)
        && assign(pair, 1, 2) == SIMCORE_OK && assign(pair, 2, 2) == SIMCORE_OK;
    int pair_exact = 0;
    if (pair_ready && tick_to(pair, 60)) {
        int64_t store = lot_of(pair, 1, SIMCORE_RES_STONE);
        int64_t site = lot_of(pair, 2, SIMCORE_RES_STONE);
        int total = cycles_of(pair, 0) + cycles_of(pair, 1);
        pair_exact = store == (int64_t)total * WORK_YIELD && store + site == 16000;
    }
    CHECK("Zwei Personen am selben Ort buchen jede Ladung einzeln", pair_ready && pair_exact);

    /* Zwei Läufe mit denselben Befehlen ergeben denselben Zustand. */
    simcore_world_t *left = world_without_meals(505);
    simcore_world_t *right = world_without_meals(505);
    int twin_ready = left && right
        && add_site(left, 1, SIMCORE_SITE_STORE_TENT, 0, 0) && add_site(left, 2, SIMCORE_SITE_TREE, 3, 0)
        && add_lot(left, 2, SIMCORE_RES_BRANCH, 24000) && add_citizen(left, 1, 150, 900)
        && add_site(right, 2, SIMCORE_SITE_TREE, 3, 0) && add_site(right, 1, SIMCORE_SITE_STORE_TENT, 0, 0)
        && add_lot(right, 2, SIMCORE_RES_BRANCH, 24000) && add_citizen(right, 1, 150, 900)
        && assign(left, 1, 2) == SIMCORE_OK && assign(right, 1, 2) == SIMCORE_OK
        && tick_to(left, 120) && tick_to(right, 120) && hashes_equal(left, right);
    CHECK("Arbeit ist über zwei Läufe deterministisch", twin_ready);

    /* Tagesration bleibt unberührt: 48 Mahlzeiten sind eine Ration, der Ertrag
       der Arbeit kommt zusätzlich und wird nicht gegen das Essen gebucht. */
    simcore_world_t *day = new_world(606);
    int day_ready = day && add_site(day, 1, SIMCORE_SITE_STORE_TENT, 0, 0)
        && add_site(day, 2, SIMCORE_SITE_TREE, 3, 0)
        && add_lot(day, 1, SIMCORE_RES_BERRY, 48 * RATION_MILLI)
        && add_lot(day, 2, SIMCORE_RES_BRANCH, 24000);
    for (int index = 0; day_ready && index < 48; ++index) {
        day_ready = add_citizen(day, index + 1, EAT_AT_HUNGER, 900);
    }
    day_ready = day_ready && assign(day, 1, 2) == SIMCORE_OK;
    int ration_intact = 0;
    if (day_ready && tick_to(day, DAY_TICKS)) {
        int64_t berries = lot_of(day, 1, SIMCORE_RES_BERRY);
        int64_t branch = lot_of(day, 1, SIMCORE_RES_BRANCH);
        ration_intact = berries == 0 && hunger_of(day) == 0
            && branch == (int64_t)cycles_of(day, 0) * WORK_YIELD;
    }
    CHECK("Arbeit bricht die Tagesration nicht", day_ready && ration_intact);

    /* Save und Load behalten den Arbeitsplatz. */
    simcore_world_t *saved = world_without_meals(707);
    int saved_ready = saved && add_site(saved, 1, SIMCORE_SITE_STORE_TENT, 0, 0)
        && add_site(saved, 2, SIMCORE_SITE_BUSH, 3, 0)
        && add_lot(saved, 2, SIMCORE_RES_BERRY, 50000)
        && add_citizen(saved, 1, 150, 900)
        && assign(saved, 1, 2) == SIMCORE_OK;
    size_t size = 0;
    uint8_t *buffer = NULL;
    int written = saved_ready && simcore_save_size(saved, &size) == SIMCORE_OK
        && size > 0 && (buffer = (uint8_t *)malloc(size)) != NULL
        && simcore_save(saved, buffer, size) == SIMCORE_OK;
    simcore_world_t *loaded = world_without_meals(707);
    CHECK("Der Arbeitsplatz überlebt Save und Load",
        written && loaded && simcore_load(loaded, buffer, size) == SIMCORE_OK
        && workplace_of(loaded, 0) == 2 && hashes_equal(saved, loaded));

    /* Alter Stand (Version 6) lädt weiter: Personen ohne Arbeitsplatz. */
    int legacy_ok = 0;
    if (written) {
        uint32_t sites = 0;
        uint32_t citizens = 0;
        uint32_t rooms = 0;
        simcore_get_site_count(saved, &sites);
        simcore_get_citizen_count(saved, &citizens);
        simcore_get_room_count(saved, &rooms);
        size_t prefix = (size_t)V6_BASE + (size_t)sites * V6_SITE_RECORD;
        size_t tail = (size_t)V6_ROOM_RECORD * (size_t)rooms + (size_t)V6_WORLD_BLOCK + 8u;
        size_t legacy_size = prefix + (size_t)citizens * V6_CITIZEN_RECORD + tail;
        uint8_t *legacy = (uint8_t *)malloc(legacy_size);
        if (legacy) {
            memcpy(legacy, buffer, prefix);
            /* Aus dem aktuellen Rekord die ersten 36 Byte übernehmen: Id,
               Bedürfnisse und Handlung stehen vorn, Rezept und Arbeitsplatz hinten. */
            for (uint32_t i = 0; i < citizens; ++i) {
                memcpy(legacy + prefix + (size_t)i * V6_CITIZEN_RECORD,
                       buffer + prefix + (size_t)i * 44u,
                       V6_CITIZEN_RECORD);
            }
            memcpy(legacy + prefix + (size_t)citizens * V6_CITIZEN_RECORD,
                   buffer + prefix + (size_t)citizens * 44u,
                   tail);
            legacy[4] = 6;
            legacy[5] = 0;
            legacy[6] = 0;
            legacy[7] = 0;
            uint8_t digest[32];
            if (simcore_sha256(legacy, legacy_size - 8, digest) == SIMCORE_OK) {
                memcpy(legacy + legacy_size - 8, digest, 8);
                simcore_world_t *old = world_without_meals(707);
                simcore_citizen_view_t view = {0};
                legacy_ok = old && simcore_load(old, legacy, legacy_size) == SIMCORE_OK
                    && workplace_of(old, 0) == 0 && citizen(old, 0, &view)
                    && view.id == 1 && view.hunger == 150;
                if (old) simcore_destroy(old);
            }
            free(legacy);
        }
    }
    CHECK("Ein Stand der Version 6 lädt mit Personen ohne Arbeitsplatz", legacy_ok);

    free(buffer);
    if (site_world) simcore_destroy(site_world);
    if (idle) simcore_destroy(idle);
    if (work) simcore_destroy(work);
    if (empty) simcore_destroy(empty);
    if (pair) simcore_destroy(pair);
    if (left) simcore_destroy(left);
    if (right) simcore_destroy(right);
    if (day) simcore_destroy(day);
    if (saved) simcore_destroy(saved);
    if (loaded) simcore_destroy(loaded);
}
