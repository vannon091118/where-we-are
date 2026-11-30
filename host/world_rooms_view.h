#ifndef HOST_WORLD_ROOMS_VIEW_H
#define HOST_WORLD_ROOMS_VIEW_H

#include "simcore.h"
#include "world_view.h"

/* Ab diesem Zoom liegt das Dach als solide Fernansicht über dem Grundriss. */
#define HOST_ROOF_ZOOM 0.55f

/* Böden, Wände und Türen aus Kern-Raum-Views. Keine Raumregel im Host. */
void host_world_rooms_draw(host_world_view_t *view, simcore_world_t *world);
/* Dächer als Überlagerung im weiten Blick; im nahen Blick bleibt der Grundriss. */
void host_world_rooms_draw_roofs(host_world_view_t *view,
                                 simcore_world_t *world);
uint32_t host_world_rooms_pick(const simcore_world_t *world,
                               int32_t col, int32_t row);
/* Liegt auf dem Feld ein Raum mit Dach? Nutzt die Kern-Belegung und Raum-Views. */
bool host_world_rooms_roof_at(const simcore_world_t *world,
                              int32_t col, int32_t row);

#endif /* HOST_WORLD_ROOMS_VIEW_H */
