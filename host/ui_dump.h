#ifndef HOST_UI_DUMP_H
#define HOST_UI_DUMP_H

#include "raylib.h"
#include "selection.h"
#include "view.h"

#include <stdbool.h>
#include <stdint.h>

#define HOST_UI_MAX_WIDGETS 192

typedef struct {
    char id[32];
    char role[16];
    Rectangle rect;
    char text[128];
    int font_size;
    bool focused;
    bool disabled;
    char reason[80];
    bool has_hit;
    Rectangle hitbox;
    Vector2 text_bounds;
    char object_kind[12];
    uint32_t object_id;
    bool selected;
} host_ui_widget_t;

void host_ui_dump_reset(void);
void host_ui_dump_add(const char *id, const char *role, Rectangle rect,
                      const char *text, int font_size, bool focused,
                      bool disabled, const char *reason, bool has_hit,
                      Rectangle hitbox);
void host_ui_dump_mark_object(const char *kind, uint32_t id, bool selected);
void host_ui_dump_set_context(const char *ui_version, const char *sequence,
                              const host_selection_t *selection,
                              const host_click_trace_t *click);
struct host_action_state;
void host_ui_dump_set_action(const struct host_action_state *state);
bool host_ui_dump_write(const char *path, int64_t tick, const char *hash,
                        host_layout_t layout);

#endif /* HOST_UI_DUMP_H */
