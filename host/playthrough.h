#ifndef HOST_PLAYTHROUGH_H_INCLUDED
#define HOST_PLAYTHROUGH_H_INCLUDED

#include "play_flow.h"
#include "simcore.h"

#include <stdbool.h>

void host_playthrough_enable(void);
void host_playthrough_set_ticks_per_frame(int ticks);
void host_playthrough_set_cpu(int on);
void host_playthrough_cpu_step(simcore_world_t *world);
void host_playthrough_cpu_reset(void);
bool host_playthrough_active(void);
bool host_playthrough_step(host_play_flow_t *flow, simcore_world_t **world,
                           int *ticks);
void host_playthrough_capture(void);
void host_playthrough_day0(simcore_world_t *world);
int host_playthrough_fehler(void);

#endif /* HOST_PLAYTHROUGH_H_INCLUDED */
