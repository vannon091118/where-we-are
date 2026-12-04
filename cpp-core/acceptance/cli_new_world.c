/* Kommando `newworld <seed> <zieljahr> [pruefjahre]`: derselbe Ablauf wie im
   Host, nur ohne Fenster. Vorpruefung, Start bei Jahr 0, ein Jahreslauf je
   Jahr, Probe der Regionswerte, danach Uebergabe an den normalen Spielbetrieb.

   Alles kommt aus dem Kern: simcore_check_start, simcore_start_world,
   simcore_longterm_run, simcore_get_region, simcore_get_year. Es gibt keine
   geskripteten Ereignisse und keinen zweiten Simulationspfad. */
#include "cli_new_world.h"
#include "cli_start.h"

#include <stdio.h>
#include <string.h>

typedef struct {
    int32_t year;
    uint32_t population;
    uint32_t sites;
    uint32_t regions_alive;
    uint32_t history;
} sample_t;

/* Eine Probe aus dem Kern: Bevoelkerung und Siedlungen sind Summen der
   Regionen, das Jahr kommt aus simcore_get_year. */
static int probe(simcore_world_t *world, sample_t *out) {
    memset(out, 0, sizeof(*out));
    if (simcore_get_year(world, &out->year) != SIMCORE_OK) return 0;
    uint32_t regions = 0;
    if (simcore_get_region_count(world, &regions) != SIMCORE_OK) return 0;
    for (uint32_t i = 0; i < regions; ++i) {
        simcore_region_view_t region;
        memset(&region, 0, sizeof(region));
        if (simcore_get_region(world, i, &region) != SIMCORE_OK) return 0;
        out->population += region.population;
        out->sites += region.sites;
        if (region.population > 0) out->regions_alive += 1;
    }
    if (simcore_get_history_count(world, &out->history) != SIMCORE_OK) return 0;
    return 1;
}

static void emit_sample(const char *kind, const sample_t *sample) {
    printf("{\"%s\":1,\"year\":%d,\"population\":%u,\"sites\":%u,"
           "\"regionsAlive\":%u,\"history\":%u}\n",
           kind, (int)sample->year, sample->population, sample->sites,
           sample->regions_alive, sample->history);
}

static int hash_hex(simcore_world_t *world, char out[65]) {
    uint8_t raw[32];
    if (simcore_get_hash(world, raw) != SIMCORE_OK) return 0;
    static const char digits[] = "0123456789abcdef";
    for (int i = 0; i < 32; ++i) {
        out[i * 2] = digits[raw[i] >> 4];
        out[i * 2 + 1] = digits[raw[i] & 0x0F];
    }
    out[64] = '\0';
    return 1;
}

int cli_new_world_command(const char *line, simcore_world_t **world) {
    char name[24] = {0};
    long long seed = 0;
    long long ziel = 0;
    long long pruefung = 120;
    if (sscanf(line, "%23s %lld %lld %lld", name, &seed, &ziel, &pruefung) < 3) {
        return 0;
    }
    if (strcmp(name, "newworld") != 0) return 0;
    if (ziel < 0 || ziel > SIMCORE_LONGTERM_MAX_YEARS || pruefung <= 0
        || pruefung > SIMCORE_LONGTERM_MAX_YEARS) {
        printf("{\"status\":%d}\n", (int)SIMCORE_ERR_INVALID_ARG);
        return 1;
    }
    simcore_config_t cfg = cli_start_config((uint64_t)seed);
    simcore_viability_t verdict;
    memset(&verdict, 0, sizeof(verdict));
    simcore_result_t status = simcore_check_start(&cfg, (int32_t)pruefung, &verdict);
    if (status != SIMCORE_OK) {
        printf("{\"status\":%d}\n", (int)status);
        return 1;
    }
    printf("{\"preflight\":1,\"years\":%d,\"populationStart\":%d,\"populationEnd\":%d,"
           "\"extinctions\":%d,\"factionsAlive\":%d,\"viable\":%d}\n",
           (int)verdict.years, (int)verdict.population_start,
           (int)verdict.population_end, (int)verdict.extinctions,
           (int)verdict.factions_alive, (int)verdict.viable);
    if (!verdict.viable) {
        fprintf(stderr, "BLOCK: Startbedingungen tragen kein dauerhaftes Leben "
                        "(Bevoelkerung %d, Aussterben %d); keine Welt gestartet.\n",
                (int)verdict.population_end, (int)verdict.extinctions);
        printf("{\"start\":0,\"abgebrochen\":\"nicht_lebensfaehig\"}\n");
        return 1;
    }
    if (*world) {
        simcore_destroy(*world);
        *world = NULL;
    }
    if (simcore_create(world) != SIMCORE_OK) {
        printf("{\"status\":-2}\n");
        return 1;
    }
    simcore_longterm_view_t view;
    memset(&view, 0, sizeof(view));
    status = simcore_start_world(*world, &cfg, 0, &view);
    if (status != SIMCORE_OK) {
        printf("{\"status\":%d}\n", (int)status);
        simcore_destroy(*world);
        *world = NULL;
        return 1;
    }
    sample_t sample;
    if (!probe(*world, &sample)) {
        printf("{\"status\":-3}\n");
        return 1;
    }
    emit_sample("start", &sample);
    for (int32_t year = 1; year <= (int32_t)ziel; ++year) {
        int32_t now = 0;
        if (simcore_get_year(*world, &now) != SIMCORE_OK || now != year - 1) {
            printf("{\"status\":-4,\"year\":%d}\n", (int)year);
            return 1;
        }
        memset(&view, 0, sizeof(view));
        status = simcore_longterm_run(*world, year - 1, 1, SIMCORE_LONGTERM_ALL, &view);
        if (status != SIMCORE_OK) {
            printf("{\"status\":%d,\"year\":%d}\n", (int)status, (int)year);
            return 1;
        }
        if (year == 1 || year == ziel || (ziel > 10 && year % (ziel / 10) == 0)) {
            if (!probe(*world, &sample)) {
                printf("{\"status\":-3}\n");
                return 1;
            }
            emit_sample("yearSample", &sample);
        }
    }
    char before[65] = {0};
    char after[65] = {0};
    if (!probe(*world, &sample) || !hash_hex(*world, before)) {
        printf("{\"status\":-3}\n");
        return 1;
    }
    /* Uebergabe: dieselbe Welt laeuft als normales Spiel weiter. */
    if (simcore_tick(*world, cfg.ticks_per_day * 2) != SIMCORE_OK
        || !hash_hex(*world, after)) {
        printf("{\"status\":-5}\n");
        return 1;
    }
    sample_t handed;
    if (!probe(*world, &handed)) {
        printf("{\"status\":-3}\n");
        return 1;
    }
    printf("{\"handover\":1,\"goal\":%d,\"year\":%d,\"population\":%u,"
           "\"sites\":%u,\"regionsAlive\":%u,\"hashBefore\":\"%s\","
           "\"hashAfter\":\"%s\",\"playable\":%d}\n",
           (int)ziel, (int)handed.year, handed.population, handed.sites,
           handed.regions_alive, before, after,
           strcmp(before, after) != 0 ? 1 : 0);
    return 1;
}
