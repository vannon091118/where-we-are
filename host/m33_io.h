#ifndef HOST_M33_IO_H
#define HOST_M33_IO_H

#include "actions.h"
#include "selection.h"
#include "simcore.h"

#include <stdbool.h>
#include <stdint.h>

#define HOST_OUT "docs/09-planning/bilder"
#define MAX_COMMANDS 16
#define MAX_SHOTS 4
#define MAX_ACTIONS 16

typedef struct {
    int32_t workplace;
    int32_t cycles;
    int32_t progress;
    uint32_t rooms;
    int64_t branch;
    int64_t stone;
} snap_t;

typedef struct {
    char command[64];
    char widget[32];
    host_selection_t selected;
    char tool[16];
    char notice[96];
    char action_key[24];
    bool hit;
    float screen_x;
    float screen_y;
    float virtual_x;
    float virtual_y;
    Rectangle rect;
} action_rec_t;

typedef struct {
    char view[16];
    char png[180];
    char ui[180];
    char pixel_sha[65];
    int width;
    int height;
    int scale;
    int offset_x;
    int offset_y;
    char tool[16];
    char notice[96];
    host_selection_t selection;
    host_click_trace_t click;
} shot_t;

typedef struct {
    const char *command_file;
    const char *run_file;
    const char *state_file;
    char start_hash[65];
    snap_t start;
    snap_t work_before;
    snap_t work_after;
    snap_t build_before;
    snap_t build_after;
    bool has_work_before;
    bool has_work_after;
    bool has_build_before;
    bool has_build_after;
} run_t;

bool host_m33_read_commands(const char *path, char commands[][64],
                            int *out_count);
bool host_m33_capture_shot(shot_t *shot, const char *view, int width,
                           int height, RenderTexture2D target,
                           simcore_world_t *world, const run_t *run,
                           host_action_state_t *state,
                           const host_click_trace_t *trace);
bool host_m33_write_run(const run_t *run, const char *start_hash,
                        const char *current_hash, int64_t tick, int64_t day,
                        const char *const *commands, int command_count,
                        const action_rec_t *actions, int action_count,
                        const shot_t *shots, int shot_count);

#endif /* HOST_M33_IO_H */