/* Können der Siedlung: was durch Arbeit an einem Ort gelernt wurde.

   Kein Punkt je Person und kein Kauf: je abgeschlossenem Arbeitszyklus wächst
   das Können der Domäne um eins, bis zur Kappe. Können und Wissenspool tragen
   zusammen die effektive Fähigkeit; nur erkannte Verfahren ziehen daraus
   Nutzen. Die Zahlen stehen in content/practice.json. */
#include "world_internal.h"

#include <string.h>

/* content/practice.json: Kappe, Teilung des Pools und dessen Deckel. */
#define SKILL_CAP 100
/* content/practice.json: so viele abgeschlossene Zyklen ergeben einen Punkt. */
#define SKILL_CYCLES_PER_POINT 24
#define ABILITY_POOL_DIVISOR 2000
#define ABILITY_POOL_CAP 25

int32_t world_domain_skill(const simcore_world_t *world, int32_t domain) {
    if (!world || domain <= 0 || domain > SIMCORE_DOMAIN_COUNT) {
        return 0;
    }
    return world->skill[domain - 1];
}

/* Effektive Fähigkeit: Können trägt voll, der Pool bis zur Kappe. Wer viel
   Wissen in einer Domäne gesammelt hat, arbeitet dort besser — auch ohne dass
   jeder einzelne Takt gezählt wurde. */
int32_t world_domain_ability(const simcore_world_t *world, int32_t domain) {
    if (!world || domain <= 0 || domain > SIMCORE_DOMAIN_COUNT) {
        return 0;
    }
    int64_t from_pool = world->practice[domain - 1] / ABILITY_POOL_DIVISOR;
    if (from_pool > ABILITY_POOL_CAP) {
        from_pool = ABILITY_POOL_CAP;
    }
    return world->skill[domain - 1] + (int32_t)from_pool;
}

void world_skill_grow(simcore_world_t *world, int32_t domain) {
    if (!world || domain <= 0 || domain > SIMCORE_DOMAIN_COUNT) {
        return;
    }
    uint8_t *skill = &world->skill[domain - 1];
    uint16_t *work = &world->skill_work[domain - 1];
    *work = (uint16_t)(*work + 1u);
    if (*work < SKILL_CYCLES_PER_POINT) {
        return;
    }
    *work = (uint16_t)(*work - SKILL_CYCLES_PER_POINT);
    if (*skill < SKILL_CAP) {
        *skill = (uint8_t)(*skill + 1);
    }
}

/* CRAFTABLE-Gate: ein Rezept ohne Voraussetzung ist immer frei; eines mit
   Voraussetzung erst, wenn die Siedlung die Erkenntnis hat. */
int world_recipe_unlocked(const simcore_world_t *world, const simcore_recipe_t *recipe) {
    if (!world || !recipe) {
        return 0;
    }
    if (recipe->requires_discovery == 0) {
        return 1;
    }
    return world_discovery_known(world, recipe->requires_discovery);
}

simcore_result_t simcore_get_recipe(const simcore_world_t *world, uint32_t recipe_id,
                                    simcore_recipe_view_t *out_view) {
    if (!out_view) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) {
        return ready;
    }
    for (uint32_t i = 0; i < world->recipe_count; ++i) {
        const simcore_recipe_t *recipe = &world->recipes[i];
        if (recipe->id != recipe_id) {
            continue;
        }
        memset(out_view, 0, sizeof(*out_view));
        out_view->id = recipe->id;
        out_view->domain = recipe->domain;
        out_view->skill = world_domain_skill(world, recipe->domain);
        out_view->ability = world_domain_ability(world, recipe->domain);
        out_view->unlocked = world_recipe_unlocked(world, recipe) ? 1 : 0;
        out_view->requires = recipe->requires_discovery;
        return SIMCORE_OK;
    }
    return SIMCORE_ERR_RECIPE_NOT_FOUND;
}

simcore_result_t simcore_get_recipe_count(const simcore_world_t *world, uint32_t *out_count) {
    if (!out_count) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) {
        return ready;
    }
    *out_count = world->recipe_count;
    return SIMCORE_OK;
}

simcore_result_t simcore_get_recipe_id(const simcore_world_t *world, uint32_t index,
                                       uint32_t *out_id) {
    if (!out_id) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) {
        return ready;
    }
    if (index >= world->recipe_count) {
        return SIMCORE_ERR_RECIPE_NOT_FOUND;
    }
    *out_id = world->recipes[index].id;
    return SIMCORE_OK;
}
