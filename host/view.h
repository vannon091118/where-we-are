#ifndef HOST_VIEW_H_INCLUDED
#define HOST_VIEW_H_INCLUDED

#include "raylib.h"
#include "simcore.h"

#include <stdbool.h>
#include <stdint.h>

#define HOST_VIEW_W 480
#define HOST_VIEW_H 270

typedef struct {
    int screen_w;
    int screen_h;
    int scale;
    int x;
    int y;
    int width;
    int height;
} host_layout_t;

host_layout_t host_layout_for(int screen_w, int screen_h);
bool host_screen_to_virtual(Vector2 screen, host_layout_t layout, Vector2 *out);
void host_present(RenderTexture2D target, host_layout_t layout);

int64_t host_total_amount(const simcore_world_t *world, int32_t resource);
struct host_selection;
struct host_click_trace;
void host_draw_scene(simcore_world_t *world, int ticks_done,
                     const struct host_selection *selection,
                     const char *start_hash, const char *current_hash,
                     const char *notice, host_layout_t layout,
                     const struct host_click_trace *click,
                     const char *sequence);
void host_draw_events(const simcore_world_t *world);
bool host_export_png(const char *path);

#endif /* HOST_VIEW_H_INCLUDED */
