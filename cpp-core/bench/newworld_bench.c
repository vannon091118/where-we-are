/* Messung des sichtbaren Einstiegs: Lauf bis Jahr 300 und Laden eines Saves.

   Gemessen wird die echte Wanduhrzeit um den Kernaufruf, nicht im Kern. Jede
   Runde baut die Welt neu, damit alle Runden denselben Ausgangsstand haben;
   der Median steht am Ende. Zusaetzlich wird geprueft, dass die geladene Welt
   dieselbe Chronik und denselben Hash traegt — eine Zahl ohne diesen Nachweis
   waere nur eine Zeitangabe. Aufruf: ./build/newworld_bench [Runden] */
#define _POSIX_C_SOURCE 199309L

#include "simcore.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define NW_YEARS 300
#define NW_ROUNDS 5

static int64_t now_ns(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (int64_t)ts.tv_sec * 1000000000 + (int64_t)ts.tv_nsec;
}

static simcore_config_t config(void) {
    simcore_config_t cfg;
    memset(&cfg, 0, sizeof(cfg));
    cfg.seed = 31;
    cfg.tick_length = 10;
    cfg.ticks_per_day = 144;
    cfg.food_per_day_milli = 42000;
    cfg.food_resource = SIMCORE_RES_BERRY;
    cfg.citizen_ration_milli = 875;
    cfg.hunger_per_day = 1000;
    cfg.rest_per_day = 400;
    cfg.eat_threshold = 700;
    cfg.rest_threshold = 300;
    return cfg;
}

static int compare_int64(const void *left, const void *right) {
    int64_t a = *(const int64_t *)left;
    int64_t b = *(const int64_t *)right;
    return (a > b) - (a < b);
}

static void median(const char *label, int64_t *samples, int rounds) {
    int64_t sorted[NW_ROUNDS];
    memcpy(sorted, samples, sizeof(int64_t) * (size_t)rounds);
    qsort(sorted, (size_t)rounds, sizeof(int64_t), compare_int64);
    printf("%s median_ms=%.3f alle_ms=", label,
           (double)sorted[rounds / 2] / 1000000.0);
    for (int i = 0; i < rounds; ++i) {
        printf("%s%.3f", i ? "," : "", (double)samples[i] / 1000000.0);
    }
    printf("\n");
}

int main(int argc, char **argv) {
    int rounds = argc > 1 ? atoi(argv[1]) : NW_ROUNDS;
    if (rounds < 3 || rounds > NW_ROUNDS) {
        printf("BLOCK: 3 bis %d Runden erwartet\n", NW_ROUNDS);
        return 1;
    }
    simcore_config_t cfg = config();
    int64_t lauf[NW_ROUNDS];
    simcore_world_t *saved_world = NULL;
    simcore_longterm_view_t view;
    memset(&view, 0, sizeof(view));
    uint32_t history = 0;
    int ok = 1;
    for (int round = 0; round < rounds; ++round) {
        simcore_world_t *world = NULL;
        if (simcore_create(&world) != SIMCORE_OK) {
            printf("BLOCK: Welt nicht angelegt\n");
            return 1;
        }
        int64_t start = now_ns();
        simcore_result_t status = simcore_start_world(world, &cfg, NW_YEARS, &view);
        lauf[round] = now_ns() - start;
        if (status != SIMCORE_OK) {
            printf("BLOCK: Lauf bis Jahr %d Status %d\n", NW_YEARS, (int)status);
            simcore_destroy(world);
            return 1;
        }
        if (round + 1 == rounds) {
            saved_world = world;
        } else {
            simcore_destroy(world);
        }
    }
    median("jahr300", lauf, rounds);

    size_t size = 0;
    uint8_t *buffer = NULL;
    int64_t laden[NW_ROUNDS];
    int64_t init[NW_ROUNDS];
    ok = saved_world && simcore_save_size(saved_world, &size) == SIMCORE_OK && size > 0
        && (buffer = (uint8_t *)malloc(size)) != NULL
        && simcore_save(saved_world, buffer, size) == SIMCORE_OK
        && simcore_get_history_count(saved_world, &history) == SIMCORE_OK;
    uint8_t hash_before[32];
    int32_t year_before = 0;
    if (!ok || simcore_get_hash(saved_world, hash_before) != SIMCORE_OK
        || simcore_get_year(saved_world, &year_before) != SIMCORE_OK) {
        printf("BLOCK: Save des Laufs nicht messbar\n");
        free(buffer);
        simcore_destroy(saved_world);
        return 1;
    }
    for (int round = 0; ok && round < rounds; ++round) {
        simcore_world_t *loaded = NULL;
        /* Aufbau und Vorgeschichte stehen ausserhalb der Ladezeit: gemessen
           wird der Weg vom Save in den Zustand, nicht der Weltaufbau. */
        int64_t start = now_ns();
        ok = simcore_create(&loaded) == SIMCORE_OK
            && simcore_init(loaded, &cfg) == SIMCORE_OK;
        init[round] = now_ns() - start;
        if (!ok) {
            simcore_destroy(loaded);
            break;
        }
        start = now_ns();
        ok = simcore_load(loaded, buffer, size) == SIMCORE_OK;
        laden[round] = now_ns() - start;
        if (round + 1 < rounds) {
            simcore_destroy(loaded);
            continue;
        }
        uint8_t hash_after[32];
        uint32_t history_after = 0;
        int32_t year_after = 0;
        ok = ok && simcore_get_hash(loaded, hash_after) == SIMCORE_OK
            && memcmp(hash_before, hash_after, sizeof(hash_before)) == 0
            && simcore_get_history_count(loaded, &history_after) == SIMCORE_OK
            && history_after == history
            && simcore_get_year(loaded, &year_after) == SIMCORE_OK
            && year_after == year_before;
        simcore_destroy(loaded);
    }
    if (!ok) {
        printf("BLOCK: geladene Welt traegt weder Chronik noch Hash\n");
        free(buffer);
        simcore_destroy(saved_world);
        return 1;
    }
    median("laden", laden, rounds);
    median("weltaufbau", init, rounds);
    printf("stand jahr=%d geschichte=%u saveSize=%zu\n", (int)year_before,
           history, size);
    printf("ERGEBNIS: PASS\n");
    free(buffer);
    simcore_destroy(saved_world);
    return 0;
}
