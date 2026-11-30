#ifndef HOST_WORLD_HUD_H
#define HOST_WORLD_HUD_H

#include "simcore.h"
#include "world_view.h"

void host_world_hud_draw(const host_world_view_t *view,
                         const simcore_world_t *world);

#endif /* HOST_WORLD_HUD_H */
