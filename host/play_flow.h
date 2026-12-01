#ifndef HOST_PLAY_FLOW_H_INCLUDED
#define HOST_PLAY_FLOW_H_INCLUDED

#include "simcore.h"

#include <stdbool.h>

typedef struct {
    bool paused;
    bool quit;
    int frame;
    int pause_frame;
    int resume_frame;
    int restart_frame;
    int quit_frame;
    int ticks_at_pause;
    int ticks_pause_end;
    int ticks_after_resume;
    int restart_tick;
    bool restart_paused;
} host_play_flow_t;

void host_play_flow_init(host_play_flow_t *flow);
bool host_play_flow_step(host_play_flow_t *flow, simcore_world_t **world,
                         int *ticks);
bool host_play_flow_test(void);
int host_play_flow_fehler(void);
void host_play_flow_enable_test(void);

#endif /* HOST_PLAY_FLOW_H_INCLUDED */
