#ifndef HOST_M34_H
#define HOST_M34_H

#include "raylib.h"

#include <stdbool.h>

int host_run_m34_sequence(RenderTexture2D target);
bool host_m34_sequence_requested(const char *argument);

#endif /* HOST_M34_H */