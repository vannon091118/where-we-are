#ifndef HOST_M5_CAPTURE_H
#define HOST_M5_CAPTURE_H

#include "live_actions.h"

/* Rendert dieselbe Welt bei einer konkreten Fenstergröße und legt das
   Canvas als PNG ab. Die Kamera ist Anzeigezustand und ändert keinen Hash. */
bool host_m5_capture(host_world_view_t *view, simcore_world_t *world,
                     const host_live_actions_t *state,
                     int width, int height, float zoom,
                     float center_x, float center_y, const char *path);

/* Liest einen Pixel aus dem aktuell sichtbaren Canvas (nur für die
   Dach-Probe; keine Spielwirkung). */
bool host_m5_sample(Vector2 screen_point, Color *out_color);

#endif /* HOST_M5_CAPTURE_H */
