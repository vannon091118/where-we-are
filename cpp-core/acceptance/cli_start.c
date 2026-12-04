/* Kommando `start` der Zeilen-CLI: Startbedingungen pruefen und die Welt bis
   zum Zieljahr rechnen. Eigene Datei, weil simcore_cli.c in der Hotzone liegt
   und nicht wachsen darf.

   Format: start <seed> <zieljahr> [pruefjahre]
   Ausgabe: eine JSON-Zeile je Schritt, dieselbe Form wie die uebrigen
   Kommandos. Ohne bestandene Vorpruefung wird keine Welt gestartet. */
#include "cli_start.h"
#include "state_json.h"

#include "longterm_json.h"

#include <stdio.h>
#include <string.h>

/* Startbedingungen Jahr 0 aus content/kernel.json. Ein Ort fuer diese Werte
   im CLI-Pfad; der Host liest dieselben Zahlen aus seinem Header. */
simcore_config_t cli_start_config(uint64_t seed) {
    simcore_config_t cfg;
    memset(&cfg, 0, sizeof(cfg));
    cfg.seed = seed;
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

static void emit_urteil(const simcore_viability_t *verdict, int32_t ziel) {
    printf("{\"viable\":%d,\"years\":%d,\"populationStart\":%d,"
           "\"populationEnd\":%d,\"extinctions\":%d,\"factionsAlive\":%d,"
           "\"goal\":%d}\n",
           (int)verdict->viable, (int)verdict->years, (int)verdict->population_start,
           (int)verdict->population_end, (int)verdict->extinctions,
           (int)verdict->factions_alive, (int)ziel);
}

int cli_start_command(const char *line, simcore_world_t **world) {
    char name[24] = {0};
    long long seed = 0;
    long long ziel = 0;
    long long pruefung = 120;
    if (sscanf(line, "%23s %lld %lld %lld", name, &seed, &ziel, &pruefung) < 3) {
        return 0;
    }
    if (strcmp(name, "start") != 0) {
        return 0;
    }
    if (ziel < 0 || ziel > SIMCORE_LONGTERM_MAX_YEARS || pruefung <= 0
        || pruefung > SIMCORE_LONGTERM_MAX_YEARS) {
        emit_status(SIMCORE_ERR_INVALID_ARG);
        return 1;
    }
    simcore_config_t cfg = cli_start_config((uint64_t)seed);
    simcore_viability_t verdict;
    memset(&verdict, 0, sizeof(verdict));
    simcore_result_t status = simcore_check_start(&cfg, (int32_t)pruefung, &verdict);
    if (status != SIMCORE_OK) {
        emit_status(status);
        return 1;
    }
    emit_urteil(&verdict, (int32_t)ziel);
    if (!verdict.viable) {
        return 1;
    }
    if (*world) {
        simcore_destroy(*world);
        *world = NULL;
    }
    state_reset_tracking();
    if (simcore_create(world) != SIMCORE_OK) {
        printf("{\"status\":-2}\n");
        return 1;
    }
    simcore_longterm_view_t view;
    memset(&view, 0, sizeof(view));
    status = simcore_start_world(*world, &cfg, (int32_t)ziel, &view);
    if (status != SIMCORE_OK) {
        emit_status(status);
        simcore_destroy(*world);
        *world = NULL;
        return 1;
    }
    printf("{\"start\":%d,\"goal\":%d,\"yearsRun\":%d,\"populationEnd\":%d,"
           "\"factionsAlive\":%d,\"extinctions\":%d}\n",
           0, (int)ziel, (int)view.years_run, (int)view.population_end,
           (int)view.factions_alive, (int)view.extinctions);
    emit_longterm_view(&view);
    return 1;
}
