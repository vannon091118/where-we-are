#ifndef HOST_WORLD_PROJECTION_H_INCLUDED
#define HOST_WORLD_PROJECTION_H_INCLUDED

#include "world_view.h"

#include <stdio.h>

/* D-81: Die Karte wird als Oval gezeichnet: je Feldzeile ein Streifen, dessen
   Breite mit dem Breitengrad abnimmt. Ueber den Rand hinaus werden Kopien
   gezeichnet, damit der Umlauf ohne Kante laeuft. */
void host_world_projection_draw(host_world_view_t *view);
void host_world_projection_write_json(FILE *out, float click_world_y);

#endif /* HOST_WORLD_PROJECTION_H_INCLUDED */
