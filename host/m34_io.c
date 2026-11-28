/* M3.4: Sequenzdatei und PNG/UI-Aufnahme. Keine Simcore-Regel. */
#include "m34_io.h"
#include "session.h"
#include "ui_dump.h"

#include <stdio.h>
#include <string.h>

bool host_m34_read_commands(const char *path, char commands[][64],
                            int *out_count) {
    FILE *f = fopen(path, "rb");
    if (!f) {
        fprintf(stderr, "BLOCK: Sequenzdatei %s\n", path);
        return false;
    }
    char line[128];
    int count = 0;
    while (fgets(line, sizeof(line), f)) {
        size_t len = strlen(line);
        while (len && (line[len - 1] == '\n' || line[len - 1] == '\r'))
            line[--len] = 0;
        if (!line[0] || line[0] == '#') continue;
        if (count >= M34_MAX_COMMANDS) {
            fprintf(stderr, "BLOCK: zu viele M3.4-Commands\n");
            fclose(f);
            return false;
        }
        snprintf(commands[count], 64, "%s", line);
        count++;
    }
    fclose(f);
    if (count <= 0) return false;
    *out_count = count;
    return true;
}

static const char *phase_for(const char *view) {
    if (strcmp(view, "mahlzeit") == 0) return "mahlzeit";
    if (strcmp(view, "wissen") == 0) return "wissen";
    return "bedarf";
}

bool host_m34_capture_shot(shot_t *shot, const char *view, int width,
                           int height, RenderTexture2D target,
                           simcore_world_t *world, const char *start_hash,
                           const host_selection_t *selection,
                           const host_click_trace_t *trace) {
    host_layout_t layout = host_layout_for(width, height);
    shot->width = width;
    shot->height = height;
    shot->scale = layout.scale;
    shot->offset_x = layout.x;
    shot->offset_y = layout.y;
    snprintf(shot->view, sizeof(shot->view), "%s", view);
    snprintf(shot->png, sizeof(shot->png),
             HOST_OUT "/raylib-m3.4-s4-%s-%dx%d.png", view, width, height);
    snprintf(shot->ui, sizeof(shot->ui),
             HOST_OUT "/raylib-m3.4-s4-%s-%dx%d-ui.json", view, width, height);
    char current[65];
    if (!host_hash_now(world, current)) return false;
    int64_t tick = 0;
    simcore_get_tick(world, &tick);
    if (selection) shot->selection = *selection;
    snprintf(shot->tool, sizeof(shot->tool), "m34");
    snprintf(shot->notice, sizeof(shot->notice), "%s", phase_for(view));
    if (trace) shot->click = *trace;
    if (!host_capture_mode(target, world, (int)tick, selection, start_hash,
                           current, phase_for(view), layout, trace, "S4",
                           shot->png, shot->pixel_sha, NULL, HOST_UI_M3_4)) {
        fprintf(stderr, "BLOCK: PNG %s\n", shot->png);
        return false;
    }
    return host_ui_dump_write(shot->ui, tick, current, layout);
}