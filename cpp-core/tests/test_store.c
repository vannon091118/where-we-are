/* Ein Lager je Siedlung: das Vorratszelt ist kein gewöhnlicher Bauplatz.

   Mahlzeit, Arbeitsertrag und Rezept buchen in genau ein Lager. Damit daraus
   keine stille "das erste gefundene"-Regel wird, weist der Kern ein zweites
   Vorratszelt mit SIMCORE_ERR_STORE_EXISTS ab und lässt den Stand unberührt. */
#include "test_harness.h"

#define STORE_ID 1
#define TREE_ID 2

static simcore_result_t create(simcore_world_t *world, int id, int type, int x, int y) {
    simcore_command_t_payload command = { SIMCORE_CMD_CREATE_SITE, id, type, x, y };
    return simcore_dispatch(world, &command);
}

static int count_sites(simcore_world_t *world) {
    uint32_t count = 0;
    if (simcore_get_site_count(world, &count) != SIMCORE_OK) {
        return -1;
    }
    return (int)count;
}

void run_store_tests(void) {
    simcore_world_t *world = new_world(77);
    CHECK("store rule: an empty world has no store", count_sites(world) == 0);
    CHECK("store rule: the first store is accepted",
        create(world, STORE_ID, SIMCORE_SITE_STORE_TENT, 0, 0) == SIMCORE_OK);
    CHECK("store rule: a work site next to it is accepted",
        create(world, TREE_ID, SIMCORE_SITE_TREE, 2, 0) == SIMCORE_OK);

    uint8_t before[32];
    CHECK("store rule: hash before the refused store",
        simcore_get_hash(world, before) == SIMCORE_OK);
    CHECK("store rule: a second store is refused",
        create(world, 9, SIMCORE_SITE_STORE_TENT, 4, 4) == SIMCORE_ERR_STORE_EXISTS);
    CHECK("store rule: the refusal adds no site", count_sites(world) == 2);

    uint8_t after[32];
    CHECK("store rule: the refusal leaves the world untouched",
        simcore_get_hash(world, after) == SIMCORE_OK
        && memcmp(before, after, sizeof(before)) == 0);
    CHECK("store rule: the refused id stays free",
        create(world, 9, SIMCORE_SITE_BUSH, 4, 4) == SIMCORE_OK);

    /* Speichern und Laden bringt genau ein Lager zurück, nicht zwei. */
    size_t size = 0;
    uint8_t *buffer = NULL;
    int saved = simcore_save_size(world, &size) == SIMCORE_OK && size > 0
        && (buffer = (uint8_t *)malloc(size)) != NULL
        && simcore_save(world, buffer, size) == SIMCORE_OK;
    simcore_world_t *loaded = NULL;
    int loaded_ok = simcore_create(&loaded) == SIMCORE_OK
        && simcore_load(loaded, buffer, size) == SIMCORE_OK;
    CHECK("store rule: one store survives save and load",
        saved && loaded_ok && count_sites(loaded) == 3 && hashes_equal(world, loaded));

    /* Ein manipulierter Save mit zwei Lagern wird abgewiesen. Die zweite
       Stätte ist der Baum; ihr Typfeld liegt hinter Basissatz und erstem
       Stättensatz. */
    const size_t base = 92u + 12u;
    const size_t site_record = 16u + 24u * SIMCORE_RES_COUNT;
    const size_t second_type = base + site_record + 4u;
    uint32_t encoded_type = 0;
    uint8_t *tampered = NULL;
    simcore_world_t *rejected = NULL;
    int tamper_ready = saved && size > second_type + 4u
        && (tampered = (uint8_t *)malloc(size)) != NULL;
    if (tamper_ready) {
        memcpy(tampered, buffer, size);
        encoded_type = (uint32_t)tampered[second_type]
            | ((uint32_t)tampered[second_type + 1] << 8)
            | ((uint32_t)tampered[second_type + 2] << 16)
            | ((uint32_t)tampered[second_type + 3] << 24);
        tampered[second_type] = (uint8_t)SIMCORE_SITE_STORE_TENT;
        tampered[second_type + 1] = 0;
        tampered[second_type + 2] = 0;
        tampered[second_type + 3] = 0;
        uint8_t digest[32];
        if (simcore_sha256(tampered, size - 8, digest) == SIMCORE_OK) {
            memcpy(tampered + size - 8, digest, 8);
        } else {
            tamper_ready = 0;
        }
    }
    int refused = tamper_ready && simcore_create(&rejected) == SIMCORE_OK
        && simcore_load(rejected, tampered, size) == SIMCORE_ERR_SAVE_CORRUPT;
    CHECK("store rule: a save with a second store is refused",
        encoded_type == SIMCORE_SITE_TREE && refused);
    free(tampered);
    if (rejected) {
        simcore_destroy(rejected);
    }

    /* Feldversion 2: ein Save aus der Zeit vor dem Wrap wird abgewiesen, nicht
       saniert. Der Block traegt Version, Breite und Hoehe hintereinander. */
    size_t version_at = 0;
    for (size_t i = 0; saved && i + 12u <= size; ++i) {
        if (buffer[i] == 2u && buffer[i + 1] == 0u && buffer[i + 2] == 0u
            && buffer[i + 3] == 0u && buffer[i + 4] == (uint8_t)SIMCORE_REGION_FIELD_COLS
            && buffer[i + 5] == 0u && buffer[i + 6] == 0u && buffer[i + 7] == 0u
            && buffer[i + 8] == (uint8_t)SIMCORE_REGION_FIELD_ROWS
            && buffer[i + 9] == 0u && buffer[i + 10] == 0u && buffer[i + 11] == 0u) {
            version_at = i;
            break;
        }
    }
    uint8_t *stale = version_at > 0 ? (uint8_t *)malloc(size) : NULL;
    int stale_ready = stale != NULL;
    if (stale_ready) {
        memcpy(stale, buffer, size);
        stale[version_at] = 1u;
        uint8_t digest[32];
        if (simcore_sha256(stale, size - 8, digest) == SIMCORE_OK) {
            memcpy(stale + size - 8, digest, 8);
        } else {
            stale_ready = 0;
        }
    }
    simcore_world_t *old_field = NULL;
    CHECK("store rule: a save from before the wrap is refused",
        stale_ready && simcore_create(&old_field) == SIMCORE_OK
        && simcore_load(old_field, stale, size) == SIMCORE_ERR_SAVE_CORRUPT);
    free(stale);
    if (old_field) {
        simcore_destroy(old_field);
    }

    /* Die Reihenfolge der Sites entscheidet nichts: das Lager darf später kommen. */
    simcore_world_t *later = new_world(78);
    create(later, 5, SIMCORE_SITE_TREE, 0, 0);
    CHECK("store rule: the store may be built later",
        create(later, 1, SIMCORE_SITE_STORE_TENT, 1, 1) == SIMCORE_OK
        && create(later, 2, SIMCORE_SITE_STORE_TENT, 2, 2) == SIMCORE_ERR_STORE_EXISTS);

    free(buffer);
    simcore_destroy(loaded);
    simcore_destroy(later);
    simcore_destroy(world);
}
