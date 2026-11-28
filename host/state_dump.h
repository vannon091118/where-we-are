#ifndef HOST_STATE_DUMP_H
#define HOST_STATE_DUMP_H

#include "selection.h"
#include "simcore.h"

#include <stdbool.h>
#include <stdint.h>

bool host_write_state_json(const char *path, const simcore_world_t *world,
                           const char *hash);
bool host_write_state_json_ex(const char *path, const simcore_world_t *world,
                              const char *hash, const char *sequence,
                              const char *const *commands,
                              uint32_t command_count,
                              const host_selection_t *selection);

#endif /* HOST_STATE_DUMP_H */
