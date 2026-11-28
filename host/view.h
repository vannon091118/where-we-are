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
void host_draw_scene(simcore_world_t *world, int ticks_done, uint32_t selected,
                     const char *start_hash, const char *current_hash,
                     host_layout_t layout);
bool host_export_png(const char *path);

bool host_hit_step1(Vector2 virtual_point);
bool host_hit_step12(Vector2 virtual_point);
bool host_hit_citizen(Vector2 virtual_point, uint32_t *out_citizen);
Vector2 host_step1_center(void);
Vector2 host_step12_center(void);
Vector2 host_citizen_center(uint32_t citizen_id);

#endif /* HOST_VIEW_H_INCLUDED */
