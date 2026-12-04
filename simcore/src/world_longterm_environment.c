/* Umweltphase: Wetter und lokale Umweltlage getrennt, damit der Trace die
   Ursache nicht zu einem Sammelposten verwischt. */
#include "world_longterm_internal.h"
#include "world_regions.h"

void world_lt_weather(simcore_world_t *world, uint32_t year) {
    uint32_t phase = world_pick(world->seed, year / LT_ERA_WINDOW, LT_SALT_CLIMATE) % 3u;
    int32_t bias = phase == 1u ? 2 : (phase == 2u ? -3 : 0);
    for (uint32_t i = 0; i < SIMCORE_MAX_REGIONS; ++i) {
        simcore_region_t *region = &world->regions[i];
        world_lt_add_resource(&region->wood,
            (int32_t)(world_pick(world->seed, year * 131u + i, LT_SALT_WEATHER) % 9u) - 4 + bias);
        world_lt_add_resource(&region->stone,
            (int32_t)(world_pick(world->seed, year * 131u + i, LT_SALT_WEATHER + 1u) % 9u) - 4 + bias);
        world_lt_add_resource(&region->ore,
            (int32_t)(world_pick(world->seed, year * 131u + i, LT_SALT_WEATHER + 2u) % 9u) - 4 + bias);
        world_lt_add_resource(&region->food,
            (int32_t)(world_pick(world->seed, year * 131u + i, LT_SALT_WEATHER + 3u) % 7u) - 3 + bias);
    }
    world_lt_aridity_transport(world);
}

void world_lt_disaster(simcore_world_t *world, uint32_t year,
                       simcore_longterm_view_t *view) {
    uint32_t phase = world_pick(world->seed, year / LT_ERA_WINDOW, LT_SALT_CLIMATE) % 3u;
    for (uint32_t i = 0; i < SIMCORE_MAX_REGIONS; ++i) {
        simcore_region_t *region = &world->regions[i];
        uint32_t roll = world_pick(world->seed, year * 17u + i, LT_SALT_DISASTER) % 1000u;
        if (roll < 15u + phase * 10u) {
            uint32_t loss = 3u + roll % 9u;
            region->population -= region->population * loss / 100u;
            world_lt_add_resource(&region->food, -4);
            view->disasters += 1u;
        }
    }
}
