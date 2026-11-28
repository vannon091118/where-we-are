#ifndef HOST_UI_M34_H
#define HOST_UI_M34_H

#include "raylib.h"
#include "selection.h"
#include "simcore.h"
#include "view.h"

#include <stdint.h>

Rectangle host_m34_person_rect(uint32_t index);
void host_draw_scene_m34(simcore_world_t *world, int ticks_done,
                         const host_selection_t *selection,
                         const char *start_hash, const char *current_hash,
                         const char *notice, host_layout_t layout,
                         const host_click_trace_t *click,
                         const char *sequence);

#endif /* HOST_UI_M34_H */