#ifndef HOST_WORLD_H
#define HOST_WORLD_H

#include "simcore.h"

#include <stdbool.h>

simcore_world_t *host_build_world(void);

/* Startbedingungen des Hosts (content/kernel.json ueber den Header). */
bool host_world_config(simcore_config_t *out);
simcore_world_t *host_build_world_m32(void);
simcore_world_t *host_build_world_m6(void);

#endif /* HOST_WORLD_H */
