/* Longturn ist die sichtbare Live-Welt: dieselbe Ansicht wie im Spiel
   (Terrain, Siedlung, Buerger, HUD) mit vordefinierten Nutzeraktionen. Ein
   Frame ist ein Tag; der Kalender zaehlt Jahr, Monat, Tag und Stunde, die
   Ticks bleiben intern. Kein eigenes Karten- oder Infofenster. */
#include "longturn.h"
#include "generated_content.h"
#include "playthrough.h"
#include "simcore.h"
#include "world.h"
#include "world_demo.h"

#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

#ifdef _WIN32
#include <direct.h>
#define LT_MKDIR(path) _mkdir(path)
#else
#define LT_MKDIR(path) mkdir(path, 0777)
#endif

#define LT_BENCH_JSON "artifacts/longturn-bench.json"
#define LT_BENCH_MD "artifacts/longturn-bench.md"
#define LT_BENCH_MAX 1000000

typedef struct {
    int32_t ticks;
    int64_t ms;
    uint32_t citizens;
    uint32_t sites;
    uint32_t regions;
    uint32_t rooms;
    char hash[65];
} lt_bench_stage_t;

static int64_t lt_now_ms(void) {
    return (int64_t)((double)clock() * 1000.0 / (double)CLOCKS_PER_SEC);
}

static void lt_hash_hex(const simcore_world_t *world, char out[65]) {
    uint8_t hash[32];
    out[0] = '\0';
    if (simcore_get_hash(world, hash) != SIMCORE_OK) return;
    static const char digits[] = "0123456789abcdef";
    for (int i = 0; i < 32; ++i) {
        out[i * 2] = digits[hash[i] >> 4];
        out[i * 2 + 1] = digits[hash[i] & 0x0F];
    }
    out[64] = '\0';
}

int host_run_longturn(void) {
    host_playthrough_enable();
    host_playthrough_set_ticks_per_frame(HOST_TICKS_PER_DAY);
    host_playthrough_set_cpu(1);
    return host_run_world_live();
}

/* Smoke ist derselbe sichtbare Lauf; er endet regulaer nach dem Playthrough. */
int host_run_longturn_smoke(void) {
    return host_run_longturn();
}

int host_run_longturn_bench(int start_ticks, int max_ticks) {
    if (start_ticks < 100) start_ticks = 100;
    if (max_ticks < start_ticks) max_ticks = start_ticks;
    if (max_ticks > LT_BENCH_MAX) max_ticks = LT_BENCH_MAX;
    LT_MKDIR("artifacts");
    lt_bench_stage_t stages[32];
    int stage_count = 0;
    int32_t ticks = start_ticks;
    int32_t stop_ticks = 0;
    const char *result = "clear";
    char previous[65] = { 0 };
    simcore_world_t *world = host_build_world();
    if (!world) {
        result = "bruch";
        stop_ticks = ticks;
    } else {
        host_playthrough_cpu_reset();
    }
    int32_t previous_ticks = 0;
    int32_t day_ticks = HOST_TICKS_PER_DAY > 0 ? HOST_TICKS_PER_DAY : 1;
    while (world && ticks <= max_ticks && stage_count < 32) {
        int64_t started = lt_now_ms();
        simcore_result_t status = SIMCORE_OK;
        int32_t delta = ticks - previous_ticks;
        int32_t days = delta / day_ticks;
        int32_t rest = delta % day_ticks;
        for (int32_t day = 0; day < days && status == SIMCORE_OK; ++day) {
            status = simcore_tick(world, day_ticks);
            if (status == SIMCORE_OK) host_playthrough_cpu_step(world);
        }
        if (status == SIMCORE_OK && rest > 0) status = simcore_tick(world, rest);
        int64_t elapsed = lt_now_ms() - started;
        uint32_t citizens = 0, sites = 0, regions = 0, rooms = 0;
        simcore_get_citizen_count(world, &citizens);
        simcore_get_site_count(world, &sites);
        simcore_get_claim_count(world, &regions);
        simcore_get_room_count(world, &rooms);
        lt_hash_hex(world, stages[stage_count].hash);
        stages[stage_count].ticks = ticks;
        stages[stage_count].ms = elapsed;
        stages[stage_count].citizens = citizens;
        stages[stage_count].sites = sites;
        stages[stage_count].regions = regions;
        stages[stage_count].rooms = rooms;
        ++stage_count;
        previous_ticks = ticks;
        if (status != SIMCORE_OK || citizens == 0) {
            result = "bruch";
            stop_ticks = ticks;
            break;
        }
        if (previous[0] && strcmp(previous, stages[stage_count - 1].hash) == 0) {
            result = "loop";
            stop_ticks = ticks;
            break;
        }
        snprintf(previous, sizeof(previous), "%s",
                 stages[stage_count - 1].hash);
        if (ticks > max_ticks / 2) break;
        ticks *= 2;
    }
    if (world) simcore_destroy(world);
    FILE *json = fopen(LT_BENCH_JSON, "wb");
    if (json) {
        fprintf(json, "{\n  \"slice\": \"LongturnBench\",\n"
                      "  \"startTicks\": %d,\n  \"maxTicks\": %d,\n"
                      "  \"stageCount\": %d,\n  \"result\": \"%s\",\n"
                      "  \"stopTicks\": %d,\n  \"stages\": [\n",
                start_ticks, max_ticks, stage_count, result, stop_ticks);
        for (int i = 0; i < stage_count; ++i) {
            fprintf(json, "    {\"ticks\": %d, \"ms\": %lld, "
                          "\"citizens\": %u, \"sites\": %u, "
                          "\"regions\": %u, \"rooms\": %u, "
                          "\"hash\": \"%s\"}%s\n",
                    stages[i].ticks, (long long)stages[i].ms,
                    stages[i].citizens, stages[i].sites,
                    stages[i].regions, stages[i].rooms, stages[i].hash,
                    i + 1 < stage_count ? "," : "");
        }
        fprintf(json, "  ]\n}\n");
        fclose(json);
    }
    FILE *md = fopen(LT_BENCH_MD, "wb");
    if (md) {
        fprintf(md, "# Longturn-Benchmark\n\nSkaliert die Ticks und stoppt bei "
                    "Bruch oder Loop; kein fester Plan.\n\n"
                    "| Stufe | Ticks | ms | ms/1000 Ticks | Buerger | "
                    "Staetten | Regionen | Raeume | Hash |\n"
                    "|---:|---:|---:|---:|---:|---:|---:|---:|---|\n");
        for (int i = 0; i < stage_count; ++i) {
            int32_t delta = stages[i].ticks - (i > 0 ? stages[i - 1].ticks : 0);
            double per_k = delta > 0
                ? (double)stages[i].ms * 1000.0 / (double)delta : 0.0;
            fprintf(md, "| %d | %d | %lld | %.3f | %u | %u | %u | %u | %s |\n",
                    i + 1, stages[i].ticks, (long long)stages[i].ms, per_k,
                    stages[i].citizens, stages[i].sites, stages[i].regions,
                    stages[i].rooms, stages[i].hash);
        }
        if (stop_ticks) {
            fprintf(md, "\n**Ergebnis:** %s bei %d\n", result, stop_ticks);
        } else {
            fprintf(md, "\n**Ergebnis:** %s\n", result);
        }
        fclose(md);
    }
    if (stop_ticks) {
        fprintf(stderr, "LONGTURN BENCH %s %d Stufen, Ergebnis %s bei %d, "
                        "groesste Stufe %d Ticks\n",
                stage_count > 0 ? "PASS" : "FAIL", stage_count, result,
                stop_ticks,
                stage_count > 0 ? stages[stage_count - 1].ticks : 0);
    } else {
        fprintf(stderr, "LONGTURN BENCH %s %d Stufen, Ergebnis %s, "
                        "groesste Stufe %d Ticks\n",
                stage_count > 0 ? "PASS" : "FAIL", stage_count, result,
                stage_count > 0 ? stages[stage_count - 1].ticks : 0);
    }
    return stage_count > 0 && strcmp(result, "clear") == 0 ? 0 : 1;
}
