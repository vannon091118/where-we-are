/* Das laufende Jahr der Welt. Eine Wahrheit fuer Anzeige, Spiel und Speicher:
   der Langzeitstand plus die Tage, die seither vergangen sind. */
#include "simcore.h"
#include "world_internal.h"

simcore_result_t simcore_get_year(const simcore_world_t *world, int32_t *out_year) {
    if (!world || !out_year) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    if (!world->initialized) {
        return SIMCORE_ERR_NOT_INITIALIZED;
    }
    int64_t days = 0;
    if (world->ticks_per_day > 0) {
        days = world->tick / (int64_t)world->ticks_per_day;
    }
    *out_year = world->year + (int32_t)(days / 360);
    return SIMCORE_OK;
}
