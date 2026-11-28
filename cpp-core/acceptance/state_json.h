/* Zustandsausgabe für die Abnahme im Browser. */
#ifndef SIMCORE_STATE_JSON_H
#define SIMCORE_STATE_JSON_H

#include "simcore.h"

void emit_status(simcore_result_t result);
void emit_hash(simcore_world_t *world);
void emit_state(simcore_world_t *world);
void state_reset_tracking(void);
void state_track_site(uint32_t id);

#endif /* SIMCORE_STATE_JSON_H */
