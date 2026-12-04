#ifndef HOST_WORLD_DEMO_H_INCLUDED
#define HOST_WORLD_DEMO_H_INCLUDED

#include <stdbool.h>
#include "simcore.h"

int host_run_world_demo(void);
int host_run_world_live(void);
/* Live-Ansicht mit bereits gestarteter Welt (Einstieg bei Jahr 0). */
int host_run_world_live_world(simcore_world_t *world);
int host_run_world_live_flow(void);
int host_run_world_live_check(void);
bool host_m5_reference_hash(char out[65]);

#endif /* HOST_WORLD_DEMO_H_INCLUDED */
