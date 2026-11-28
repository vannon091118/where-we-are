#include "simcore.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static int tests_run = 0;
static int tests_passed = 0;
static int tests_failed = 0;

#define TEST(name) printf("  TEST: %s ... ", name); tests_run++
#define PASS() do { printf("PASS\n"); tests_passed++; } while(0)
#define FAIL(msg) do { printf("FAIL: %s\n", msg); tests_failed++; } while(0)
#define ASSERT(cond, msg) do { if (!(cond)) { FAIL(msg); return; } } while(0)

static void hex_dump(const char *label, const uint8_t *data, size_t len) {
    printf("  %s: ", label);
    for (size_t i = 0; i < len; i++)
        printf("%02x", data[i]);
    printf("\n");
}

/* ---- Test 1: create/destroy ---- */
static void test_create_destroy(void) {
    TEST("simcore_create/destroy");
    simcore_world_t *w = NULL;
    simcore_result_t r = simcore_create(&w);
    ASSERT(r == SIMCORE_OK, "create returned non-OK");
    ASSERT(w != NULL, "create returned NULL");
    r = simcore_destroy(w);
    ASSERT(r == SIMCORE_OK, "destroy returned non-OK");
    PASS();
}

/* ---- Test 2: init with seed ---- */
static void test_init(void) {
    TEST("simcore_init with seed");
    simcore_world_t *w = NULL;
    simcore_create(&w);
    simcore_config_t cfg = { .seed = 12345, .tick_length = 10 };
    simcore_result_t r = simcore_init(w, &cfg);
    ASSERT(r == SIMCORE_OK, "init returned non-OK");
    int64_t tick = -1;
    r = simcore_get_tick(w, &tick);
    ASSERT(r == SIMCORE_OK, "get_tick returned non-OK");
    ASSERT(tick == 0, "tick should be 0 after init");
    simcore_destroy(w);
    PASS();
}

/* ---- Test 3: add resource ---- */
static void test_add_resource(void) {
    TEST("simcore_dispatch ADD_RESOURCE");
    simcore_world_t *w = NULL;
    simcore_create(&w);
    simcore_config_t cfg = { .seed = 1, .tick_length = 10 };
    simcore_init(w, &cfg);

    simcore_command_t_payload cmd = { SIMCORE_CMD_ADD_RESOURCE, SIMCORE_RES_WOOD, 100, 0 };
    simcore_result_t r = simcore_dispatch(w, &cmd);
    ASSERT(r == SIMCORE_OK, "add resource returned non-OK");

    int64_t wood = -1;
    r = simcore_get_resource(w, SIMCORE_RES_WOOD, &wood);
    ASSERT(r == SIMCORE_OK, "get_resource returned non-OK");
    ASSERT(wood == 100, "wood should be 100");

    simcore_destroy(w);
    PASS();
}

/* ---- Test 4: consume resource ---- */
static void test_consume_resource(void) {
    TEST("simcore_dispatch CONSUME_RESOURCE");
    simcore_world_t *w = NULL;
    simcore_create(&w);
    simcore_config_t cfg = { .seed = 1, .tick_length = 10 };
    simcore_init(w, &cfg);

    simcore_command_t_payload add = { SIMCORE_CMD_ADD_RESOURCE, SIMCORE_RES_WOOD, 50, 0 };
    simcore_dispatch(w, &add);

    simcore_command_t_payload cons = { SIMCORE_CMD_CONSUME_RESOURCE, SIMCORE_RES_WOOD, 20, 0 };
    simcore_result_t r = simcore_dispatch(w, &cons);
    ASSERT(r == SIMCORE_OK, "consume returned non-OK");

    int64_t wood = -1;
    simcore_get_resource(w, SIMCORE_RES_WOOD, &wood);
    ASSERT(wood == 30, "wood should be 30 after consuming 20 of 50");

    /* Nicht genug Ressourcen */
    simcore_command_t_payload cons2 = { SIMCORE_CMD_CONSUME_RESOURCE, SIMCORE_RES_WOOD, 100, 0 };
    r = simcore_dispatch(w, &cons2);
    ASSERT(r == SIMCORE_ERR_INSUFFICIENT_RESOURCE, "consume more than available should fail");

    simcore_destroy(w);
    PASS();
}

/* ---- Test 5: tick ---- */
static void test_tick(void) {
    TEST("simcore_tick advances tick and consumes food");
    simcore_world_t *w = NULL;
    simcore_create(&w);
    simcore_config_t cfg = { .seed = 1, .tick_length = 10 };
    simcore_init(w, &cfg);

    simcore_command_t_payload add_food = { SIMCORE_CMD_ADD_RESOURCE, SIMCORE_RES_FOOD, 100, 0 };
    simcore_dispatch(w, &add_food);

    simcore_result_t r = simcore_tick(w, 10);
    ASSERT(r == SIMCORE_OK, "tick returned non-OK");

    int64_t tick = 0;
    simcore_get_tick(w, &tick);
    ASSERT(tick == 10, "tick should be 10 after 10 ticks");

    int64_t food = 0;
    simcore_get_resource(w, SIMCORE_RES_FOOD, &food);
    ASSERT(food == 90, "food should be 90 after 10 ticks (1 per tick)");

    simcore_destroy(w);
    PASS();
}

/* ---- Test 6: determinism - same seed, same commands, same hash ---- */
static void test_determinism(void) {
    TEST("determinism: same seed+commands => same hash on two worlds");
    simcore_world_t *w1 = NULL, *w2 = NULL;
    simcore_create(&w1);
    simcore_create(&w2);

    simcore_config_t cfg = { .seed = 424242, .tick_length = 10 };
    simcore_init(w1, &cfg);
    simcore_init(w2, &cfg);

    /* Identische Command-Folge */
    simcore_command_t_payload cmds[] = {
        { SIMCORE_CMD_ADD_RESOURCE, SIMCORE_RES_WOOD, 100, 0 },
        { SIMCORE_CMD_ADD_RESOURCE, SIMCORE_RES_STONE, 50, 0 },
        { SIMCORE_CMD_ADD_RESOURCE, SIMCORE_RES_FOOD, 200, 0 },
        { SIMCORE_CMD_TICK, 10, 0, 0 },
        { SIMCORE_CMD_CONSUME_RESOURCE, SIMCORE_RES_FOOD, 5, 0 },
        { SIMCORE_CMD_TICK, 5, 0, 0 },
    };
    for (int i = 0; i < 6; i++) {
        simcore_dispatch(w1, &cmds[i]);
        simcore_dispatch(w2, &cmds[i]);
    }

    uint8_t hash1[32], hash2[32];
    simcore_get_hash(w1, hash1);
    simcore_get_hash(w2, hash2);

    hex_dump("world1 hash", hash1, 32);
    hex_dump("world2 hash", hash2, 32);

    int same = 1;
    for (int i = 0; i < 32; i++) {
        if (hash1[i] != hash2[i]) { same = 0; break; }
    }
    ASSERT(same, "hashes must be identical for same seed+commands");

    simcore_destroy(w1);
    simcore_destroy(w2);
    PASS();
}

/* ---- Test 7: different seed => different hash ---- */
static void test_different_seed(void) {
    TEST("determinism: different seed => different hash");
    simcore_world_t *w1 = NULL, *w2 = NULL;
    simcore_create(&w1);
    simcore_create(&w2);

    simcore_config_t cfg1 = { .seed = 100, .tick_length = 10 };
    simcore_config_t cfg2 = { .seed = 200, .tick_length = 10 };
    simcore_init(w1, &cfg1);
    simcore_init(w2, &cfg2);

    simcore_command_t_payload cmd = { SIMCORE_CMD_ADD_RESOURCE, SIMCORE_RES_WOOD, 100, 0 };
    simcore_dispatch(w1, &cmd);
    simcore_dispatch(w2, &cmd);

    uint8_t hash1[32], hash2[32];
    simcore_get_hash(w1, hash1);
    simcore_get_hash(w2, hash2);

    int same = 1;
    for (int i = 0; i < 32; i++) {
        if (hash1[i] != hash2[i]) { same = 0; break; }
    }
    ASSERT(!same, "hashes must differ for different seeds");

    simcore_destroy(w1);
    simcore_destroy(w2);
    PASS();
}

/* ---- Test 8: save/load roundtrip ---- */
static void test_save_load(void) {
    TEST("save/load roundtrip: continue after save matches uninterrupted");
    simcore_world_t *w1 = NULL, *w2 = NULL;
    simcore_create(&w1);
    simcore_create(&w2);

    simcore_config_t cfg = { .seed = 777, .tick_length = 10 };
    simcore_init(w1, &cfg);
    simcore_init(w2, &cfg);

    /* Beide bekommen gleiche Start-Commands */
    simcore_command_t_payload cmds[] = {
        { SIMCORE_CMD_ADD_RESOURCE, SIMCORE_RES_WOOD, 100, 0 },
        { SIMCORE_CMD_ADD_RESOURCE, SIMCORE_RES_STONE, 50, 0 },
        { SIMCORE_CMD_TICK, 10, 0, 0 },
    };
    for (int i = 0; i < 3; i++) {
        simcore_dispatch(w1, &cmds[i]);
        simcore_dispatch(w2, &cmds[i]);
    }

    /* w1 speichern */
    size_t size = 0;
    simcore_save_size(w1, &size);
    uint8_t *buffer = (uint8_t *)malloc(size);
    simcore_save(w1, buffer, size);

    /* w1 weiterspielen */
    simcore_command_t_payload more = { SIMCORE_CMD_TICK, 5, 0, 0 };
    simcore_dispatch(w1, &more);

    /* w2 laden und weiterspielen */
    simcore_load(w2, buffer, size);
    simcore_dispatch(w2, &more);

    /* Hashes müssen identisch sein */
    uint8_t hash1[32], hash2[32];
    simcore_get_hash(w1, hash1);
    simcore_get_hash(w2, hash2);

    int same = 1;
    for (int i = 0; i < 32; i++) {
        if (hash1[i] != hash2[i]) { same = 0; break; }
    }
    ASSERT(same, "save/load roundtrip must produce identical hash");

    free(buffer);
    simcore_destroy(w1);
    simcore_destroy(w2);
    PASS();
}

/* ---- Test 9: fixed-point arithmetic ---- */
static void test_fixed_point(void) {
    TEST("fixed-point: from_int, mul, to_int roundtrip");
    simcore_fixed_t a = simcore_fixed_from_int(3);
    simcore_fixed_t b = simcore_fixed_from_int(4);
    simcore_fixed_t c = simcore_fixed_mul(a, b);
    int64_t result = simcore_fixed_to_int(c);
    ASSERT(result == 12, "3 * 4 should be 12 in fixed-point");

    /* Mit Bruchteil */
    simcore_fixed_t d = simcore_fixed_mul(simcore_fixed_from_int(2), simcore_fixed_from_int(3));
    int64_t r2 = simcore_fixed_to_int(d);
    ASSERT(r2 == 6, "2 * 3 should be 6 in fixed-point");

    PASS();
}

/* ---- Test 10: SHA-256 known vector ---- */
static void test_sha256_known_vector(void) {
    TEST("SHA-256: known vector for empty input");
    uint8_t hash[32];
    simcore_sha256((const uint8_t *)"", 0, hash);
    uint8_t null_empty_hash[32];
    simcore_sha256(NULL, 0, null_empty_hash);
    /* SHA-256("") = e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855 */
    const uint8_t expected[32] = {
        0xe3, 0xb0, 0xc4, 0x42, 0x98, 0xfc, 0x1c, 0x14,
        0x9a, 0xfb, 0xf4, 0xc8, 0x99, 0x6f, 0xb9, 0x24,
        0x27, 0xae, 0x41, 0xe4, 0x64, 0x9b, 0x93, 0x4c,
        0xa4, 0x95, 0x99, 0x1b, 0x78, 0x52, 0xb8, 0x55
    };
    int ok = 1;
    for (int i = 0; i < 32; i++) {
        if (hash[i] != expected[i]) { ok = 0; break; }
    }
    ASSERT(ok, "SHA-256 of empty input must match known vector");
    ASSERT(memcmp(hash, null_empty_hash, 32) == 0, "NULL empty input must match empty input");
    PASS();
}


static void test_core_hardening(void) {
    TEST("core rejects uninitialized reads and negative resource commands");
    simcore_world_t *w=NULL; simcore_create(&w);
    int64_t value=0;
    if(simcore_get_tick(w,&value)!=SIMCORE_ERR_NOT_INITIALIZED){tests_failed++;puts("FAIL");simcore_destroy(w);return;}
    simcore_config_t cfg={1,10}; simcore_init(w,&cfg);
    simcore_command_t_payload bad_add={SIMCORE_CMD_ADD_RESOURCE,SIMCORE_RES_WOOD,-1,0};
    simcore_command_t_payload bad_consume={SIMCORE_CMD_CONSUME_RESOURCE,SIMCORE_RES_WOOD,-1,0};
    if(simcore_dispatch(w,&bad_add)!=SIMCORE_ERR_INVALID_ARG || simcore_dispatch(w,&bad_consume)!=SIMCORE_ERR_INVALID_ARG){tests_failed++;puts("FAIL");simcore_destroy(w);return;}
    tests_passed++;puts("PASS"); simcore_destroy(w);
}
static void test_tick_batch_equivalence(void) {
    TEST("batched ticks equal repeated ticks");
    simcore_world_t *a=NULL,*b=NULL; simcore_create(&a);simcore_create(&b);
    simcore_config_t cfg={99,10};simcore_init(a,&cfg);simcore_init(b,&cfg);
    simcore_command_t_payload food={SIMCORE_CMD_ADD_RESOURCE,SIMCORE_RES_FOOD,100,0};
    simcore_dispatch(a,&food);simcore_dispatch(b,&food);simcore_tick(a,10);
    for(int i=0;i<10;i++)simcore_tick(b,1);
    uint8_t x[32],y[32];simcore_get_hash(a,x);simcore_get_hash(b,y);
    if(memcmp(x,y,32)!=0){tests_failed++;puts("FAIL");}else{tests_passed++;puts("PASS");}
    simcore_destroy(a);simcore_destroy(b);
}
static void test_canonical_save(void) {
    TEST("save format is versioned little-endian and corruption is atomic");
    simcore_world_t *a=NULL,*b=NULL;simcore_create(&a);simcore_create(&b);
    simcore_config_t cfg={77,10};simcore_init(a,&cfg);
    size_t size=0;simcore_save_size(a,&size);uint8_t *bytes=(uint8_t*)malloc(size);
    if(!bytes || simcore_save(a,bytes,size)!=SIMCORE_OK || size!=56 || memcmp(bytes,"SCOR",4)!=0 || simcore_load(b,bytes,size)!=SIMCORE_OK){tests_failed++;puts("FAIL");}
    else {
        uint8_t before[32],after[32];simcore_get_hash(b,before);bytes[0]^=0xff;
        if(simcore_load(b,bytes,size)!=SIMCORE_ERR_SAVE_CORRUPT){tests_failed++;puts("FAIL");}
        else {simcore_get_hash(b,after);if(memcmp(before,after,32)!=0){tests_failed++;puts("FAIL");}else{tests_passed++;puts("PASS");}}
    }
    free(bytes);simcore_destroy(a);simcore_destroy(b);
}
static void test_fixed_point_saturation(void) {
    TEST("fixed-point arithmetic saturates instead of overflowing");
    if(simcore_fixed_from_int(INT64_MAX)!=INT64_MAX || simcore_fixed_mul(INT64_MAX,INT64_MAX)!=INT64_MAX || simcore_fixed_from_int(INT64_MIN)!=INT64_MIN || simcore_fixed_mul(INT64_MIN,INT64_MAX)!=INT64_MIN){tests_failed++;puts("FAIL");}
    else{tests_passed++;puts("PASS");}
}

int main(void) {
    printf("=== SimCore TDD Tests ===\n\n");
    test_create_destroy();
    test_init();
    test_add_resource();
    test_consume_resource();
    test_tick();
    test_determinism();
    test_different_seed();
    test_save_load();
    test_fixed_point();
    test_sha256_known_vector();
    test_core_hardening();
    test_tick_batch_equivalence();
    test_canonical_save();
    test_fixed_point_saturation();

    printf("\n=== Ergebnis: %d/%d Tests bestanden, %d fehlgeschlagen ===\n",
           tests_passed, tests_run, tests_failed);
    return tests_failed > 0 ? 1 : 0;
}