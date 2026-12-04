/* Chronik des Jahreslaufs.

   Bis hierher schrieb nur die Vorgeschichte in die Geschichte; ein gespielter
   Jahreslauf veraenderte die Welt, ohne dass eine Zeile davon auffindbar war.
   Diese Datei schreibt, was das Jahr an Siedlungen und Herrschaft tatsaechlich
   bewegt hat. Die Quelle ist der Regionszustand vor und nach dem Jahr, kein
   Ereignisskript und kein zweiter Zaehler: eine Zeile entsteht nur, wenn sich
   Siedlungszahl oder Herrschaft wirklich geaendert haben. */
#include "world_longterm_internal.h"
#include "world_regions.h"

/* Prüfsumme des Regionenzustands nach einem Jahr. Sie ist kein Ersatz für den
   SHA-256 des Saves, sondern der schnelle Nachweis, dass der Jahreslauf den
   Zustand wirklich angefasst hat. */
uint64_t world_lt_region_hash(const simcore_world_t *world) {
    uint64_t hash = UINT64_C(1469598103934665603);
    for (uint32_t i = 0; i < SIMCORE_MAX_REGIONS; ++i) {
        const simcore_region_t *region = &world->regions[i];
        const uint32_t fields[] = {
            region->id, (uint32_t)region->faction, region->population,
            (uint32_t)region->wood, (uint32_t)region->stone, (uint32_t)region->ore,
            (uint32_t)region->food, (uint32_t)region->sites, region->garrison,
        };
        for (size_t field = 0; field < sizeof(fields) / sizeof(fields[0]); ++field) {
            hash = (hash ^ fields[field]) * UINT64_C(1099511628211);
        }
    }
    return hash;
}

/* Herrschaftswechsel: neues Volk an der Grenze, Eroberung oder Verlust der
   Herrschaft. Die Art folgt aus dem Wechsel, nicht aus dem Kalender. */
static int32_t lt_rule_kind(int32_t before, int32_t after) {
    if (world_faction_is_civ(after)) {
        return world_faction_is_civ(before) ? SIMCORE_HISTORY_WAR
                                            : SIMCORE_HISTORY_ARRIVAL;
    }
    return SIMCORE_HISTORY_SECESSION;
}

/* Kein Herrschaftswechsel, aber Menschen fehlen: der Ledger sagt, wodurch.
   Ein Jahr ohne Verlust schreibt hier nichts, auch wenn es unruhig war. */
static int32_t lt_loss_kind(const simcore_lt_ledger_t *ledger, uint32_t region) {
    if (ledger->population[region][SIMCORE_LONGTERM_CAUSE_WAR] < 0) {
        return SIMCORE_HISTORY_WAR;
    }
    if (ledger->population[region][SIMCORE_LONGTERM_CAUSE_WORLD_EVENT] < 0
        || ledger->population[region][SIMCORE_LONGTERM_CAUSE_DISASTER] < 0) {
        return SIMCORE_HISTORY_DISASTER;
    }
    return -1;
}

void world_lt_history(simcore_world_t *world, uint32_t year,
                      const simcore_lt_state_t *start,
                      const simcore_lt_state_t *after,
                      const simcore_lt_ledger_t *ledger) {
    for (uint32_t i = 0; i < SIMCORE_MAX_REGIONS; ++i) {
        const simcore_region_t *region = &world->regions[i];
        int rule_changed = after[i].faction != start[i].faction;
        if (rule_changed) {
            world_history_push(world, (int32_t)year,
                               lt_rule_kind(start[i].faction, after[i].faction),
                               (int32_t)region->id, after[i].faction);
        }
        if (after[i].sites > start[i].sites) {
            world_history_push(world, (int32_t)year, SIMCORE_HISTORY_FOUNDING,
                               (int32_t)region->id, after[i].faction);
        }
        /* Ein Wechsel der Herrschaft ist schon eine Zeile; erst wenn die
           Region bleibt und trotzdem Menschen fehlen, ist es eine eigene. */
        if (rule_changed) {
            continue;
        }
        int32_t kind = lt_loss_kind(ledger, i);
        if (kind >= 0) {
            world_history_push(world, (int32_t)year, kind,
                               (int32_t)region->id, after[i].faction);
        }
    }
}
