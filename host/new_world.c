/* Ablauf des sichtbaren Einstiegs. Die Jahre laufen ueber den Kern; der Host
   zaehlt nichts selbst. */
#include "new_world.h"
#include "world.h"
#include "world_demo.h"

#include <stdio.h>
#include <string.h>

static int32_t nw_goal = 0;
static bool nw_active = false;

int host_new_world_preflight(simcore_viability_t *verdict) {
    if (!verdict) return 1;
    simcore_config_t cfg;
    if (!host_world_config(&cfg)) {
        fprintf(stderr, "BLOCK: Startbedingungen nicht lesbar\n");
        return 1;
    }
    memset(verdict, 0, sizeof(*verdict));
    if (simcore_check_start(&cfg, 120, verdict) != SIMCORE_OK) {
        fprintf(stderr, "BLOCK: Vorpruefung der Startbedingungen fehlgeschlagen\n");
        return 1;
    }
    if (!verdict->viable) {
        fprintf(stderr, "BLOCK: Startbedingungen tragen kein dauerhaftes Leben: "
                        "nach %d Jahren Bevoelkerung %d, Aussterben %d. "
                        "Keine Welt gestartet.\n",
                (int)verdict->years, (int)verdict->population_end,
                (int)verdict->extinctions);
        return 2;
    }
    return 0;
}

void host_new_world_begin(int32_t zieljahr) {
    nw_goal = zieljahr;
    nw_active = true;
}

bool host_new_world_active(void) { return nw_active; }
int32_t host_new_world_goal(void) { return nw_goal; }

bool host_new_world_step(simcore_world_t *world) {
    if (!nw_active || !world) return false;
    int32_t year = 0;
    if (simcore_get_year(world, &year) != SIMCORE_OK) return false;
    if (year >= nw_goal) {
        nw_active = false;
        printf("NEUE WELT Zieljahr %d erreicht; Uebergabe an den Spielbetrieb\n",
               (int)nw_goal);
        return false;
    }
    simcore_longterm_view_t view;
    memset(&view, 0, sizeof(view));
    if (simcore_longterm_run(world, year, 1, SIMCORE_LONGTERM_ALL, &view) != SIMCORE_OK) {
        fprintf(stderr, "BLOCK: Jahreslauf Jahr %d\n", (int)year + 1);
        nw_active = false;
        return false;
    }
    return true;
}

int host_run_new_world(int32_t zieljahr) {
    if (zieljahr < 0 || zieljahr > SIMCORE_LONGTERM_MAX_YEARS) {
        fprintf(stderr, "BLOCK: Zieljahr 0..%d erwartet\n", (int)SIMCORE_LONGTERM_MAX_YEARS);
        return 1;
    }
    simcore_viability_t verdict;
    int pre = host_new_world_preflight(&verdict);
    if (pre) return pre;
    printf("NEUE WELT Vorpruefung bestanden: %d Jahre, Bevoelkerung %d -> %d, "
           "Voelker %d, Aussterben %d\n", (int)verdict.years,
           (int)verdict.population_start, (int)verdict.population_end,
           (int)verdict.factions_alive, (int)verdict.extinctions);
    simcore_config_t cfg;
    if (!host_world_config(&cfg)) return 1;
    simcore_world_t *world = host_build_world();
    if (!world) return 1;
    simcore_longterm_view_t view;
    memset(&view, 0, sizeof(view));
    if (simcore_start_world(world, &cfg, 0, &view) != SIMCORE_OK) {
        fprintf(stderr, "BLOCK: Start bei Jahr 0\n");
        simcore_destroy(world);
        return 1;
    }
    int32_t year = 0;
    simcore_get_year(world, &year);
    printf("NEUE WELT gestartet bei Jahr %d, Zieljahr %d\n", (int)year, (int)zieljahr);
    host_new_world_begin(zieljahr);
    return host_run_world_live_world(world);
}
