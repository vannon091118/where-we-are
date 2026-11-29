/* Auftrieb und schwimmende Objekte (M4): baut auf der Wasser-Simulation (M3)
   auf. Ein Objekt hat Masse, Volumen und Dichte; je nach Verhältnis zur
   umgebenden Flüssigkeit schwimmt, sinkt oder treibt es. Strömung bewegt
   treibende Objekte. Alles ganzzahlig und deterministisch. */
#include "world_internal.h"

#include <string.h>

#define BUOYANCY_MAX_OBJECTS 16u

static int64_t resource_density(const simcore_world_t *world, uint32_t resource) {
    simcore_resource_phys_t phys;
    if (simcore_get_resource_phys(world, (simcore_resource_t)resource, &phys) != SIMCORE_OK) {
        return 0;
    }
    return phys.density_milli;
}

static int32_t water_level_at(const simcore_world_t *world, int32_t x, int32_t y) {
    if (x < 0 || y < 0 || x >= SIMCORE_REGION_FIELD_COLS
        || y >= SIMCORE_REGION_FIELD_ROWS) {
        return 0;
    }
    return world->water.current[y][x].level_milli;
}

/* Strömungsrichtung einer Zelle aus dem Gelände ableiten: bergab zum
   tiefsten Nachbarn. Liefert (dx, dy) in {-1, 0, 1}. */
static void flow_direction(const simcore_world_t *world, int32_t x, int32_t y,
                           int32_t *out_dx, int32_t *out_dy) {
    int32_t best_dx = 0;
    int32_t best_dy = 0;
    int32_t best_h = water_level_at(world, x, y);
    static const int32_t DX[4] = {0, 1, 0, -1};
    static const int32_t DY[4] = {-1, 0, 1, 0};
    for (int dir = 0; dir < 4; ++dir) {
        int32_t nx = x + DX[dir];
        int32_t ny = y + DY[dir];
        if (nx < 0 || ny < 0 || nx >= SIMCORE_REGION_FIELD_COLS
            || ny >= SIMCORE_REGION_FIELD_ROWS) {
            continue;
        }
        int32_t h = water_level_at(world, nx, ny);
        if (h < best_h) {
            best_h = h;
            best_dx = DX[dir];
            best_dy = DY[dir];
        }
    }
    *out_dx = best_dx;
    *out_dy = best_dy;
}

/* Ein Objekt an einer Position auf dem Wasser erzeugen. Die Dichte wird aus
   der Ressourcen-Physik abgeleitet. Gibt die Objekt-ID zurück oder 0 bei
   Fehler (Limit, unbekannt, keine Physik). */
uint32_t world_buoyancy_add(simcore_world_t *world, uint32_t resource,
                            int32_t x, int32_t y)
{
    if (x < 0 || y < 0 || x >= SIMCORE_REGION_FIELD_COLS
        || y >= SIMCORE_REGION_FIELD_ROWS) {
        return 0u;
    }
    if (world->buoyancy.count >= BUOYANCY_MAX_OBJECTS) {
        return 0u;
    }
    /* Dichte muss bekannt sein. */
    if (resource_density(world, resource) <= 0) {
        return 0u;
    }
    simcore_buoyancy_object_t *obj = &world->buoyancy.objects[world->buoyancy.count];
    memset(obj, 0, sizeof(*obj));
    obj->id = world->buoyancy.count + 1u;
    obj->resource = resource;
    obj->x = x;
    obj->y = y;
    obj->submerged_milli = 0;
    obj->state = BUOYANCY_FLOATING;
    obj->ticks_alive = 0;
    world->buoyancy.count += 1u;
    return obj->id;
}

void world_buoyancy_tick(simcore_world_t *world) {
    for (uint32_t i = 0; i < world->buoyancy.count; ++i) {
        simcore_buoyancy_object_t *obj = &world->buoyancy.objects[i];
        obj->ticks_alive += 1u;

        int64_t density = resource_density(world, obj->resource);
        if (density <= 0) continue;

        int32_t level = water_level_at(world, obj->x, obj->y);

        /* Wenn kein Wasser da ist, sinkt das Objekt auf den Grund. */
        if (level <= 0) {
            obj->state = 0u; /* BUOYANCY_SINKING */
            obj->vx = 0;
            obj->vy = 0;
            continue;
        }

        /* Auftrieb: Dichte des Objekts vs. Dichte des Wassers (1000 = 1.0 g/ml).
           Bei gleicher oder niedrigerer Dichte schwimmt das Objekt. */
        if (density <= 1000000LL) {
            obj->state = 1u; /* BUOYANCY_FLOATING */
            /* Verdrängtes Volumen = Masse / Wasserdichte, begrenzt durch
               das verfügbare Wasser. */
            simcore_resource_phys_t phys;
            if (simcore_get_resource_phys(world, (simcore_resource_t)obj->resource,
                                          &phys) == SIMCORE_OK) {
                int64_t displaced = (phys.mass_milli * 1000000LL) / 1000000LL;
                obj->submerged_milli = (int32_t)displaced;
                if (obj->submerged_milli > level) {
                    obj->submerged_milli = level;
                }
            }
        } else {
            obj->state = 0u; /* BUOYANCY_SINKING */
            obj->submerged_milli = 0;
        }

        /* Strömung bewegt treibende Objekte leicht bergab. */
        if (obj->state == 1u || obj->state == 2u) {
            int32_t dx, dy;
            flow_direction(world, obj->x, obj->y, &dx, &dy);
            if (dx != 0 || dy != 0) {
                obj->vx = dx * 10000; /* langsames Treiben */
                obj->vy = dy * 10000;
                obj->x += dx;
                obj->y += dy;
                if (obj->x < 0) obj->x = 0;
                if (obj->x >= SIMCORE_REGION_FIELD_COLS) obj->x = SIMCORE_REGION_FIELD_COLS - 1;
                if (obj->y < 0) obj->y = 0;
                if (obj->y >= SIMCORE_REGION_FIELD_ROWS) obj->y = SIMCORE_REGION_FIELD_ROWS - 1;
                obj->state = 2u; /* BUOYANCY_DRIFTING */
            } else {
                obj->vx = 0;
                obj->vy = 0;
            }
        }
    }
}

const simcore_buoyancy_object_t *world_buoyancy_object(const simcore_world_t *world,
                                                       uint32_t index)
{
    if (index >= world->buoyancy.count) {
        return NULL;
    }
    return &world->buoyancy.objects[index];
}
