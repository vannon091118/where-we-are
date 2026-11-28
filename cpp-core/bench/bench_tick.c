/* Tick-Benchmark des Kerns: gesättigte Welt, echte Wanduhrzeit, gleicher Hash.

   Die Zeitmessung liegt außerhalb der Simulation; der Kern rechnet unverändert
   ganzzahlig. Jede Runde baut die Welt neu, damit alle Runden denselben
   Ausgangsstand haben. Aufruf: ./build/bench_tick [Ticks] [Runden] */
#define _POSIX_C_SOURCE 199309L

#include "simcore.h"
#include "saturated_world.h"

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

static int64_t now_ns(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (int64_t)ts.tv_sec * 1000000000 + (int64_t)ts.tv_nsec;
}

static void print_hash(const simcore_world_t *world) {
    uint8_t hash[32];
    if (simcore_get_hash(world, hash) != SIMCORE_OK) {
        printf("Hash: nicht verfügbar\n");
        return;
    }
    printf("Hash: ");
    for (int index = 0; index < 32; ++index) {
        printf("%02x", hash[index]);
    }
    printf("\n");
}

static int run(const char *label, int work, int store_only, int64_t ticks, int rounds) {
    printf("%s (%d Bürger, %d Stätten):\n", label, SAT_CITIZENS,
           store_only ? 1 : SIMCORE_MAX_SITES);
    for (int round = 0; round < rounds; ++round) {
        simcore_world_t *world = store_only ? saturated_world_store_only(2026)
                                            : saturated_world(2026, work);
        if (!world) {
            printf("  Welt nicht baubar\n");
            return 1;
        }
        int64_t start = now_ns();
        simcore_command_t_payload tick = { SIMCORE_CMD_TICK, ticks, 0, 0, 0 };
        simcore_result_t status = simcore_dispatch(world, &tick);
        int64_t spent = now_ns() - start;
        if (status != SIMCORE_OK) {
            printf("  Tick fehlgeschlagen: %d\n", (int)status);
            simcore_destroy(world);
            return 1;
        }
        printf("  Runde %d: %lld Ticks in %lld ns · %lld ns/Tick · %lld Ticks/s\n",
               round + 1, (long long)ticks, (long long)spent,
               (long long)(ticks > 0 ? spent / ticks : 0),
               (long long)(spent > 0 ? (ticks * 1000000000) / spent : 0));
        if (round == rounds - 1) {
            print_hash(world);
        }
        simcore_destroy(world);
    }
    return 0;
}

int main(int argc, char **argv) {
    int64_t ticks = argc > 1 ? strtoll(argv[1], NULL, 10) : 20000;
    int rounds = argc > 2 ? atoi(argv[2]) : 3;
    if (ticks <= 0) {
        ticks = 20000;
    }
    if (rounds <= 0) {
        rounds = 3;
    }
    printf("SimCore Tick-Benchmark: %lld Ticks je Runde, %d Runden\n", (long long)ticks, rounds);
    if (run("Alle bei Arbeit", 1, 0, ticks, rounds) != 0) {
        return 1;
    }
    if (run("Ohne Arbeitsplatz", 0, 0, ticks, rounds) != 0) {
        return 1;
    }
    if (run("Ohne Arbeitsplatz, nur Lager", 0, 1, ticks, rounds) != 0) {
        return 1;
    }
    return 0;
}
