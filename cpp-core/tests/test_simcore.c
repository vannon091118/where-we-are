#include "simcore.h"

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "test_harness.h"

int tests_passed = 0;
int tests_failed = 0;

static int site_limit_is_enforced(void) {
    simcore_world_t *world = new_world(55);
    if (!world) return 0;
    int ok = 1;
    for (int id = 1; id <= SIMCORE_MAX_SITES; ++id) {
        if (!add_site(world, id, SIMCORE_SITE_TREE, id, 0)) ok = 0;
    }
    simcore_command_t_payload overflow = { SIMCORE_CMD_CREATE_SITE, SIMCORE_MAX_SITES + 1, SIMCORE_SITE_TREE, 0, 0 };
    ok = ok && simcore_dispatch(world, &overflow) == SIMCORE_ERR_SITE_LIMIT;
    simcore_destroy(world);
    return ok;
}

static int uninitialized_query_is_rejected(void) {
    simcore_world_t *world = NULL;
    int64_t tick = 0;
    if (simcore_create(&world) != SIMCORE_OK) {
        return 0;
    }
    int result = simcore_get_tick(world, &tick) == SIMCORE_ERR_NOT_INITIALIZED;
    simcore_destroy(world);
    return result;
}

int main(void) {
    simcore_world_t *world = new_world(123);
    CHECK("world initializes", world != NULL);
    CHECK("uninitialized reads rejected", uninitialized_query_is_rejected());
    CHECK("site limit enforced", site_limit_is_enforced());

    int64_t amount = 0;
    CHECK("create store site", add_site(world, 1, SIMCORE_SITE_STORE_TENT, 0, 0));
    CHECK("create work site", add_site(world, 7, SIMCORE_SITE_CLEAR_GROUND, 1, 1));

    simcore_command_t_payload duplicate = { SIMCORE_CMD_CREATE_SITE, 1, SIMCORE_SITE_TREE, 2, 2 };
    CHECK("duplicate site id rejected", simcore_dispatch(world, &duplicate) == SIMCORE_ERR_SITE_EXISTS);

    CHECK("add branch to store", add_lot(world, 1, SIMCORE_RES_BRANCH, 20));
    CHECK("add stone to store", add_lot(world, 1, SIMCORE_RES_STONE, 40));
    CHECK("local stock visible",
        simcore_get_site_resource(world, 1, SIMCORE_RES_BRANCH, &amount) == SIMCORE_OK && amount == 20);
    CHECK("aggregate is a read model",
        simcore_get_resource(world, SIMCORE_RES_BRANCH, &amount) == SIMCORE_OK && amount == 20);

    CHECK("transfer branch to worksite", transfer_lot(world, 1, 7, SIMCORE_RES_BRANCH, 3));
    CHECK("source decreased",
        simcore_get_site_resource(world, 1, SIMCORE_RES_BRANCH, &amount) == SIMCORE_OK && amount == 17);
    CHECK("destination increased",
        simcore_get_site_resource(world, 7, SIMCORE_RES_BRANCH, &amount) == SIMCORE_OK && amount == 3);
    CHECK("aggregate conserved",
        simcore_get_resource(world, SIMCORE_RES_BRANCH, &amount) == SIMCORE_OK && amount == 20);

    simcore_command_t_payload insufficient = {
        SIMCORE_CMD_TRANSFER_LOT, 1, 7, SIMCORE_RES_BRANCH, 999
    };
    CHECK("insufficient transfer rejected",
        simcore_dispatch(world, &insufficient) == SIMCORE_ERR_INSUFFICIENT_RESOURCE);
    CHECK("failed transfer is atomic",
        simcore_get_site_resource(world, 1, SIMCORE_RES_BRANCH, &amount) == SIMCORE_OK && amount == 17);

    simcore_command_t_payload missing = { SIMCORE_CMD_ADD_LOT, 99, SIMCORE_RES_BRANCH, 1, 0 };
    CHECK("unknown site rejected",
        simcore_dispatch(world, &missing) == SIMCORE_ERR_SITE_NOT_FOUND);
    simcore_command_t_payload negative = { SIMCORE_CMD_ADD_LOT, 1, SIMCORE_RES_BRANCH, -1, 0 };
    CHECK("negative lot rejected",
        simcore_dispatch(world, &negative) == SIMCORE_ERR_INVALID_ARG);

    simcore_command_t_payload max_destination = {
        SIMCORE_CMD_ADD_LOT, 7, SIMCORE_RES_WOOD_LOG, INT64_MAX, 0
    };
    simcore_command_t_payload one_source = {
        SIMCORE_CMD_ADD_LOT, 1, SIMCORE_RES_WOOD_LOG, 1, 0
    };
    CHECK("large local lot accepted",
        simcore_dispatch(world, &max_destination) == SIMCORE_OK
        && simcore_dispatch(world, &one_source) == SIMCORE_OK);
    simcore_command_t_payload overflow_transfer = {
        SIMCORE_CMD_TRANSFER_LOT, 1, 7, SIMCORE_RES_WOOD_LOG, 1
    };
    CHECK("destination overflow rejected",
        simcore_dispatch(world, &overflow_transfer) == SIMCORE_ERR_OVERFLOW);
    CHECK("overflow transfer is atomic",
        simcore_get_site_resource(world, 1, SIMCORE_RES_WOOD_LOG, &amount) == SIMCORE_OK
        && amount == 1);
    CHECK("aggregate overflow reported",
        simcore_get_resource(world, SIMCORE_RES_WOOD_LOG, &amount) == SIMCORE_ERR_OVERFLOW);

    simcore_command_t_payload consume = {
        SIMCORE_CMD_CONSUME_LOT, 1, SIMCORE_RES_STONE, 5, 0
    };
    CHECK("local consume", simcore_dispatch(world, &consume) == SIMCORE_OK);

    uint32_t site_type = 0;
    int32_t x = 0;
    int32_t y = 0;
    CHECK("site info",
        simcore_get_site_info(world, 7, &site_type, &x, &y) == SIMCORE_OK
        && site_type == SIMCORE_SITE_CLEAR_GROUND && x == 1 && y == 1);
    CHECK("site count",
        simcore_get_site_count(world, &site_type) == SIMCORE_OK && site_type == 2);

    simcore_world_t *left = new_world(777);
    simcore_world_t *right = new_world(777);
    CHECK("site ordering independent of creation order",
        add_site(left, 2, SIMCORE_SITE_TREE, 2, 0)
        && add_site(left, 1, SIMCORE_SITE_STORE_TENT, 0, 0)
        && add_lot(left, 1, SIMCORE_RES_BRANCH, 5)
        && add_site(right, 1, SIMCORE_SITE_STORE_TENT, 0, 0)
        && add_site(right, 2, SIMCORE_SITE_TREE, 2, 0)
        && add_lot(right, 1, SIMCORE_RES_BRANCH, 5)
        && hashes_equal(left, right));
    CHECK("batched ticks equivalent",
        simcore_tick(left, 10) == SIMCORE_OK
        && simcore_tick(right, 10) == SIMCORE_OK
        && hashes_equal(left, right));

    size_t save_size = 0;
    /* Version 10 hängt Können und Zähler an den Wissensblock: 1392 + 30. */
    CHECK("variable save size", simcore_save_size(world, &save_size) == SIMCORE_OK && save_size == 1422u);
    uint8_t *save = (uint8_t *)malloc(save_size);
    CHECK("save writes SCOR v12",
        save && simcore_save(world, save, save_size) == SIMCORE_OK
        && memcmp(save, "SCOR", 4) == 0 && save[4] == 12);

    simcore_world_t *loaded = new_world(0);
    CHECK("load preserves state",
        loaded && simcore_load(loaded, save, save_size) == SIMCORE_OK && hashes_equal(world, loaded));

    uint8_t before[32];
    uint8_t after[32];
    simcore_get_hash(loaded, before);
    save[0] ^= 1;
    CHECK("corrupt save rejected",
        simcore_load(loaded, save, save_size) == SIMCORE_ERR_SAVE_CORRUPT);
    simcore_get_hash(loaded, after);
    CHECK("failed load leaves state intact", memcmp(before, after, sizeof(before)) == 0);
    free(save);

    /* M4: Die Feldkarte ist opt-in. Eine Welt ohne Karte behaelt Save-Format
       und Hash der M1-M3-Staende; erst simcore_generate_terrain schreibt den
       Feldblock (10264 Byte) und aendert damit den Hash. */
    simcore_world_t *plain = new_world(20261128);
    size_t plain_size = 0;
    CHECK("world without field keeps the M1-M3 save format",
        plain && simcore_save_size(plain, &plain_size) == SIMCORE_OK && plain_size > 0);
    uint8_t plain_hash[32];
    CHECK("world without field keeps its hash",
        plain && simcore_get_hash(plain, plain_hash) == SIMCORE_OK);
    CHECK("field map is generated on demand",
        plain && simcore_generate_terrain(plain) == SIMCORE_OK);
    size_t field_size = 0;
    CHECK("field map adds exactly one field block",
        simcore_save_size(plain, &field_size) == SIMCORE_OK
        && field_size == plain_size + 10264u);
    uint8_t field_hash[32];
    CHECK("field map changes the hash",
        simcore_get_hash(plain, field_hash) == SIMCORE_OK
        && memcmp(plain_hash, field_hash, sizeof(plain_hash)) != 0);
    simcore_field_view_t field;
    CHECK("field view names size, version and anchor",
        simcore_get_field_terrain(plain, &field) == SIMCORE_OK
        && field.width == SIMCORE_REGION_FIELD_COLS
        && field.height == SIMCORE_REGION_FIELD_ROWS
        && field.version == SIMCORE_FIELD_VERSION
        && field.settlement_x == SIMCORE_FIELD_SETTLEMENT_X
        && field.settlement_y == SIMCORE_FIELD_SETTLEMENT_Y);
    uint8_t terrain_digest[32];
    int digest_nonzero = 0;
    CHECK("field digest is computable",
        simcore_get_terrain_digest(plain, terrain_digest) == SIMCORE_OK);
    for (int i = 0; i < 32; ++i) {
        if (terrain_digest[i]) digest_nonzero = 1;
    }
    CHECK("field digest is not empty", digest_nonzero);
    uint8_t *field_save = (uint8_t *)malloc(field_size);
    CHECK("field save writes SCOR v13",
        field_save && simcore_save(plain, field_save, field_size) == SIMCORE_OK
        && memcmp(field_save, "SCOR", 4) == 0 && field_save[4] == 13);
    simcore_world_t *field_loaded = new_world(0);
    CHECK("field survives save and load",
        field_loaded && simcore_load(field_loaded, field_save, field_size) == SIMCORE_OK
        && hashes_equal(plain, field_loaded));
    free(field_save);

    uint8_t digest[32];
    CHECK("SHA-256 valid empty input", simcore_sha256((const uint8_t *)"", 0, digest) == SIMCORE_OK);
    static const uint8_t empty_hash[32] = {
        0xe3,0xb0,0xc4,0x42,0x98,0xfc,0x1c,0x14,0x9a,0xfb,0xf4,0xc8,0x99,0x6f,0xb9,0x24,
        0x27,0xae,0x41,0xe4,0x64,0x9b,0x93,0x4c,0xa4,0x95,0x99,0x1b,0x78,0x52,0xb8,0x55
    };
    CHECK("SHA-256 empty vector", memcmp(digest, empty_hash, sizeof(digest)) == 0);
    CHECK("SHA-256 null empty vector",
        simcore_sha256(NULL, 0, digest) == SIMCORE_OK
        && memcmp(digest, empty_hash, sizeof(digest)) == 0);
    CHECK("SHA-256 rejects NULL data with nonzero length",
        simcore_sha256(NULL, 1, digest) == SIMCORE_ERR_INVALID_ARG);
    CHECK("SHA-256 rejects NULL output",
        simcore_sha256((const uint8_t *)"", 0, NULL) == SIMCORE_ERR_INVALID_ARG);

    CHECK("fixed point multiplication",
        simcore_fixed_to_int(simcore_fixed_mul(
            simcore_fixed_from_int(3), simcore_fixed_from_int(4))) == 12);
    CHECK("fixed point saturates",
        simcore_fixed_mul(INT64_MAX, INT64_MAX) == INT64_MAX
        && simcore_fixed_mul(INT64_MIN, INT64_MAX) == INT64_MIN);

    /* Tagesregel: Ertrag, Mahlzeit, Kappe, Hunger. */
    simcore_world_t *day = new_world(4242);
    CHECK("day world builds",
        day && add_site(day, 1, SIMCORE_SITE_STORE_TENT, 0, 0)
        && add_site(day, 4, SIMCORE_SITE_BUSH, 3, 0)
        && add_lot(day, 1, SIMCORE_RES_BERRY, 42000)
        && set_yield(day, 4, SIMCORE_RES_BERRY, 50000, 120000));
    int64_t day_value = -1;
    CHECK("no yield before the day boundary",
        tick_to(day, 143) && simcore_get_site_resource(day, 4, SIMCORE_RES_BERRY, &amount) == SIMCORE_OK
        && amount == 0 && simcore_get_day(day, &day_value) == SIMCORE_OK && day_value == 0);
    CHECK("yield lands exactly on the day boundary",
        tick_to(day, 1) && simcore_get_site_resource(day, 4, SIMCORE_RES_BERRY, &amount) == SIMCORE_OK
        && amount == 50000 && simcore_get_day(day, &day_value) == SIMCORE_OK && day_value == 1);
    CHECK("meal eats one day ration",
        simcore_get_site_resource(day, 1, SIMCORE_RES_BERRY, &amount) == SIMCORE_OK
        && amount == 0 && hunger_of(day) == 0);
    CHECK("yield stops at the cap",
        tick_to(day, 288) && simcore_get_site_resource(day, 4, SIMCORE_RES_BERRY, &amount) == SIMCORE_OK
        && amount == 120000);
    CHECK("yield seeding is closed after the first tick",
        !set_yield(day, 4, SIMCORE_RES_BERRY, 1000, 1000));
    CHECK("yield arguments are validated",
        !set_yield(day, 4, SIMCORE_RES_BERRY, 2000, 1000)
        && !set_yield(day, 99, SIMCORE_RES_BERRY, 1, 1)
        && !set_yield(day, 4, SIMCORE_RES_COUNT, 1, 1));
    simcore_destroy(day);

    /* Hunger auf einer eigenen Welt: der Fall darf nicht vom Vorlauf abhängen. */
    simcore_world_t *starve = new_world(9090);
    CHECK("starvation clamps and counts",
        starve && add_site(starve, 1, SIMCORE_SITE_STORE_TENT, 0, 0)
        && add_lot(starve, 1, SIMCORE_RES_BERRY, 1000)
        && tick_to(starve, 144)
        && simcore_get_site_resource(starve, 1, SIMCORE_RES_BERRY, &amount) == SIMCORE_OK
        && amount == 0 && hunger_of(starve) == 1);
    CHECK("hunger survives save and load",
        starve && simcore_save_size(starve, &save_size) == SIMCORE_OK
        && (save = (uint8_t *)malloc(save_size)) != NULL
        && simcore_save(starve, save, save_size) == SIMCORE_OK
        && simcore_load(loaded, save, save_size) == SIMCORE_OK
        && hashes_equal(starve, loaded) && hunger_of(loaded) == 1);
    free(save);
    simcore_destroy(starve);

    CHECK("batched day stepping equals single steps",
        tick_to(left, 288)
        && tick_to(right, 144) && tick_to(right, 144)
        && hashes_equal(left, right));

    run_needs_tests();
    run_world_tests();
    run_build_tests();
    run_population_tests();
    run_work_tests();
    run_select_tests();
    run_recipe_tests();
    run_store_tests();
    run_perf_tests();
    run_projectile_tests();
    run_migration_tests();
    run_pressure_tests();
    run_knowledge_tests();
    run_skill_tests();
    run_raid_tests();


    printf("\nResult: %d passed, %d failed\n", tests_passed, tests_failed);
    simcore_destroy(world);
    simcore_destroy(left);
    simcore_destroy(right);
    simcore_destroy(loaded);
    return tests_failed ? 1 : 0;
}
