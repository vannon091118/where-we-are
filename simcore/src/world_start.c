/* Start in Jahr 0: Vorpruefung der Startbedingungen und Startlauf.

   Die Vorpruefung rechnet auf einer Wegwerfwelt und laesst den Aufrufer
   unberuehrt. Der Startlauf benutzt genau den Jahrespfad der Langzeit-Welt;
   Pruefung, Spiel und Anzeige lesen damit dieselbe Regel und denselben
   Zustand. Es gibt keine zweite Simulation und keine geskripteten Ereignisse. */
#include "simcore.h"

#include <string.h>

/* Ein Urteil aus der Jahresbilanz. Kein Schaetzwert, keine Formel:
   Bevoelkerung muss leben, kein Volk darf aussterben. */
static void urteil(simcore_viability_t *out, const simcore_longterm_view_t *view) {
    out->years = (int32_t)view->years_run;
    out->population_start = (int32_t)view->population_start;
    out->population_end = (int32_t)view->population_end;
    out->extinctions = (int32_t)view->extinctions;
    out->factions_alive = (int32_t)view->factions_alive;
    out->viable = (view->population_end > 0 && view->extinctions == 0) ? 1 : 0;
}

/* Startjahr 0 traegt noch keinen Jahreslauf. Die Bilanz kommt aus den
   Regionen, die die Vorgeschichte hinterlassen hat. */
static simcore_result_t bilanz_ohne_lauf(const simcore_world_t *world,
                                         simcore_longterm_view_t *out) {
    memset(out, 0, sizeof(*out));
    out->start_year = 0;
    out->end_year = 0;
    for (uint32_t i = 0; i < SIMCORE_MAX_REGIONS; ++i) {
        simcore_region_view_t region;
        memset(&region, 0, sizeof(region));
        simcore_result_t status = simcore_get_region(world, i, &region);
        if (status != SIMCORE_OK) {
            return status;
        }
        out->population_start += region.population;
        if (region.population > 0) {
            out->factions_alive += 1;
        }
    }
    out->population_end = out->population_start;
    out->dominant = 0;
    return SIMCORE_OK;
}

simcore_result_t simcore_check_start(const simcore_config_t *cfg, int32_t years,
                                     simcore_viability_t *out) {
    if (!cfg || !out || years <= 0 || years > SIMCORE_LONGTERM_MAX_YEARS) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    memset(out, 0, sizeof(*out));
    simcore_world_t *probe = NULL;
    simcore_result_t status = simcore_create(&probe);
    if (status != SIMCORE_OK) {
        return status;
    }
    status = simcore_init(probe, cfg);
    if (status == SIMCORE_OK) {
        simcore_longterm_view_t view;
        memset(&view, 0, sizeof(view));
        status = simcore_longterm_run(probe, 0, years, SIMCORE_LONGTERM_ALL, &view);
        if (status == SIMCORE_OK) {
            urteil(out, &view);
        }
    }
    simcore_destroy(probe);
    return status;
}

simcore_result_t simcore_start_world(simcore_world_t *world, const simcore_config_t *cfg,
                                     int32_t zieljahr, simcore_longterm_view_t *out_view) {
    if (!world || !cfg || !out_view || zieljahr < 0
        || zieljahr > SIMCORE_LONGTERM_MAX_YEARS) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    simcore_result_t status = simcore_init(world, cfg);
    if (status != SIMCORE_OK) {
        return status;
    }
    if (zieljahr == 0) {
        return bilanz_ohne_lauf(world, out_view);
    }
    memset(out_view, 0, sizeof(*out_view));
    return simcore_longterm_run(world, 0, zieljahr, SIMCORE_LONGTERM_ALL, out_view);
}
