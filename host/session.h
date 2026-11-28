#ifndef HOST_SESSION_H
#define HOST_SESSION_H

#include "raylib.h"
#include "selection.h"
#include "simcore.h"
#include "view.h"

#include <stdbool.h>
#include <stdint.h>

bool host_hash_now(simcore_world_t *world, char out[65]);
bool host_advance_ticks(simcore_world_t *world, int *ticks_done, int count);
bool host_select_citizen(simcore_world_t *world, uint32_t citizen);
uint32_t host_selected_citizen(const simcore_world_t *world);
struct host_action_state;
void host_render_frame(RenderTexture2D target, simcore_world_t *world,
                       int ticks_done, const host_selection_t *selection,
                       const char *start, const char *current,
                       const char *notice, host_layout_t layout,
                       const host_click_trace_t *click,
                       const char *sequence);
void host_render_frame_mode(RenderTexture2D target, simcore_world_t *world,
                            int ticks_done,
                            const host_selection_t *selection,
                            const char *start, const char *current,
                            const char *notice, host_layout_t layout,
                            const host_click_trace_t *click,
                            const char *sequence,
                            const struct host_action_state *actions,
                            host_ui_mode_t mode);
bool host_capture(RenderTexture2D target, simcore_world_t *world,
                  int ticks_done, const host_selection_t *selection,
                  const char *start, const char *current, const char *notice,
                  host_layout_t layout, const host_click_trace_t *click,
                  const char *sequence, const char *path,
                  char pixel_sha[65]);
bool host_capture_mode(RenderTexture2D target, simcore_world_t *world,
                       int ticks_done, const host_selection_t *selection,
                       const char *start, const char *current,
                       const char *notice, host_layout_t layout,
                       const host_click_trace_t *click, const char *sequence,
                       const char *path, char pixel_sha[65],
                       const struct host_action_state *actions,
                       host_ui_mode_t mode);

#endif /* HOST_SESSION_H */
