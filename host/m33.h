#ifndef HOST_M33_H
#define HOST_M33_H

#include "raylib.h"

#include <stdbool.h>

bool host_m33_sequence_requested(const char *argument);
int host_run_m33_sequence(RenderTexture2D target);

#endif /* HOST_M33_H */