#ifndef HOST_FONT_H
#define HOST_FONT_H

#include "raylib.h"

#include <stdbool.h>

bool host_font_init(void);
void host_font_unload(void);
void host_font_draw(const char *text, float x, float y, int size, Color color);
Vector2 host_font_measure(const char *text, int size);
bool host_font_ready(void);

#endif /* HOST_FONT_H */
