/* Werkzeugleiste und Fußzeile der M3.2-Auswahl-UI. */
#ifndef HOST_UI_CHROME_H
#define HOST_UI_CHROME_H

#include "actions.h"
#include "simcore.h"
#include "selection.h"
#include "view.h"

typedef enum {
    HOST_TOOLBAR_TIME = 0,
    HOST_TOOLBAR_WORK = 1,
    HOST_TOOLBAR_BUILD = 2,
    HOST_TOOLBAR_MAP = 3,
    HOST_TOOLBAR_HELP = 4,
    HOST_TOOLBAR_COUNT = 5
} host_toolbar_index_t;

Rectangle host_toolbar_rect(int index);
void host_ui_draw_toolbar(const host_selection_t *selection,
                          host_ui_mode_t mode,
                          const host_action_state_t *actions,
                          bool build_available);
void host_ui_draw_footer(const simcore_world_t *world, const char *hash,
                         host_layout_t layout, const char *sequence,
                         host_ui_mode_t mode);

#endif
