#ifndef HOST_ACTIONS_H
#define HOST_ACTIONS_H

#include "raylib.h"
#include "selection.h"
#include "simcore.h"
#include "view.h"

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    HOST_TOOL_NONE = 0,
    HOST_TOOL_WORK = 1,
    HOST_TOOL_BUILD = 2
} host_tool_t;

typedef struct host_action_state {
    host_selection_t selection;
    host_tool_t tool;
    char notice[96];
    bool notice_ok;
    bool has_action;
    char action_key[24];
    bool action_ok;
    uint32_t action_citizen;
    uint32_t action_site;
    uint32_t action_room;
    int32_t action_col;
    int32_t action_row;
} host_action_state_t;

const char *host_tool_key(host_tool_t tool);
void host_action_init(host_action_state_t *state);
bool host_action_click(simcore_world_t *world, host_layout_t layout,
                       Vector2 screen_point, host_action_state_t *state,
                       host_click_trace_t *trace);

#endif /* HOST_ACTIONS_H */