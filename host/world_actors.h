#ifndef HOST_WORLD_ACTORS_H_INCLUDED
#define HOST_WORLD_ACTORS_H_INCLUDED

#include "simcore.h"
#include "world_entities.h"
#include "world_view.h"

/* Figuren aus der Kernroute: Clip, Variante, LOD und Dach-Unterdrueckung sind
   Anzeige; die Position kommt aus dem Kern, der Host interpoliert nur. */
int world_actors_collect(host_world_view_t *view, simcore_world_t *world,
                         world_entity_t *entities, int count, int max,
                         float elapsed);

#endif /* HOST_WORLD_ACTORS_H_INCLUDED */
