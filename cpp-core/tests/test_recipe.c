/* Arbeit mit Werkzeug und Rezept: eine Sammelstätte plus Werkzeug erzeugt das
   Rezept-Ergebnis statt einer Rohstoffladung.

   Die Prüfungen laufen über die öffentliche API. Rezepte meldet der Test selbst
   an — der Kern kennt keine Zahlen aus content/. Geprüft wird die Regel selbst:
   Ort, Werkzeug, Material, Ergebnis, und was bei fehlendem Werkzeug passiert. */
#include "test_harness.h"

#define STORE_ID 1
#define TREE_ID 2
#define BUSH_ID 3
#define RECIPE_CHOP 10
#define RECIPE_SIMPLE 11
#define RECIPE_MATERIAL 12
#define RECIPE_WRONG_SITE 13
#define RECIPE_HAND 14
#define CYCLE_TICKS 50

/* Rezept anmelden: Ort, Werkzeug, Material und Ergebnis wie aus content/. */
static int define(simcore_world_t *world, uint32_t id, int site_type, int tool,
                  int input, int64_t input_amount, int output, int64_t output_amount) {
    simcore_recipe_t recipe = {
        id, site_type, tool, input, input_amount, output, output_amount,
        (int32_t)SIMCORE_DOMAIN_EXTRACTION, 0
    };
    return simcore_define_recipe(world, &recipe);
}

static int craft(simcore_world_t *world, int citizen_id, int recipe_id) {
    simcore_command_t_payload command = { SIMCORE_CMD_ASSIGN_RECIPE, citizen_id, recipe_id, 0, 0 };
    return simcore_dispatch(world, &command);
}

static int64_t lot(simcore_world_t *world, int site, int resource) {
    int64_t amount = -1;
    if (simcore_get_site_resource(world, (uint32_t)site, (simcore_resource_t)resource, &amount)
        != SIMCORE_OK) {
        return -1;
    }
    return amount;
}

static int recipe_of(simcore_world_t *world, int index) {
    simcore_citizen_view_t view = { 0 };
    if (!citizen(world, index, &view)) {
        return -1;
    }
    return (int)view.work_recipe;
}

static int workplace_of(simcore_world_t *world, int index) {
    simcore_citizen_view_t view = { 0 };
    if (!citizen(world, index, &view)) {
        return -1;
    }
    return (int)view.workplace;
}

static int hash_of(simcore_world_t *world, uint8_t out[32]) {
    return simcore_get_hash(world, out);
}

/* Siedlung ohne Mahlzeiten: Lager mit Ast und Steinaxt, Wald mit Ästen, Staude. */
static simcore_world_t *workshop(uint64_t seed, int with_tool) {
    simcore_world_t *world = NULL;
    simcore_config_t config = { seed, 10, 144, 0, SIMCORE_RES_BERRY, 875, 1000, 400, 700, 300 };
    if (simcore_create(&world) != SIMCORE_OK) {
        return NULL;
    }
    if (simcore_init(world, &config) != SIMCORE_OK) {
        simcore_destroy(world);
        return NULL;
    }
    int built = add_site(world, STORE_ID, SIMCORE_SITE_STORE_TENT, 0, 0)
        && add_site(world, TREE_ID, SIMCORE_SITE_TREE, 3, 0)
        && add_site(world, BUSH_ID, SIMCORE_SITE_BUSH, 4, 0)
        && add_lot(world, STORE_ID, SIMCORE_RES_BRANCH, 5000)
        && add_lot(world, TREE_ID, SIMCORE_RES_BRANCH, 5000)
        && add_citizen(world, 1, 100, 900);
    if (with_tool) {
        built = built && add_lot(world, STORE_ID, SIMCORE_RES_STONE_AXE, 1);
    }
    if (!built) {
        simcore_destroy(world);
        return NULL;
    }
    return world;
}

void run_recipe_tests(void) {
    /* Anmelden: Rezept mit Werkzeug, Ergebnis Rohholz, Material Ast. */
    simcore_world_t *world = workshop(801, 1);
    int defined = world
        && define(world, RECIPE_CHOP, SIMCORE_SITE_TREE, SIMCORE_RES_STONE_AXE,
                  SIMCORE_RES_BRANCH, 500, SIMCORE_RES_WOOD_LOG, 1000) == SIMCORE_OK;
    CHECK("Ein Rezept lässt sich anmelden", defined);

    /* Ohne Werkzeug im Lager wird die Zuweisung abgewiesen und nichts gesetzt. */
    simcore_world_t *bare = workshop(802, 0);
    uint8_t bare_before[32];
    uint8_t bare_after[32];
    int refuses = bare
        && define(bare, RECIPE_CHOP, SIMCORE_SITE_TREE, SIMCORE_RES_STONE_AXE,
                  SIMCORE_RES_BRANCH, 500, SIMCORE_RES_WOOD_LOG, 1000) == SIMCORE_OK
        && hash_of(bare, bare_before) == SIMCORE_OK
        && craft(bare, 1, RECIPE_CHOP) == SIMCORE_ERR_TOOL_MISSING
        && hash_of(bare, bare_after) == SIMCORE_OK;
    CHECK("Ohne Werkzeug wird das Rezept abgewiesen und nichts verändert",
          refuses && memcmp(bare_before, bare_after, 32) == 0
          && recipe_of(bare, 0) == 0 && workplace_of(bare, 0) == 0);

    /* Mit Werkzeug: die Person nimmt Rezept und Ort an. */
    int taken = world && craft(world, 1, RECIPE_CHOP) == SIMCORE_OK
        && recipe_of(world, 0) == RECIPE_CHOP && workplace_of(world, 0) == TREE_ID;
    CHECK("Mit Werkzeug nimmt die Person Rezept und Arbeitsplatz an", taken);

    /* Handsammeln: die Stätte selbst ist die Quelle; der Vorrat dort wird
       verbraucht, das Ergebnis steht danach im Lager. */
    simcore_world_t *hands = workshop(809, 0);
    int hands_ready = hands
        && define(hands, RECIPE_HAND, SIMCORE_SITE_TREE, -1, -1, 0,
                  SIMCORE_RES_BRANCH, 1000) == SIMCORE_OK
        && craft(hands, 1, RECIPE_HAND) == SIMCORE_OK
        && recipe_of(hands, 0) == RECIPE_HAND
        && simcore_tick(hands, CYCLE_TICKS) == SIMCORE_OK
        && lot(hands, STORE_ID, SIMCORE_RES_BRANCH) == 6000
        && lot(hands, TREE_ID, SIMCORE_RES_BRANCH) == 4000
        && lot(hands, STORE_ID, SIMCORE_RES_WOOD_LOG) == 0;
    CHECK("Handsammeln verbraucht die Quelle und bucht das Ergebnis", hands_ready);

    simcore_world_t *empty = workshop(810, 0);
    int empty_ready = empty
        && define(empty, RECIPE_HAND, SIMCORE_SITE_TREE, -1, -1, 0,
                  SIMCORE_RES_BRANCH, 1000) == SIMCORE_OK
        && simcore_dispatch(empty, &(simcore_command_t_payload){
               SIMCORE_CMD_CONSUME_LOT, TREE_ID, SIMCORE_RES_BRANCH, 5000, 0 })
            == SIMCORE_OK
        && craft(empty, 1, RECIPE_HAND) == SIMCORE_OK
        && simcore_tick(empty, CYCLE_TICKS) == SIMCORE_OK
        && lot(empty, STORE_ID, SIMCORE_RES_BRANCH) == 5000
        && lot(empty, TREE_ID, SIMCORE_RES_BRANCH) == 0;
    CHECK("Ohne Quelle liefert Handsammeln nichts", empty_ready);

    /* Der Baum ist eine endliche Quelle: nach dem Aufbrauchen bleibt er leer,
       waechst nicht nach, und `chop_log` bucht den Ast-Eingang am Baum ab. */
    simcore_world_t *finite = workshop(811, 1);
    int finite_ok = finite
        && simcore_dispatch(finite, &(simcore_command_t_payload){
               SIMCORE_CMD_CONSUME_LOT, TREE_ID, SIMCORE_RES_BRANCH, 5000, 0 })
            == SIMCORE_OK
        && define(finite, RECIPE_CHOP, SIMCORE_SITE_TREE, SIMCORE_RES_STONE_AXE,
                  SIMCORE_RES_BRANCH, 500, SIMCORE_RES_WOOD_LOG, 1000) == SIMCORE_OK
        && craft(finite, 1, RECIPE_CHOP) == SIMCORE_ERR_INSUFFICIENT_RESOURCE
        && simcore_tick(finite, 144) == SIMCORE_OK
        && lot(finite, TREE_ID, SIMCORE_RES_BRANCH) == 0
        && lot(finite, STORE_ID, SIMCORE_RES_BRANCH) == 5000;
    CHECK("Ein Baum ist endlich und waechst nicht nach", finite_ok);

    /* Ablehnungen: unbekanntes Rezept, unbekannte Person, Stätte fehlt. */
    CHECK("Ein unbekanntes Rezept wird abgewiesen",
          world && craft(world, 1, 999) == SIMCORE_ERR_RECIPE_NOT_FOUND
          && recipe_of(world, 0) == RECIPE_CHOP);
    CHECK("Eine unbekannte Person wird abgewiesen",
          world && craft(world, 99, RECIPE_CHOP) == SIMCORE_ERR_CITIZEN_NOT_FOUND);
    int site_missing = world
        && define(world, RECIPE_WRONG_SITE, SIMCORE_SITE_COAL_NODE, SIMCORE_RES_STONE_AXE,
                  -1, 0, SIMCORE_RES_COAL, 1000) == SIMCORE_OK
        && craft(world, 1, RECIPE_WRONG_SITE) == SIMCORE_ERR_RECIPE_SITE
        && recipe_of(world, 0) == RECIPE_CHOP;
    CHECK("Ohne passende Stätte wird das Rezept abgewiesen", site_missing);

    /* Der Zyklus: Ergebnis statt Rohstoffladung. */
    int cycled = world && simcore_tick(world, CYCLE_TICKS) == SIMCORE_OK;
    int64_t wood = lot(world, STORE_ID, SIMCORE_RES_WOOD_LOG);
    int64_t branch = lot(world, STORE_ID, SIMCORE_RES_BRANCH);
    int64_t tree = lot(world, TREE_ID, SIMCORE_RES_BRANCH);
    CHECK("Das Rezept erzeugt das Ergebnis statt einer Rohstoffladung",
          cycled && wood == 1000 && branch == 5000 && tree == 4500);

    /* Ohne Rezept bleibt es bei der Rohstoffladung aus der Stätte. */
    simcore_world_t *plain = workshop(803, 1);
    int plain_ready = plain
        && define(plain, RECIPE_CHOP, SIMCORE_SITE_TREE, SIMCORE_RES_STONE_AXE,
                  SIMCORE_RES_BRANCH, 500, SIMCORE_RES_WOOD_LOG, 1000) == SIMCORE_OK
        && simcore_dispatch(plain, &(simcore_command_t_payload){ SIMCORE_CMD_ASSIGN_WORK, 1, TREE_ID, 0, 0 })
            == SIMCORE_OK
        && simcore_tick(plain, CYCLE_TICKS) == SIMCORE_OK;
    CHECK("Ohne Rezept bleibt die Rohstoffladung aus der Stätte",
          plain_ready && lot(plain, STORE_ID, SIMCORE_RES_WOOD_LOG) == 0
          && lot(plain, STORE_ID, SIMCORE_RES_BRANCH) == 6000
          && lot(plain, TREE_ID, SIMCORE_RES_BRANCH) == 4000);

    /* Material fehlt: keine Buchung, und der Rohstoff wird nicht ersatzweise geliefert. */
    simcore_world_t *shortage = workshop(804, 1);
    int shortage_ready = shortage
        && define(shortage, RECIPE_MATERIAL, SIMCORE_SITE_TREE, SIMCORE_RES_STONE_AXE,
                  SIMCORE_RES_STONE, 9000, SIMCORE_RES_WOOD_LOG, 1000) == SIMCORE_OK
        && craft(shortage, 1, RECIPE_MATERIAL) == SIMCORE_ERR_INSUFFICIENT_RESOURCE;
    CHECK("Fehlt das Material, wird das Rezept abgewiesen", shortage_ready);

    /* Werkzeug verschwindet nach der Zuweisung: der Zyklus bucht nichts. */
    simcore_world_t *lost = workshop(805, 1);
    uint8_t lost_before[32];
    uint8_t lost_after[32];
    int lost_ready = lost
        && define(lost, RECIPE_CHOP, SIMCORE_SITE_TREE, SIMCORE_RES_STONE_AXE,
                  SIMCORE_RES_BRANCH, 500, SIMCORE_RES_WOOD_LOG, 1000) == SIMCORE_OK
        && craft(lost, 1, RECIPE_CHOP) == SIMCORE_OK
        && simcore_dispatch(lost, &(simcore_command_t_payload){
               SIMCORE_CMD_TRANSFER_LOT, STORE_ID, TREE_ID, SIMCORE_RES_STONE_AXE, 1 }) == SIMCORE_OK
        && hash_of(lost, lost_before) == SIMCORE_OK
        && simcore_tick(lost, CYCLE_TICKS) == SIMCORE_OK
        && hash_of(lost, lost_after) == SIMCORE_OK;
    CHECK("Ohne Werkzeug im Lager bucht der Zyklus nichts",
          lost_ready && lot(lost, STORE_ID, SIMCORE_RES_WOOD_LOG) == 0
          && lot(lost, STORE_ID, SIMCORE_RES_BRANCH) == 5000
          && memcmp(lost_before, lost_after, 32) != 0);

    /* Rezept ist Simulationszustand: der Hash ändert sich mit der Zuweisung,
       zwei gleiche Läufe bleiben gleich. */
    simcore_world_t *first = workshop(806, 1);
    simcore_world_t *second = workshop(806, 1);
    uint8_t plain_hash[32];
    uint8_t recipe_hash[32];
    uint8_t second_hash[32];
    int compared = first && second
        && define(first, RECIPE_CHOP, SIMCORE_SITE_TREE, SIMCORE_RES_STONE_AXE,
                  SIMCORE_RES_BRANCH, 500, SIMCORE_RES_WOOD_LOG, 1000) == SIMCORE_OK
        && define(second, RECIPE_CHOP, SIMCORE_SITE_TREE, SIMCORE_RES_STONE_AXE,
                  SIMCORE_RES_BRANCH, 500, SIMCORE_RES_WOOD_LOG, 1000) == SIMCORE_OK
        && hash_of(first, plain_hash) == SIMCORE_OK
        && craft(first, 1, RECIPE_CHOP) == SIMCORE_OK
        && craft(second, 1, RECIPE_CHOP) == SIMCORE_OK
        && hash_of(first, recipe_hash) == SIMCORE_OK
        && hash_of(second, second_hash) == SIMCORE_OK;
    CHECK("Das Rezept ist Simulationszustand und ändert den Hash",
          compared && memcmp(plain_hash, recipe_hash, 32) != 0);
    CHECK("Zwei Läufe mit demselben Rezept ergeben denselben Hash",
          compared && memcmp(recipe_hash, second_hash, 32) == 0);

    /* Aufheben: 0 nimmt das Rezept weg, die Arbeit am Ort bleibt. */
    CHECK("Rezept 0 hebt nur das Rezept auf",
          world && craft(world, 1, 0) == SIMCORE_OK
          && recipe_of(world, 0) == 0 && workplace_of(world, 0) == TREE_ID);

    /* Save und Load behalten das Rezept. */
    simcore_world_t *saved = workshop(807, 1);
    int saved_ready = saved
        && define(saved, RECIPE_CHOP, SIMCORE_SITE_TREE, SIMCORE_RES_STONE_AXE,
                  SIMCORE_RES_BRANCH, 500, SIMCORE_RES_WOOD_LOG, 1000) == SIMCORE_OK
        && craft(saved, 1, RECIPE_CHOP) == SIMCORE_OK;
    size_t size = 0;
    uint8_t *buffer = NULL;
    int written = saved_ready && simcore_save_size(saved, &size) == SIMCORE_OK && size > 0
        && (buffer = (uint8_t *)malloc(size)) != NULL
        && simcore_save(saved, buffer, size) == SIMCORE_OK;
    simcore_world_t *loaded = workshop(807, 1);
    CHECK("Das Rezept überlebt Save und Load",
          written && loaded && simcore_load(loaded, buffer, size) == SIMCORE_OK
          && recipe_of(loaded, 0) == RECIPE_CHOP && hashes_equal(saved, loaded));

    /* Alter Stand (Version 7) lädt weiter: Arbeitsplatz ja, Rezept nein. */
    int legacy_ok = 0;
    if (written) {
        uint32_t sites = 0;
        uint32_t citizens = 0;
        uint32_t rooms = 0;
        simcore_get_site_count(saved, &sites);
        simcore_get_citizen_count(saved, &citizens);
        simcore_get_room_count(saved, &rooms);
        size_t prefix = (size_t)104 + (size_t)sites * 568u;
        size_t tail = (size_t)24 * (size_t)rooms + 48u + 8u;
        size_t legacy_size = prefix + (size_t)citizens * 40u + tail;
        uint8_t *legacy = (uint8_t *)malloc(legacy_size);
        if (legacy) {
            memcpy(legacy, buffer, prefix);
            for (uint32_t i = 0; i < citizens; ++i) {
                memcpy(legacy + prefix + (size_t)i * 40u,
                       buffer + prefix + (size_t)i * 56u,
                       40u);
            }
            memcpy(legacy + prefix + (size_t)citizens * 40u,
                   buffer + prefix + (size_t)citizens * 56u,
                   tail);
            legacy[4] = 7;
            legacy[5] = 0;
            legacy[6] = 0;
            legacy[7] = 0;
            uint8_t digest[32];
            if (simcore_sha256(legacy, legacy_size - 8, digest) == SIMCORE_OK) {
                memcpy(legacy + legacy_size - 8, digest, 8);
                simcore_world_t *old = workshop(807, 1);
                legacy_ok = old && simcore_load(old, legacy, legacy_size) == SIMCORE_OK
                    && recipe_of(old, 0) == 0 && workplace_of(old, 0) == TREE_ID;
                if (old) {
                    simcore_destroy(old);
                }
            }
            free(legacy);
        }
    }
    CHECK("Ein Stand der Version 7 lädt mit Arbeitsplatz und ohne Rezept", legacy_ok);

    /* Die Rezepttabelle ist begrenzt: das neunte Rezept wird abgewiesen. */
    simcore_world_t *full = workshop(808, 1);
    int limit_hit = 0;
    if (full) {
        int ok = 1;
        for (uint32_t index = 0; index < SIMCORE_MAX_RECIPES && ok; ++index) {
            ok = define(full, 200u + index, SIMCORE_SITE_TREE, -1, -1, 0,
                        SIMCORE_RES_WOOD_LOG, 1) == SIMCORE_OK;
        }
        limit_hit = ok && define(full, 300, SIMCORE_SITE_TREE, -1, -1, 0,
                                 SIMCORE_RES_WOOD_LOG, 1) == SIMCORE_ERR_RECIPE_LIMIT;
    }
    CHECK("Mehr als die angemeldete Höchstzahl Rezepte wird abgewiesen", limit_hit);

    free(buffer);
    simcore_destroy(loaded);
    simcore_destroy(saved);
    simcore_destroy(first);
    simcore_destroy(second);
    simcore_destroy(lost);
    simcore_destroy(shortage);
    simcore_destroy(empty);
    simcore_destroy(hands);
    simcore_destroy(plain);
    simcore_destroy(bare);
    simcore_destroy(world);
    simcore_destroy(full);
}
