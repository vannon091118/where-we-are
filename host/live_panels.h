#ifndef HOST_LIVE_PANELS_H
#define HOST_LIVE_PANELS_H

#include "live_actions.h"

/* M5.4: Ereignisse und Rezepte aus Kern-Views; die Auswahl ist Anzeige,
   die Rezeptzuweisung läuft über SIMCORE_CMD_ASSIGN_RECIPE. */
bool host_live_panels_key(host_live_actions_t *state, simcore_world_t *world);
bool host_live_panels_click(host_live_actions_t *state, simcore_world_t *world,
                            Vector2 point);
bool host_live_panels_activate(host_live_actions_t *state,
                               simcore_world_t *world);
void host_live_panels_draw(const host_world_view_t *view,
                           const simcore_world_t *world,
                           const host_live_actions_t *state);

#endif /* HOST_LIVE_PANELS_H */
