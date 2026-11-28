#ifndef HOST_DEMO_H
#define HOST_DEMO_H

#include "raylib.h"
#include "simcore.h"
#include "view.h"

int host_run_demo(simcore_world_t *world, RenderTexture2D target,
                  host_layout_t layout);

#endif /* HOST_DEMO_H */
