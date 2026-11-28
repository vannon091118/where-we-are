#ifndef HOST_M32_H
#define HOST_M32_H

#include "raylib.h"

#include <stdbool.h>

bool host_sequence_requested(const char *argument);
int host_run_sequence(const char *sequence, RenderTexture2D target);

#endif /* HOST_M32_H */
