/* Werkzeugleiste und Fußzeile der M3.2-Auswahl-UI. */
#ifndef HOST_UI_CHROME_H
#define HOST_UI_CHROME_H

#include "simcore.h"
#include "selection.h"
#include "view.h"

void host_ui_draw_toolbar(const host_selection_t *selection);
void host_ui_draw_footer(const simcore_world_t *world, const char *hash,
                         host_layout_t layout, const char *sequence);

#endif
