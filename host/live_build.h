#ifndef HOST_LIVE_BUILD_H
#define HOST_LIVE_BUILD_H

#include "live_actions.h"

const char *host_live_room_label(int32_t type);
void host_live_build_toggle(host_live_actions_t *state);
void host_live_build_cycle(host_live_actions_t *state);
void host_live_build_hover(host_live_actions_t *state,
                           const simcore_world_t *world,
                           const host_camera_t *camera, Vector2 view_point);
bool host_live_build_click(host_live_actions_t *state,
                           simcore_world_t *world,
                           const host_camera_t *camera, Vector2 view_point);
/* Der Bau-Ghost liest Breite/Höhe über simcore_get_room_type. */
void host_live_build_draw(const host_world_view_t *view,
                          const host_live_actions_t *state);

#endif /* HOST_LIVE_BUILD_H */
