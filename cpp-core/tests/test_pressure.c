/* Expansionsdruck, Stagnationsdruck und Eroberung.

   Geprüft wird über die öffentliche API: beide Drücke steigen in Stufen und
   fallen wieder, wenn die Siedlung aufholt; Nachbarn rüsten auf, solange sie
   steht. Die Eroberung der Heimat ist Besatzung, kein Ende. Das einzige Ende
   ist die leere Siedlung; game_over folgt der Zahl der Bewohner. */
#include "test_harness.h"

#define DAY 144
#define STORE 1
#define STONES 200
#define BREAD 20000000

static simcore_world_t *settlement(uint64_t seed, int citizens, int stones, int bread) {
    simcore_world_t *world = new_world(seed);
    if (!world) {
        return NULL;
    }
    int ok = add_site(world, STORE, SIMCORE_SITE_STORE_TENT, 0, 0)
        && add_lot(world, STORE, SIMCORE_RES_STONE, stones)
        && add_lot(world, STORE, SIMCORE_RES_BERRY, bread);
    for (int id = 1; ok && id <= citizens; ++id) {
        ok = add_citizen(world, id, 100, 900);
    }
    if (!ok) {
        simcore_destroy(world);
        return NULL;
    }
    return world;
}

static simcore_pressure_view_t pressure_of(simcore_world_t *world) {
    simcore_pressure_view_t view = { 0 };
    simcore_get_pressure(world, &view);
    return view;
}

static simcore_status_view_t status_of(simcore_world_t *world) {
    simcore_status_view_t view = { 0 };
    simcore_get_status(world, &view);
    return view;
}

/* Druck ist eine Summe: jede fremde Nachbarregion trägt ihre Garnison genau
   einmal bei. Die Regel steht im Kern, der Test zählt dieselben Quellen. */
static int32_t neighbour_threat(simcore_world_t *world) {
    uint32_t count = 0;
    int32_t sum = 0;
    if (simcore_get_region_count(world, &count) != SIMCORE_OK) {
        return -1;
    }
    for (uint32_t i = 0; i < count; ++i) {
        simcore_region_view_t view = { 0 };
        if (simcore_get_region(world, i, &view) != SIMCORE_OK) {
            return -1;
        }
        if (view.faction != SIMCORE_FACTION_PLAYER
            && view.faction != SIMCORE_FACTION_NEUTRAL
            && view.neighbour_of_player) {
            sum += (int32_t)view.garrison;
        }
    }
    return sum;
}

/* Der schwächste erreichbare Nachbar: der erste bezahlbare Anspruch. */
static uint32_t weakest_neighbour(simcore_world_t *world) {
    for (uint32_t i = 0; i < SIMCORE_MAX_REGIONS; ++i) {
        simcore_region_view_t view = { 0 };
        if (simcore_get_region(world, i, &view) == SIMCORE_OK
            && view.faction != SIMCORE_FACTION_PLAYER && view.neighbour_of_player
            && view.claim_cost <= STONES) {
            return view.id;
        }
    }
    return 0;
}

static int claim_one(simcore_world_t *world) {
    uint32_t target = weakest_neighbour(world);
    return target > 0 && simcore_claim_region(world, target) == SIMCORE_OK;
}

void run_pressure_tests(void) {
    /* Am Anfang steht die Siedlung still, ohne eigenen Boden: kein
       Expansionsdruck, aber erreichbares Land ringsum. */
    simcore_world_t *fresh = settlement(20261128, 5, STONES, BREAD);
    simcore_pressure_view_t start = pressure_of(fresh);
    CHECK("Ohne eigene Regionen kein Expansionsdruck",
        fresh && start.claims == 0 && start.expansion_level == 0
        && start.open_neighbours > 0 && start.threat > 0
        && start.defense == 5 && start.supply_milli == 0
        && start.stagnation_level == 0);
    CHECK("Ein frischer Stand spielt",
        fresh && status_of(fresh).status == SIMCORE_STATUS_PLAYING
        && status_of(fresh).game_over == 0);

    /* Stagnation eskaliert mit den Tagen ohne neue Region. */
    simcore_world_t *idle = settlement(20261128, 5, STONES, BREAD);
    CHECK("Drei Tage ohne neue Region sind spürbar",
        idle && tick_to(idle, DAY * 3) && pressure_of(idle).idle_days == 3
        && pressure_of(idle).stagnation_level == 1);
    CHECK("Sechs Tage ohne neue Region sind hoch",
        idle && tick_to(idle, DAY * 3) && pressure_of(idle).stagnation_level == 2);
    CHECK("Neun Tage ohne neue Region sind kritisch",
        idle && tick_to(idle, DAY * 3) && pressure_of(idle).stagnation_level == 3);

    /* Zurückbleiben hat einen Preis: die Nachbarn rüsten auf. */
    simcore_world_t *rearm = settlement(20261128, 5, STONES, BREAD);
    simcore_region_view_t before = { 0 };
    simcore_region_view_t later = { 0 };
    int seen = rearm && simcore_get_region(rearm, 0, &before) == SIMCORE_OK;
    CHECK("Nachbarn rüsten auf, solange die Siedlung steht",
        seen && tick_to(rearm, DAY * 6)
        && simcore_get_region(rearm, 0, &later) == SIMCORE_OK
        && later.garrison == before.garrison + 1
        && later.claim_cost > before.claim_cost);

    simcore_world_t *late = settlement(20261128, 5, STONES, BREAD);
    CHECK("Wachsende Garnison macht den Anspruch unmöglich",
        late && tick_to(late, DAY * 30)
        && weakest_neighbour(late) > 0
        && simcore_claim_region(late, weakest_neighbour(late)) == SIMCORE_ERR_REGION_TOO_STRONG);

    /* Expansion erzeugt Druck — und kostet Versorgung. */
    simcore_world_t *expand = settlement(20261128, 5, STONES, BREAD);
    CHECK("Expansion erzeugt Druck",
        expand && claim_one(expand)
        && pressure_of(expand).claims == 1
        && pressure_of(expand).expansion_level >= 1
        && pressure_of(expand).defense == 7
        && pressure_of(expand).supply_milli == 875);
    CHECK("Druck summiert jede Nachbarregion genau einmal",
        fresh && pressure_of(fresh).threat == neighbour_threat(fresh)
        && expand && pressure_of(expand).threat == neighbour_threat(expand));

    simcore_pressure_view_t narrow = pressure_of(expand);
    for (int id = 6; expand && id <= 10; ++id) {
        add_citizen(expand, id, 100, 900);
    }
    CHECK("Mehr Menschen senken den Expansionsdruck",
        expand && pressure_of(expand).defense > narrow.defense
        && pressure_of(expand).expansion_level <= narrow.expansion_level);

    /* Ohne Expansion greift niemand an, auch nach vielen Tagen nicht. */
    simcore_world_t *quiet = settlement(20261128, 5, STONES, BREAD);
    CHECK("Ohne Expansion wird niemand erobert",
        quiet && tick_to(quiet, DAY * 400)
        && status_of(quiet).status == SIMCORE_STATUS_PLAYING
        && pressure_of(quiet).expansion_level == 0);

    /* Vorrat leer und einzelne Tote bleiben Zustände. */
    simcore_world_t *starving = settlement(20261128, 5, STONES, 0);
    CHECK("Vorrat leer und einzelne Tote sind kein Spielende",
        starving && tick_to(starving, DAY * 6)
        && pressure_of(starving).claims == 0
        && status_of(starving).status == SIMCORE_STATUS_PLAYING);

    /* Auch mit Anspruch: wer alle verliert, ist leer und game_over. */
    /* Genug für den Anspruch am ersten Tag, danach nichts mehr. */
    simcore_world_t *empty = settlement(20261128, 5, STONES, 42000);
    simcore_provisions_view_t graves = { 0 };
    int emptied = empty && claim_one(empty) && tick_to(empty, DAY * 400)
        && simcore_get_provisions(empty, &graves) == SIMCORE_OK;
    CHECK("Tod aller Bewohner ist das Spielende",
        emptied && pressure_of(empty).claims == 1 && graves.citizens == 0
        && graves.deaths >= 5 && status_of(empty).status == SIMCORE_STATUS_PLAYING
        && status_of(empty).game_over == 1);

    /* Mit Expansion kann der Ring geschlossen werden: Besatzung, kein Ende. */
    simcore_world_t *conquered = settlement(20261128, 5, STONES, BREAD);
    int expanded = conquered && claim_one(conquered);
    CHECK("Eroberung braucht eine Expansion",
        expanded && status_of(conquered).status == SIMCORE_STATUS_PLAYING);
    CHECK("Der Ring schließt sich am Tageswechsel",
        expanded && tick_to(conquered, DAY * 400)
        && status_of(conquered).status == SIMCORE_STATUS_CONQUERED
        && status_of(conquered).faction >= SIMCORE_FACTION_CROWN
        && status_of(conquered).faction <= SIMCORE_FACTION_MARCH);

    uint32_t home = 0;
    simcore_region_view_t home_view = { 0 };
    simcore_status_view_t end = status_of(conquered);
    CHECK("Die Heimat gehört danach der Macht",
        expanded && simcore_get_home_region(conquered, &home) == SIMCORE_OK
        && simcore_get_region(conquered, home, &home_view) == SIMCORE_OK
        && home_view.faction == end.faction);

    CHECK("Eroberung bleibt bestehen",
        expanded && tick_to(conquered, DAY * 5)
        && status_of(conquered).status == SIMCORE_STATUS_CONQUERED
        && status_of(conquered).faction == end.faction);

    /* Eroberung ist Zustand des Kerns: sie überlebt Save und Laden. */
    size_t size = 0;
    uint8_t *buffer = NULL;
    int saved = expanded && simcore_save_size(conquered, &size) == SIMCORE_OK
        && (buffer = (uint8_t *)malloc(size)) != NULL
        && simcore_save(conquered, buffer, size) == SIMCORE_OK;
    simcore_world_t *loaded = new_world(20261128);
    int restored = saved && loaded && simcore_load(loaded, buffer, size) == SIMCORE_OK;
    CHECK("Eroberung überlebt das Laden",
        restored && status_of(loaded).status == SIMCORE_STATUS_CONQUERED
        && status_of(loaded).faction == end.faction
        && hashes_equal(conquered, loaded));
    free(buffer);

    /* Territorium: die eigene Region liefert den Rohstoff, den die Heimat nicht
       selbst nachzieht. Die Heimat erzeugt hier Ast, Bruchstein und Beeren;
       Erz waechst nicht nach, also ist Erz der Tagesertrag. */
    simcore_world_t *land = settlement(20261128, 5, STONES, BREAD);
    int homestead = land
        && add_site(land, 2, SIMCORE_SITE_TREE, 2, 0)
        && set_yield(land, 2, SIMCORE_RES_BRANCH, 6000, 24000)
        && add_site(land, 3, SIMCORE_SITE_STONE_SCATTER, 3, 0)
        && set_yield(land, 3, SIMCORE_RES_STONE, 4000, 16000)
        && add_site(land, 4, SIMCORE_SITE_BUSH, 4, 0)
        && set_yield(land, 4, SIMCORE_RES_BERRY, 50000, 120000);
    int32_t prize = 0;
    int32_t ore_value = 0;
    int landed = 0;
    for (uint32_t i = 0; homestead && i < SIMCORE_MAX_REGIONS && !landed; ++i) {
        simcore_region_view_t view = { 0 };
        if (simcore_get_region(land, i, &view) != SIMCORE_OK) continue;
        if (view.faction == SIMCORE_FACTION_PLAYER || !view.neighbour_of_player) continue;
        if (view.claim_cost > STONES || view.garrison > 5) continue;
        if (view.ore <= 0) continue;
        landed = simcore_claim_region(land, view.id) == SIMCORE_OK;
        prize = landed ? view.id : 0;
        ore_value = landed ? view.ore : 0;
    }
    uint32_t territories = 0;
    simcore_territory_view_t yield = { 0 };
    int read = landed && simcore_get_territory_count(land, &territories) == SIMCORE_OK
        && territories == 1 && simcore_get_territory(land, 0, &yield) == SIMCORE_OK
        && yield.region == (uint32_t)prize
        && yield.resource == SIMCORE_RES_IRON_ORE
        && yield.amount == (int64_t)(2 + ore_value / 20) * 1000;
    int64_t lot_before = 0;
    int64_t lot_after = 0;
    int measured = read
        && simcore_get_site_resource(land, STORE, SIMCORE_RES_IRON_ORE, &lot_before) == SIMCORE_OK
        && tick_to(land, DAY)
        && simcore_get_site_resource(land, STORE, SIMCORE_RES_IRON_ORE, &lot_after) == SIMCORE_OK;
    CHECK("Territorium: eigene Region liefert, was der Heimat fehlt",
        measured && yield.amount > 0 && lot_after - lot_before == yield.amount);

    if (land) simcore_destroy(land);
    if (loaded) simcore_destroy(loaded);
    if (fresh) simcore_destroy(fresh);
    if (idle) simcore_destroy(idle);
    if (rearm) simcore_destroy(rearm);
    if (late) simcore_destroy(late);
    if (expand) simcore_destroy(expand);
    if (quiet) simcore_destroy(quiet);
    if (starving) simcore_destroy(starving);
    if (empty) simcore_destroy(empty);
    if (conquered) simcore_destroy(conquered);
}
