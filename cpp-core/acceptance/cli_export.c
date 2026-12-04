#include "cli_export.h"

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void emit_hex(const uint8_t digest[32]) {
    for (int i = 0; i < 32; ++i) {
        printf("%02x", (unsigned)digest[i]);
    }
}

void cli_emit_savecheck(simcore_world_t *world) {
    size_t size = 0;
    if (simcore_save_size(world, &size) != SIMCORE_OK) { printf("{\"error\":\"size\"}\n"); return; }
    uint8_t *buffer = (uint8_t *)malloc(size);
    if (!buffer) { printf("{\"error\":\"memory\"}\n"); return; }
    uint8_t digest[32];
    simcore_world_t *copy = NULL;
    simcore_config_t config = { 0u, 10, 144, 42000, SIMCORE_RES_BERRY, 875, 1000, 400, 700, 300 };
    int saved = simcore_save(world, buffer, size) == SIMCORE_OK
        && simcore_sha256(buffer, size, digest) == SIMCORE_OK;
    int equal = 0;
    if (saved && simcore_create(&copy) == SIMCORE_OK) {
        if (simcore_init(copy, &config) == SIMCORE_OK && simcore_load(copy, buffer, size) == SIMCORE_OK) {
            uint8_t left[32], right[32];
            equal = simcore_get_hash(world, left) == SIMCORE_OK
                && simcore_get_hash(copy, right) == SIMCORE_OK && memcmp(left, right, 32) == 0;
        }
        simcore_destroy(copy);
    }
    free(buffer);
    printf("{\"size\":%zu,\"equal\":%d,\"sha\":\"", size, equal);
    if (saved) emit_hex(digest);
    printf("\"}\n");
}

void cli_emit_views(simcore_world_t *world) {
    uint32_t count = 0;
    if (simcore_get_citizen_count(world, &count) != SIMCORE_OK) { printf("{\"error\":\"count\"}\n"); return; }
    simcore_agent_view_t *views = count ? calloc((size_t)count, sizeof(*views)) : NULL;
    if (count && !views) { printf("{\"error\":\"memory\"}\n"); return; }
    printf("{\"views\":[");
    for (uint32_t i = 0; i < count; ++i) {
        if (simcore_get_agent(world, i, &views[i]) != SIMCORE_OK) { free(views); printf("{\"error\":\"agent\"}\n"); return; }
        const simcore_agent_view_t *v = &views[i];
        printf("%s{\"id\":%" PRIu32 ",\"action\":%" PRId32 ",\"col\":%" PRId32 ",\"row\":%" PRId32
               ",\"next_col\":%" PRId32 ",\"next_row\":%" PRId32 ",\"dir\":%" PRId32
               ",\"progress_milli\":%" PRId32 ",\"segment_milli\":%" PRId32 ",\"moving\":%" PRId32 "}",
               i ? "," : "", v->id, v->action, v->col, v->row, v->next_col, v->next_row,
               v->dir, v->progress_milli, v->segment_milli, v->moving);
    }
    printf("]}\n");
    free(views);
}
