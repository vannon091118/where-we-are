#ifndef HOST_HUD_H_INCLUDED
#define HOST_HUD_H_INCLUDED

#include "raylib.h"
#include "simcore.h"
#include "view.h"

#include <stdbool.h>
#include <stdint.h>

/* Zeichnet nach host_present im Bildschirmraum. Die Welt bleibt im
   480x270-Puffer; eine HUD-Einheit ist layout.scale Bildschirmpixel. */
void host_hud_draw(const simcore_world_t *world, uint32_t selected_site,
                   float zoom, host_layout_t layout);

#endif /* HOST_HUD_H_INCLUDED */
