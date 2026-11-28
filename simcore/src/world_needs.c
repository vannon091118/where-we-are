#include "world_internal.h"

/* Die Bedürfnisrate je Tick steht in der Konfiguration. Sie hier einmal in
   Quotient und Rest zu zerlegen erspart der Tick-Schleife die Division und dem
   Bürger die Wiederholung: derselbe Zuwachs, nur ohne Iteration. */
void world_cache_need_steps(simcore_world_t *world) {
    uint32_t ticks = (world->ticks_per_day > 0) ? (uint32_t)world->ticks_per_day : 0;
    if (ticks == 0) {
        world->hunger_steps = 0;
        world->hunger_remainder = 0;
        world->rest_steps = 0;
        world->rest_remainder = 0;
        return;
    }
    uint32_t hunger = (uint32_t)world->hunger_per_day;
    uint32_t rest = (uint32_t)world->rest_per_day;
    world->hunger_steps = hunger / ticks;
    world->hunger_remainder = hunger % ticks;
    world->rest_steps = rest / ticks;
    world->rest_remainder = rest % ticks;
}
