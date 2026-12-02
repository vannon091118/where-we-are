#ifndef HOST_LIVE_ACTIONS_H
#define HOST_LIVE_ACTIONS_H

#include "raylib.h"
#include "selection.h"
#include "simcore.h"
#include "world_view.h"

#include <stdbool.h>
#include <stdint.h>

/* M5.1: Auswahl und Arbeit am Weltklick. Der Zustand ist reine Anzeige;
   jede Wirkung laeuft als Command durch den Kern. */
typedef struct host_live_actions {
    host_selection_t selection;
    bool work_tool;
    bool build_tool;
    int32_t room_type;
    int32_t hover_col;
    int32_t hover_row;
    bool hover_valid;
    int32_t plan_status; /* letzter simcore_plan_room-Status, nur Anzeige */
    int32_t plan_branch;
    int32_t plan_stone;
    char plan_reason[64];
    char notice[96];
    bool notice_ok;
    /* M5.4: 0 zu, 1 Ereignisse, 2 Rezepte. Reine Anzeige. */
    int32_t panel;
    int32_t recipe_index;
    int32_t last_status; /* letzter Kernstatus für Beleg und Meldung */
} host_live_actions_t;

void host_live_actions_init(host_live_actions_t *state);
bool host_live_actions_click(host_live_actions_t *state,
                             simcore_world_t *world,
                             const host_camera_t *camera, Vector2 view_point);
void host_live_actions_draw(const host_world_view_t *view,
                            const simcore_world_t *world,
                            const host_live_actions_t *state);
void host_live_actions_cancel(host_live_actions_t *state);
void host_live_actions_hover(host_live_actions_t *state,
                             const simcore_world_t *world,
                             const host_camera_t *camera, Vector2 view_point);
bool host_live_actions_citizen_point(const simcore_world_t *world,
                                     uint32_t id, Vector2 *out);

#endif /* HOST_LIVE_ACTIONS_H */
