#ifndef HOST_VIEW_H
#define HOST_VIEW_H

#include "simcore.h"

#include <stdbool.h>
#include <stdint.h>

int64_t host_total_amount(const simcore_world_t *world, int32_t resource);
void host_draw_scene(simcore_world_t *world, int ticks_done,
                     const char *start_hash, const char *end_hash);
bool host_export_png(const char *path);

#endif /* HOST_VIEW_H */
