#ifndef WORLD_BUOYANCY_H
#define WORLD_BUOYANCY_H

struct simcore_world;

/* Auftrieb und schwimmende Objekte (M4): baut auf der Wasser-Simulation (M3)
   auf. Ein Objekt hat Masse, Volumen und Dichte; je nach Verhältnis zur
   umgebenden Flüssigkeit schwimmt, sinkt oder treibt es. Strömung bewegt
   treibende Objekte. */

uint32_t world_buoyancy_add(struct simcore_world *world, uint32_t resource,
                            int32_t x, int32_t y);
void world_buoyancy_tick(struct simcore_world *world);
const simcore_buoyancy_object_t *world_buoyancy_object(const struct simcore_world *world,
                                                       uint32_t index);

#endif /* WORLD_BUOYANCY_H */
