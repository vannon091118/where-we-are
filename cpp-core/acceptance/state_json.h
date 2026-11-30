/* Zustandsausgabe für die Abnahme im Browser. */
#ifndef SIMCORE_STATE_JSON_H
#define SIMCORE_STATE_JSON_H

#include "simcore.h"

void emit_status(simcore_result_t result);
void emit_hash(simcore_world_t *world);
void emit_state(simcore_world_t *world);
/* Wissen: Pools je Domäne, Kandidaten und was schon erkannt ist. */
void emit_knowledge(simcore_world_t *world);
/* Bauplan: Maße und Kosten je Typ, ein Trockenlauf und die Karte der Zellen. */
void emit_rooms(void);
void emit_plan(int32_t type, int32_t col, int32_t row, int32_t status,
               int32_t branch, int32_t stone);
void emit_plans(const simcore_world_t *world, int32_t type);
void print_territory_json(const simcore_world_t *world);
void state_reset_tracking(void);
void state_track_site(uint32_t id);

#endif /* SIMCORE_STATE_JSON_H */
