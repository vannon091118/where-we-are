#ifndef HOST_M34_IO_H
#define HOST_M34_IO_H

#include "m33_io.h"

#include <stdbool.h>

#define M34_MAX_COMMANDS 32

bool host_m34_read_commands(const char *path, char commands[][64],
                            int *out_count);
bool host_m34_capture_shot(shot_t *shot, const char *view, int width,
                           int height, RenderTexture2D target,
                           simcore_world_t *world, const char *start_hash,
                           const host_selection_t *selection,
                           const host_click_trace_t *trace);

#endif /* HOST_M34_IO_H */