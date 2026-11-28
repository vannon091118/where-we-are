/* Wissen der Siedlung: Pool je Domäne, Tageswurf, Erkenntnis.

   Kein Forschungsbaum und keine persönlichen Punkte: der Pool wächst aus
   echten Arbeitstakten, der Wurf entscheidet je Tag und Kandidat. Die
   Wahrscheinlichkeit sättigt über die Formel, nicht über einen Deckel. Der
   Wurf nutzt einen eigenen, aus Seed, Tag und Kennung abgeleiteten Zahlenstrom
   — er verschiebt weder Karawanen noch Vorgeschichte. */
#include "world_internal.h"

#include <string.h>

/* content/practice.json: 2 Einheiten je Arbeitstakt, plus Können/25. Wer eine
   Domäne beherrscht, lernt dort schneller — die Arbeit selbst bleibt die Quelle. */
#define PRACTICE_UNITS_PER_TICK 2
#define PRACTICE_SKILL_DIVISOR 25
/* content/discoveries.json: Tageskappe in Tausendsteln. */
#define KNOWLEDGE_DAILY_CAP_MILLI 350

static const simcore_discovery_t *find_discovery(const simcore_world_t *world, uint32_t id) {
    for (uint32_t i = 0; i < world->discovery_count; ++i) {
        if (world->discoveries[i].id == id) {
            return &world->discoveries[i];
        }
    }
    return NULL;
}

static uint32_t discovery_index(const simcore_world_t *world, uint32_t id) {
    for (uint32_t i = 0; i < world->discovery_count; ++i) {
        if (world->discoveries[i].id == id) {
            return i;
        }
    }
    return SIMCORE_MAX_DISCOVERIES;
}

int world_discovery_known(const simcore_world_t *world, uint32_t id) {
    if (!world || id == 0) {
        return 0;
    }
    uint32_t index = discovery_index(world, id);
    return index < SIMCORE_MAX_DISCOVERIES && world->discovery_known[index] != 0;
}

void world_practice_add(simcore_world_t *world, int32_t domain, int64_t units) {
    if (!world || domain <= 0 || domain > SIMCORE_DOMAIN_COUNT || units <= 0) {
        return;
    }
    int64_t *pool = &world->practice[domain - 1];
    if (*pool > INT64_MAX - units) {
        *pool = INT64_MAX;
        return;
    }
    *pool += units;
}

int32_t world_recipe_domain(const simcore_world_t *world, uint32_t recipe_id) {
    if (!world || recipe_id == 0) {
        return 0;
    }
    for (uint32_t i = 0; i < world->recipe_count; ++i) {
        if (world->recipes[i].id == recipe_id) {
            return world->recipes[i].domain;
        }
    }
    return 0;
}

/* Domäne einer Tätigkeit: das Rezept nennt sie, sonst gilt Handsammlung
   (FORAGING), wie in practice.json. */
int32_t world_practice_domain(const simcore_world_t *world, const simcore_citizen_t *citizen) {
    if (!world || !citizen || citizen->workplace == 0) {
        return 0;
    }
    return citizen->recipe != 0
        ? world_recipe_domain(world, citizen->recipe)
        : SIMCORE_DOMAIN_FORAGING;
}

/* Ein Arbeitstakt ist die kleinste Einheit Wissen: nur wer arbeitet, mehrt den
   Pool. Das Können der Domäne erhöht die Einheiten, nicht die Quelle. */
void world_practice_tick(simcore_world_t *world, const simcore_citizen_t *citizen) {
    if (!world || !citizen) {
        return;
    }
    int32_t domain = world_practice_domain(world, citizen);
    if (domain == 0) {
        return;
    }
    int64_t units = PRACTICE_UNITS_PER_TICK + world_domain_skill(world, domain) / PRACTICE_SKILL_DIVISOR;
    world_practice_add(world, domain, units);
}

/* Eigener Strom: Seed, Tag und Kennung, gemischt und auf Tausendstel
   abgebildet. Gleiche Welt ergibt denselben Wurf, ohne den Weltzähler zu
   verbrauchen. */
static uint32_t roll_milli(uint64_t seed, int64_t day, uint32_t id) {
    uint64_t x = seed ^ ((uint64_t)day * UINT64_C(1000003)) ^ ((uint64_t)id * UINT64_C(2654435761));
    x ^= x >> 33;
    x *= UINT64_C(0xff51afd7ed558ccd);
    x ^= x >> 33;
    x *= UINT64_C(0xc4ceb9fe1a85ec53);
    x ^= x >> 33;
    return (uint32_t)(x % 1000u);
}

static int64_t probability_milli(int64_t pool, int64_t half_saturation) {
    if (pool <= 0) {
        return 0;
    }
    if (half_saturation <= 0) {
        return KNOWLEDGE_DAILY_CAP_MILLI;
    }
    int64_t probability = (pool * 1000) / (pool + half_saturation);
    if (probability > KNOWLEDGE_DAILY_CAP_MILLI) {
        probability = KNOWLEDGE_DAILY_CAP_MILLI;
    }
    return probability;
}

/* Tageswurf: einmal je Siedlung und Kandidat. Fehlt Material für das
   Experiment, bleibt der Stand und der Tag ist vertan; der Pool wird nie
   verbraucht. */
void world_step_knowledge(simcore_world_t *world) {
    if (!world || world->discovery_count == 0 || world->ticks_per_day <= 0) {
        return;
    }
    int64_t day = world->tick / world->ticks_per_day;
    simcore_site_t *store = settlement_store(world);
    for (uint32_t i = 0; i < world->discovery_count; ++i) {
        const simcore_discovery_t *item = &world->discoveries[i];
        if (world->discovery_known[i] != 0) {
            continue;
        }
        if (item->requires != 0 && !world_discovery_known(world, item->requires)) {
            continue;
        }
        if (item->domain <= 0 || item->domain > SIMCORE_DOMAIN_COUNT) {
            continue;
        }
        int64_t pool = world->practice[item->domain - 1];
        if (pool < item->threshold) {
            continue;
        }
        if (item->input >= 0 && item->input_amount > 0
            && (!store || store->lots[item->input] < item->input_amount)) {
            continue;
        }
        if (roll_milli(world->seed, day, item->id)
            >= probability_milli(pool, item->half_saturation)) {
            continue;
        }
        if (item->input >= 0 && item->input_amount > 0 && store) {
            store->lots[item->input] -= item->input_amount;
        }
        world->discovery_known[i] = 1;
        world->known_discoveries += 1;
        world->discovery_events += 1;
        world->last_discovery = item->id;
    }
}

simcore_result_t simcore_define_discovery(simcore_world_t *world,
                                          const simcore_discovery_t *discovery) {
    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) {
        return ready;
    }
    if (!discovery || discovery->id == 0 || discovery->domain <= 0
        || discovery->domain > SIMCORE_DOMAIN_COUNT
        || discovery->threshold <= 0 || discovery->half_saturation < 0
        || discovery->input < -1 || discovery->input >= SIMCORE_RES_COUNT
        || discovery->input_amount < 0) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    if (world->discovery_count >= SIMCORE_MAX_DISCOVERIES) {
        return SIMCORE_ERR_DISCOVERY_LIMIT;
    }
    if (find_discovery(world, discovery->id)) {
        return SIMCORE_ERR_DISCOVERY_EXISTS;
    }
    world->discoveries[world->discovery_count] = *discovery;
    world->discovery_count += 1;
    return SIMCORE_OK;
}

simcore_result_t simcore_get_knowledge(const simcore_world_t *world,
                                       simcore_knowledge_view_t *out_view) {
    if (!out_view) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) {
        return ready;
    }
    memset(out_view, 0, sizeof(*out_view));
    for (int32_t i = 0; i < SIMCORE_DOMAIN_COUNT; ++i) {
        out_view->pools[i] = world->practice[i];
        out_view->skill[i] = world->skill[i];
    }
    out_view->candidates = world->discovery_count;
    out_view->known = world->known_discoveries;
    out_view->events = world->discovery_events;
    out_view->last = world->last_discovery;
    return SIMCORE_OK;
}

simcore_result_t simcore_get_discovery(const simcore_world_t *world, uint32_t index,
                                       simcore_discovery_view_t *out_view) {
    if (!out_view) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) {
        return ready;
    }
    if (index >= world->discovery_count) {
        return SIMCORE_ERR_DISCOVERY_NOT_FOUND;
    }
    memset(out_view, 0, sizeof(*out_view));
    const simcore_discovery_t *item = &world->discoveries[index];
    out_view->id = item->id;
    out_view->domain = item->domain;
    out_view->pool = (item->domain > 0 && item->domain <= SIMCORE_DOMAIN_COUNT)
        ? world->practice[item->domain - 1] : 0;
    out_view->threshold = item->threshold;
    out_view->probability_milli = probability_milli(out_view->pool, item->half_saturation);
    out_view->requires = item->requires;
    out_view->known = world->discovery_known[index] != 0;
    return SIMCORE_OK;
}
