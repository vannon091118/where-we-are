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
/* Anzeigetakt des Live-Hosts; keine Simulationsregel. */
#define HOST_LIVE_TICK_SECONDS 0.25
bool host_live_advance(simcore_world_t *world, int *ticks_done,
                       double *accumulator, double frame_seconds, bool paused);
bool host_select_citizen(simcore_world_t *world, uint32_t citizen);
uint32_t host_selected_citizen(const simcore_world_t *world);
void host_render_frame(RenderTexture2D target, simcore_world_t *world,
                       int ticks_done, const host_selection_t *selection,
                       const char *start, const char *current,
                       const char *notice, host_layout_t layout,
                       const host_click_trace_t *click,
                       const char *sequence);
bool host_capture(RenderTexture2D target, simcore_world_t *world,
                  int ticks_done, const host_selection_t *selection,
                  const char *start, const char *current, const char *notice,
                  host_layout_t layout, const host_click_trace_t *click,
                  const char *sequence, const char *path,
                  char pixel_sha[65]);

#endif /* HOST_SESSION_H */
