/* Öffentliche Zeichenfunktion des M3.2-Inspektors. */
#ifndef HOST_UI_INSPECTOR_H
#define HOST_UI_INSPECTOR_H

#include "simcore.h"
#include "selection.h"

void host_ui_draw_inspector(const simcore_world_t *world,
                            const host_selection_t *selection);

#endif
