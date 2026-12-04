#ifndef WORLD_LONGTERM_INTERNAL_H
#define WORLD_LONGTERM_INTERNAL_H

/* Gemeinsame Bausteine der Langzeit-Welt. Die Zahlen sind Vertrag: sie stehen
   hier einmal, damit Umwelt, NPC, Handel und Fraktionen dieselben Grenzen
   benutzen. */
#include "world_internal.h"

#define LT_MIN_RES 5
#define LT_MAX_RES 150
#define LT_MIN_POP 5
#define LT_MAX_POP 2000
#define LT_MAX_CAP 1600
#define LT_ERA_WINDOW 37u

#define LT_SALT_CLIMATE 200u
#define LT_SALT_WEATHER 201u
#define LT_SALT_DISASTER 202u
#define LT_SALT_GROWTH 210u
#define LT_SALT_TRADE_A 220u
#define LT_SALT_TRADE_B 221u
#define LT_SALT_TRADE_KIND 222u
#define LT_SALT_WAR 230u
#define LT_SALT_WAR_LOSS 231u
#define LT_SALT_WAR_TAKE 232u
#define LT_SALT_WAR_LOOT 233u
#define LT_SALT_REVIVE 234u
#define LT_SALT_LAND 235u
#define LT_SALT_WAR_DAMAGE 236u
#define LT_SALT_WORLD_EVENT 240u
#define LT_SALT_WORLD_KIND 241u
#define LT_SALT_WORLD_EFFECT 242u
#define LT_SALT_ARIDITY 250u
#define LT_SALT_METEOR 251u

/* Trockenheit: Startwert 0..99 je Region, ein Meteor als Anfangswert einer
   Region. Sie wandert jedes Jahr mit einem Achtel des Gefaelles zum Nachbarn;
   die Summe ueber die Welt bleibt damit gleich. */
#define LT_ARIDITY_BASE 100u
#define LT_METEOR_ARIDITY 1400
#define LT_ARIDITY_FLOW 8
#define LT_ARIDITY_PER_CAPACITY 8
#define LT_ARIDITY_CAP_DROP 120

/* Reihenfolge der Vorratsarten im Ledger; identisch zum oeffentlichen Trace. */
#define LT_RES_FOOD 0
#define LT_RES_WOOD 1
#define LT_RES_STONE 2
#define LT_RES_ORE 3
#define LT_RES_COUNT SIMCORE_LONGTERM_REGION_RESOURCES

/* Zustand einer Region vor einer Phase. */
typedef struct {
    uint32_t population;
    int32_t resources[LT_RES_COUNT];
    uint32_t sites;
    uint32_t garrison;
    int32_t faction;
} simcore_lt_state_t;

/* Tatsaechliche Aenderungen je Region und Ursache, waehrend eines Jahres. */
typedef struct {
    int32_t population[SIMCORE_MAX_REGIONS][SIMCORE_LONGTERM_CAUSE_COUNT];
    int32_t resources[SIMCORE_MAX_REGIONS][SIMCORE_LONGTERM_CAUSE_COUNT][LT_RES_COUNT];
} simcore_lt_ledger_t;

void world_lt_clamp_population(simcore_region_t *region);
void world_lt_add_resource(int32_t *value, int32_t delta);
int32_t world_lt_capacity(const simcore_region_t *region);
uint32_t world_lt_total_population(const simcore_world_t *world);
void world_lt_count_regions(const simcore_world_t *world,
                            uint32_t out[SIMCORE_FACTION_COUNT],
                            int32_t *out_dominant, uint32_t *out_alive);
uint64_t world_lt_region_hash(const simcore_world_t *world);
/* Chronik: eine Zeile je Region und Jahr, in der sich Siedlungen oder
   Herrschaft wirklich geaendert haben oder der Ledger einen Bevoelkerungs-
   verlust mit Ursache bucht. Quelle sind Zustandsvergleich und Ledger. */
void world_lt_history(simcore_world_t *world, uint32_t year,
                      const simcore_lt_state_t *start,
                      const simcore_lt_state_t *after,
                      const simcore_lt_ledger_t *ledger);
void world_lt_caravans(simcore_world_t *world, uint32_t year,
                       simcore_longterm_view_t *view);
void world_lt_faction_events(simcore_world_t *world, uint32_t year,
                             simcore_longterm_view_t *view,
                             simcore_lt_ledger_t *ledger,
                             simcore_longterm_war_record_t *war_out,
                             uint32_t war_capacity, uint32_t *war_count,
                             int war_exact);
/* Globale Weltlage: Seuche oder Aufschwung. Sie läuft vor Wetter und Arbeit. */
void world_lt_world_events(simcore_world_t *world, uint32_t year,
                           simcore_longterm_view_t *view);
void world_lt_weather(simcore_world_t *world, uint32_t year);
void world_lt_aridity_seed(simcore_world_t *world);
void world_lt_aridity_transport(simcore_world_t *world);
int32_t world_lt_aridity_dryness(const simcore_region_t *region);
void world_lt_disaster(simcore_world_t *world, uint32_t year,
                       simcore_longterm_view_t *view);
void world_lt_npc_actions(simcore_world_t *world, uint32_t year,
                          simcore_longterm_view_t *view,
                          simcore_lt_ledger_t *ledger);

/* Trace-Buchhaltung: Anfangsstand, Phasendifferenz, Regionssatz. */
void world_lt_snapshot(const simcore_world_t *world, simcore_lt_state_t out[SIMCORE_MAX_REGIONS]);
void world_lt_ledger_add_pop(simcore_lt_ledger_t *ledger, uint32_t region,
                             simcore_longterm_cause_t cause, int32_t delta);
void world_lt_ledger_add_resource(simcore_lt_ledger_t *ledger, uint32_t region,
                                  simcore_longterm_cause_t cause, int32_t resource,
                                  int32_t delta);
void world_lt_ledger_phase(simcore_lt_ledger_t *ledger,
                           const simcore_lt_state_t before[SIMCORE_MAX_REGIONS],
                           const simcore_lt_state_t after[SIMCORE_MAX_REGIONS],
                           simcore_longterm_cause_t cause);
void world_lt_write_region_record(simcore_longterm_region_record_t *out,
                                  int32_t year, uint32_t region_index,
                                  uint32_t region_id,
                                  const simcore_lt_state_t *start,
                                  const simcore_lt_state_t *end,
                                  const simcore_lt_ledger_t *ledger);

#endif /* WORLD_LONGTERM_INTERNAL_H */
