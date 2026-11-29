/* Ressourcen-Physik und Einzel-/Gemeinsame Arbeit (M0, M1, M2).
   Alles ganzzahlig und in fester Reihenfolge, damit der Hash stabil bleibt. */
#include "world_work.h"

#include <string.h>

/* Ressourcen-Physik anmelden (M0): Masse, Volumen, abgeleitete Dichte. */
simcore_result_t define_resource(
    simcore_world_t *world,
    uint32_t resource_id,
    int64_t mass_milli,
    int64_t volume_milli)
{
    if (resource_id >= SIMCORE_RES_COUNT) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    if (mass_milli < 0 || volume_milli < 0) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    /* Dichte wird abgeleitet: kgMilli / literMilli, in Milli-Einheiten.
       Ein Volumen von 0 bedeutet: keine Dichte definiert (abgeleitet wird 0). */
    int64_t density_milli = 0;
    if (volume_milli > 0) {
        density_milli = (mass_milli * 1000000LL) / volume_milli;
    }

    simcore_resource_phys_t *phys = &world->resource_phys[resource_id];
    phys->id = resource_id;
    phys->mass_milli = mass_milli;
    phys->volume_milli = volume_milli;
    phys->density_milli = density_milli;

    if (resource_id >= world->resource_phys_count) {
        world->resource_phys_count = resource_id + 1u;
    }
    return SIMCORE_OK;
}

/* Einzelarbeit (M1): Kraft, die nötig ist, um eine Last zu bewegen.
   Kraft = masse * reibung * grund. Reibung hängt vom Boden ab, Grund
   ist die Erdbeschleunigung in Festkomma (1_000_000 = 1.0 g). */
static int64_t work_force_needed(
    const simcore_resource_phys_t *phys, int32_t terrain_type)
{
    int64_t friction = 1000000LL;      /* 1.0 auf normalem Grund */
    switch (terrain_type) {
    case SIMCORE_FIELD_GRASS:      friction =  900000LL; break; /* leichter */
    case SIMCORE_FIELD_SAND:       friction = 1200000LL; break; /* schwerer */
    case SIMCORE_FIELD_MUD:        friction = 1500000LL; break; /* noch schwerer */
    case SIMCORE_FIELD_WATER_SHALLOW:
    case SIMCORE_FIELD_WATER_DEEP: friction = 2000000LL; break; /* viel schwerer */
    case SIMCORE_FIELD_MOUNTAIN:   friction = 1800000LL; break;
    default:                       friction = 1000000LL; break;
    }
    /* Kraft = masse * reibung * grund, alles in Milli-Einheiten. */
    return (phys->mass_milli * friction * 1000000LL) / 1000000LL;
}

/* Kosten der Anstrengung: ein Teil der Kraft geht von der Ausdauer ab. */
static int64_t work_stamina_cost(int64_t force_milli) {
    return (force_milli * 200000LL) / 1000000LL; /* 20 % der Kraft */
}

/* Einzelarbeit: Bürger versucht, eine Last an einer Stätte zu bewegen.
   Modus 0=heben, 1=tragen, 2=schieben, 3=ziehen. Heben/Tragen brauchen
   die volle Kraft, Schieben/Ziehen etwas weniger wegen Hebelwirkung. */
simcore_result_t work_order(
    simcore_world_t *world, uint32_t citizen_id, uint32_t site_id,
    uint32_t mode)
{
    if (citizen_id == 0 || site_id == 0) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    simcore_citizen_t *citizen = find_citizen(world, citizen_id);
    if (!citizen) {
        return SIMCORE_ERR_CITIZEN_NOT_FOUND;
    }
    simcore_site_t *site = find_site(world, site_id);
    if (!site) {
        return SIMCORE_ERR_SITE_NOT_FOUND;
    }

    /* Die primäre Ressource der Stätte bestimmt die bewegte Last. */
    int resource = primary_resource(site);
    if (resource < 0 || site->lots[resource] <= 0) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    const simcore_resource_phys_t *phys = &world->resource_phys[resource];
    if (phys->mass_milli <= 0) {
        return SIMCORE_ERR_INVALID_ARG;
    }

    /* Terrain-Grund unter der Stätte (Default Gras). */
    int32_t terrain = SIMCORE_FIELD_GRASS;
    if (site->x >= 0 && site->x < SIMCORE_REGION_FIELD_COLS
        && site->y >= 0 && site->y < SIMCORE_REGION_FIELD_ROWS) {
        terrain = world->terrain[site->y][site->x];
    }

    int64_t force_needed = work_force_needed(phys, terrain);
    /* Heben und Tragen brauchen die volle Kraft; Schieben und Ziehen etwas weniger. */
    if (mode == 2u || mode == 3u) {
        force_needed = (force_needed * 700000LL) / 1000000LL;
    }

    /* Prüfen: Ist die Person stark genug? */
    if (citizen->strength_milli < force_needed) {
        return SIMCORE_ERR_TOO_HEAVY;
    }

    /* Prüfen: Ist die Ausdauer ausreichend? */
    int64_t cost = work_stamina_cost(force_needed);
    if (citizen->stamina_milli < cost) {
        return SIMCORE_ERR_TOO_TIRED;
    }

    /* Erfolg: Ermüdung steigt, Ausdauer sinkt, Arbeit wird gebucht. */
    citizen->stamina_milli -= (int32_t)cost;
    citizen->fatigue_milli += (int32_t)(cost / 4);
    if (citizen->fatigue_milli > 100000) {
        citizen->fatigue_milli = 100000;
    }
    if (citizen->stamina_milli < 0) {
        citizen->stamina_milli = 0;
    }

    /* Eine Ladung der Ressource wird von der Stätte ins Lager gebucht. */
    simcore_site_t *store = settlement_store(world);
    if (!store || store == site) {
        return SIMCORE_OK;
    }
    int64_t amount = site->lots[resource] < CITIZEN_WORK_YIELD
        ? site->lots[resource] : CITIZEN_WORK_YIELD;
    if (store->lots[resource] > INT64_MAX - amount) {
        return SIMCORE_ERR_OVERFLOW;
    }
    site->lots[resource] -= amount;
    store->lots[resource] += amount;
    return SIMCORE_OK;
}

/* Gemeinsame Arbeit (M2): mehrere Bürger bewegen gemeinsam eine Last.
   arg1 = erste Bürger-ID (aufeinanderfolgend), arg2 = Anzahl Bürger,
   arg3 = Stätten-ID, arg4 = Modus. Kräfte addieren sich, Ermüdung verteilt. */
simcore_result_t shared_work(
    simcore_world_t *world, uint32_t first_citizen, uint32_t count,
    uint32_t site_id, uint32_t mode)
{
    if (first_citizen == 0 || site_id == 0 || count < 1u || count > 16u) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    simcore_site_t *site = find_site(world, site_id);
    if (!site) {
        return SIMCORE_ERR_SITE_NOT_FOUND;
    }

    int resource = primary_resource(site);
    if (resource < 0 || site->lots[resource] <= 0) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    const simcore_resource_phys_t *phys = &world->resource_phys[resource];
    if (phys->mass_milli <= 0) {
        return SIMCORE_ERR_INVALID_ARG;
    }

    int32_t terrain = SIMCORE_FIELD_GRASS;
    if (site->x >= 0 && site->x < SIMCORE_REGION_FIELD_COLS
        && site->y >= 0 && site->y < SIMCORE_REGION_FIELD_ROWS) {
        terrain = world->terrain[site->y][site->x];
    }

    int64_t force_needed = work_force_needed(phys, terrain);
    if (mode == 2u || mode == 3u) {
        force_needed = (force_needed * 700000LL) / 1000000LL;
    }

    /* Sammle alle Bürger und prüfe, ob die kombinierte Kraft ausreicht. */
    simcore_citizen_t *workers[16];
    int64_t combined_strength = 0;
    int64_t combined_stamina = 0;
    for (uint32_t i = 0; i < count; ++i) {
        simcore_citizen_t *w = find_citizen(world, first_citizen + i);
        if (!w) {
            return SIMCORE_ERR_CITIZEN_NOT_FOUND;
        }
        workers[i] = w;
        combined_strength += w->strength_milli;
        combined_stamina += w->stamina_milli;
    }

    /* Die Gruppe muss gemeinsam stark genug sein. */
    if (combined_strength < force_needed) {
        return SIMCORE_ERR_TOO_HEAVY;
    }

    /* Stamina-Kosten werden auf alle Arbeiter verteilt. */
    int64_t cost = work_stamina_cost(force_needed);
    if (combined_stamina < cost) {
        return SIMCORE_ERR_TOO_TIRED;
    }

    int64_t cost_per_worker = cost / (int64_t)count;
    for (uint32_t i = 0; i < count; ++i) {
        workers[i]->stamina_milli -= (int32_t)cost_per_worker;
        workers[i]->fatigue_milli += (int32_t)(cost_per_worker / 4);
        if (workers[i]->fatigue_milli > 100000) {
            workers[i]->fatigue_milli = 100000;
        }
        if (workers[i]->stamina_milli < 0) {
            workers[i]->stamina_milli = 0;
        }
    }

    /* Eine Ladung der Ressource wird von der Stätte ins Lager gebucht. */
    simcore_site_t *store = settlement_store(world);
    if (!store || store == site) {
        return SIMCORE_OK;
    }
    int64_t amount = site->lots[resource] < CITIZEN_WORK_YIELD
        ? site->lots[resource] : CITIZEN_WORK_YIELD;
    if (store->lots[resource] > INT64_MAX - amount) {
        return SIMCORE_ERR_OVERFLOW;
    }
    site->lots[resource] -= amount;
    store->lots[resource] += amount;
    return SIMCORE_OK;
}
