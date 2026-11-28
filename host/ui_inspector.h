/* Öffentliche Zeichenfunktion des M3.2-Inspektors. */
#ifndef HOST_UI_INSPECTOR_H
#define HOST_UI_INSPECTOR_H

#include "actions.h"
#include "simcore.h"
#include "selection.h"
#include "view.h"

void host_ui_draw_inspector(const simcore_world_t *world,
                            const host_selection_t *selection);
void host_ui_draw_inspector_mode(const simcore_world_t *world,
                                 const host_selection_t *selection,
                                 host_ui_mode_t mode,
                                 const host_action_state_t *actions);

#endif
