#ifndef HOST_SESSION_H
#define HOST_SESSION_H

#include "raylib.h"
#include "simcore.h"
#include "view.h"

#include <stdbool.h>
#include <stddef.h>

typedef struct {
    float virtual_x, virtual_y;
    float screen_x, screen_y;
} host_click_record_t;

bool host_hash_now(simcore_world_t *world, char out[65]);
bool host_advance_ticks(simcore_world_t *world, int *ticks_done, int count);
bool host_select_citizen(simcore_world_t *world, uint32_t citizen);
uint32_t host_selected_citizen(const simcore_world_t *world);
bool host_handle_screen_click(simcore_world_t *world, int *ticks_done,
                              Vector2 screen, host_layout_t layout,
                              char *notice, size_t notice_cap);
bool host_click_virtual(simcore_world_t *world, int *ticks_done,
                        host_layout_t layout, Vector2 point,
                        host_click_record_t *record, char *notice,
                        size_t notice_cap);
void host_render_frame(RenderTexture2D target, simcore_world_t *world,
                       int ticks_done, uint32_t selected, const char *start,
                       const char *current, const char *notice,
                       host_layout_t layout);
bool host_capture(RenderTexture2D target, simcore_world_t *world,
                  int ticks_done, uint32_t selected, const char *start,
                  const char *current, const char *notice,
                  host_layout_t layout, const char *path);

#endif /* HOST_SESSION_H */
