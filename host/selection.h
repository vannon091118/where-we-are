#ifndef HOST_SELECTION_H
#define HOST_SELECTION_H

#include "raylib.h"
#include "simcore.h"
#include "view.h"

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    HOST_SELECT_NONE = 0,
    HOST_SELECT_CITIZEN = 1,
    HOST_SELECT_SITE = 2,
    HOST_SELECT_ROOM = 3,
    HOST_SELECT_BUILD = 4
} host_select_kind_t;

#define HOST_BUILD_SPOT_ID 1u
#define HOST_BUILD_SPOT_COL 7
#define HOST_BUILD_SPOT_ROW 0

typedef struct host_selection {
    host_select_kind_t kind;
    uint32_t id;
} host_selection_t;

typedef struct host_click_trace {
    bool hit;
    bool outside;
    Vector2 screen;
    Vector2 virtual_point;
    Rectangle rect;
    char widget[32];
    host_selection_t selected;
} host_click_trace_t;

const char *host_select_kind_key(host_select_kind_t kind);
bool host_selection_equal(const host_selection_t *a, const host_selection_t *b);
bool host_selection_rect(const simcore_world_t *world,
                         const host_selection_t *selection, Rectangle *out);
bool host_build_spot_present(const simcore_world_t *world);
bool host_hit_test(const simcore_world_t *world, Vector2 virtual_point,
                   host_selection_t *out, char widget[32],
                   Rectangle *out_rect);
bool host_hit_test_mode(const simcore_world_t *world, Vector2 virtual_point,
                        bool include_build, host_selection_t *out,
                        char widget[32], Rectangle *out_rect);
bool host_click(simcore_world_t *world, host_layout_t layout,
                Vector2 screen_point, host_selection_t *selection,
                host_click_trace_t *trace);
bool host_click_select(simcore_world_t *world, host_layout_t layout,
                       Vector2 screen_point, host_selection_t *selection,
                       bool include_build, host_click_trace_t *trace);

#endif /* HOST_SELECTION_H */
