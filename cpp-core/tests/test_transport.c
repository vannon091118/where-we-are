/* M6.4: Ware wandert nur über Pickup und Dropoff. Kapazität, Quelle und Ziel
   werden im Kern gebucht; Cargo überlebt Save/Load und ändert den Hash. */
#include "test_harness.h"

static int64_t lot(simcore_world_t *world, int site, int resource) {
    int64_t amount = 0;
    if (simcore_get_site_resource(world, (uint32_t)site,
                                  (simcore_resource_t)resource, &amount)
        != SIMCORE_OK) {
        return -1;
    }
    return amount;
}

void run_transport_tests(void) {
    simcore_world_t *world = new_world(605);
    int built = world
        && add_site(world, 1, SIMCORE_SITE_TREE, 60, 40)
        && add_site(world, 2, SIMCORE_SITE_STORE_TENT, 66, 44)
        && add_lot(world, 1, SIMCORE_RES_BERRY, 20)
        && add_citizen(world, 1, 850, 900);
    CHECK("a carrier and two sites exist", built);

    int64_t capacity = 0;
    int64_t amount = 0;
    int32_t resource = -1;
    CHECK("an empty carrier has capacity",
          built && simcore_get_cargo(world, 1, &resource, &amount, &capacity)
          == SIMCORE_OK && amount == 0 && capacity == 10);

    int64_t loaded = 0;
    int picked = built
        && simcore_transport_pickup(world, 1, 1, SIMCORE_RES_BERRY, 6,
                                    &loaded) == SIMCORE_OK
        && loaded == 6 && lot(world, 1, SIMCORE_RES_BERRY) == 14;
    CHECK("pickup removes goods from the source", picked);
    CHECK("the goods sit on the carrier",
          picked && simcore_get_cargo(world, 1, &resource, &amount, &capacity)
          == SIMCORE_OK && amount == 6 && resource == SIMCORE_RES_BERRY);

    int too_heavy = picked
        && simcore_transport_pickup(world, 1, 1, SIMCORE_RES_BERRY, 5,
                                    &loaded) == SIMCORE_ERR_TOO_HEAVY;
    CHECK("capacity refuses the overload without booking",
          too_heavy && lot(world, 1, SIMCORE_RES_BERRY) == 14
          && simcore_get_cargo(world, 1, &resource, &amount, &capacity)
             == SIMCORE_OK && amount == 6);

    int64_t dropped = 0;
    int delivered = picked
        && simcore_transport_dropoff(world, 1, 2, &dropped) == SIMCORE_OK
        && dropped == 6 && lot(world, 2, SIMCORE_RES_BERRY) == 6;
    CHECK("dropoff books the goods at the destination", delivered);
    CHECK("the carrier is empty after dropoff",
          delivered && simcore_get_cargo(world, 1, &resource, &amount, &capacity)
          == SIMCORE_OK && amount == 0);

    uint8_t before[32];
    uint8_t after[32];
    int hashed = picked && simcore_get_hash(world, before) == SIMCORE_OK
        && simcore_transport_pickup(world, 1, 1, SIMCORE_RES_BERRY, 7,
                                    &loaded) == SIMCORE_OK
        && simcore_get_hash(world, after) == SIMCORE_OK;
    CHECK("cargo changes the hash", hashed
          && memcmp(before, after, sizeof(before)) != 0);

    size_t size = 0;
    int round_trip = hashed && simcore_save_size(world, &size) == SIMCORE_OK;
    uint8_t *blob = round_trip ? malloc(size) : NULL;
    simcore_world_t *loaded_world = round_trip ? new_world(605) : NULL;
    uint8_t loaded_hash[32];
    simcore_result_t save_status = SIMCORE_ERR_INVALID_ARG;
    simcore_result_t load_status = SIMCORE_ERR_INVALID_ARG;
    if (round_trip && blob && loaded_world) {
        save_status = simcore_save(world, blob, size);
        if (save_status == SIMCORE_OK) {
            load_status = simcore_load(loaded_world, blob, size);
        }
    }
    round_trip = round_trip && save_status == SIMCORE_OK
        && load_status == SIMCORE_OK
        && simcore_get_hash(loaded_world, loaded_hash) == SIMCORE_OK;
    int64_t loaded_amount = 0;
    int64_t loaded_capacity = 0;
    int32_t loaded_resource = -1;
    int restored = round_trip && memcmp(after, loaded_hash, sizeof(after)) == 0
        && simcore_get_cargo(loaded_world, 1, &loaded_resource, &loaded_amount,
                             &loaded_capacity) == SIMCORE_OK
        && loaded_amount == 7 && loaded_resource == SIMCORE_RES_BERRY;
    CHECK("cargo survives save and load with the same hash", restored);
    CHECK("an unknown carrier is refused",
          simcore_get_cargo(world, 99, &resource, &amount, &capacity)
          == SIMCORE_ERR_CITIZEN_NOT_FOUND);

    free(blob);
    if (loaded_world) simcore_destroy(loaded_world);
    if (world) simcore_destroy(world);
}
