/* Eigenständige Arbeitssuche der Personen (NPC).

   Der Kern bleibt Eigentümer der Arbeitszuweisung; diese Datei entscheidet nur,
   welche Stätte eine Person wählt. Eingaben sind der Weltzustand (Lager,
   Heimatregion, Nachbarschaft) und die Fraktionstendenz der Heimat. Alles
   ganzzahlig und in fester Reihenfolge. Ohne Autonomie wird nichts aufgerufen,
   also ändert sich kein Byte und kein Hash.

   Die Tendenz ist keine zweite Wahrheit: sie wird aus den Nachbarn der Heimat
   gelesen und nur für die Entscheidung benutzt. Der Host kann sie für
   Auswertungen ausdrücklich setzen; gespeichert wird sie nicht. */
#include "world_internal.h"
#include "world_regions.h"

/* Knappheit wiegt mindestens so viel wie die halbe Tendenz. */
#define NPC_SCARCITY_BASE 40
/* Ein Wechsel lohnt erst, wenn die neue Stätte ein Viertel besser steht. */
#define NPC_SWITCH_MARGIN 125
/* Bestand an der Stätte zählt bis zu diesem Zuschlag. */
#define NPC_SITE_CAP_BONUS 60
#define NPC_SITE_CAP_SCALE 100
/* Vorrat, den die Siedlung für ihre Ernährung vorhalten will. */
#define NPC_FOOD_DAYS 3
/* Werkstoff gilt als gedeckt, wenn dreißig Ladungen im Lager liegen. */
#define NPC_MATERIAL_DESIRED 30000
/* Ab dieser Knappheit bricht Hunger die Fraktionstendenz. */
#define NPC_FOOD_URGENT_NEED 60
#define NPC_FOOD_URGENCY 60
/* Wer schon an einer Stätte steht, macht sie für den Nächsten unattraktiver:
   sonst schickt die beste Punktzahl alle 192 Personen an denselben Baum. */
#define NPC_CROWD_PENALTY 6

static int npc_site_is_work(const simcore_site_t *site) {
    switch (site->type_id) {
    case SIMCORE_SITE_TREE:
    case SIMCORE_SITE_BUSH:
    case SIMCORE_SITE_STONE_SCATTER:
    case SIMCORE_SITE_ORE_NODE:
    case SIMCORE_SITE_COAL_NODE:
        return 1;
    default:
        return 0;
    }
}

/* Was an dieser Stätte gewonnen wird; -1 heißt: hier wird nicht gearbeitet. */
static int32_t npc_site_resource(const simcore_site_t *site) {
    switch (site->type_id) {
    case SIMCORE_SITE_TREE:
        return SIMCORE_RES_BRANCH;
    case SIMCORE_SITE_BUSH:
        return SIMCORE_RES_BERRY;
    case SIMCORE_SITE_STONE_SCATTER:
        return SIMCORE_RES_STONE;
    case SIMCORE_SITE_ORE_NODE:
        return SIMCORE_RES_IRON_ORE;
    case SIMCORE_SITE_COAL_NODE:
        return SIMCORE_RES_COAL;
    default:
        return -1;
    }
}

static int npc_site_available(const simcore_site_t *site, int32_t resource) {
    return resource >= 0
        && (site->lots[resource] > 0 || site->yield_amount[resource] > 0);
}

/* Tendenz je Volk: Krone hält Ordnung und Wehr, Hafen lebt vom Vorrat, Mark
   wächst über Holz und Land. 100 ist neutral. */
static int32_t npc_faction_bias(int32_t tendency, int32_t resource) {
    if (tendency == SIMCORE_FACTION_CROWN) {
        switch (resource) {
        case SIMCORE_RES_STONE: return 170;
        case SIMCORE_RES_IRON_ORE: return 160;
        case SIMCORE_RES_COAL: return 150;
        case SIMCORE_RES_BRANCH: return 80;
        case SIMCORE_RES_BERRY: return 55;
        default: return 100;
        }
    }
    if (tendency == SIMCORE_FACTION_HAVEN) {
        switch (resource) {
        case SIMCORE_RES_BERRY: return 180;
        case SIMCORE_RES_BRANCH: return 80;
        case SIMCORE_RES_STONE: return 45;
        case SIMCORE_RES_IRON_ORE: return 35;
        case SIMCORE_RES_COAL: return 35;
        default: return 100;
        }
    }
    if (tendency == SIMCORE_FACTION_MARCH) {
        switch (resource) {
        case SIMCORE_RES_BRANCH: return 170;
        case SIMCORE_RES_STONE: return 90;
        case SIMCORE_RES_IRON_ORE: return 65;
        case SIMCORE_RES_COAL: return 50;
        case SIMCORE_RES_BERRY: return 55;
        default: return 100;
        }
    }
    return 100;
}

static int64_t npc_store_stock(const simcore_world_t *world, int32_t resource) {
    simcore_site_t *store = settlement_store((simcore_world_t *)world);
    if (!store || resource < 0 || resource >= SIMCORE_RES_COUNT) {
        return 0;
    }
    return store->lots[resource];
}

static int64_t npc_desired_stock(const simcore_world_t *world, int32_t resource) {
    if (resource == world->food_resource) {
        int64_t needed = world->food_per_day_milli
            + (int64_t)world->claim_count * world->citizen_ration_milli;
        if (needed <= 0) {
            needed = 1;
        }
        return needed * NPC_FOOD_DAYS;
    }
    return NPC_MATERIAL_DESIRED;
}

/* 0 heißt gedeckt, 100 heißt nichts im Lager. */
static int32_t npc_need_percent(const simcore_world_t *world, int32_t resource) {
    int64_t desired = npc_desired_stock(world, resource);
    int64_t have = npc_store_stock(world, resource);
    if (have >= desired) {
        return 0;
    }
    int64_t missing = desired - have;
    int64_t percent = missing * 100 / desired;
    return percent > 100 ? 100 : (int32_t)percent;
}

/* Die Heimatregion liefert selbst: wer zwischen Wäldern sitzt, findet Holz. */
static int32_t npc_region_supply(const simcore_world_t *world, int32_t resource) {
    if (world->home_region >= SIMCORE_MAX_REGIONS) {
        return 0;
    }
    const simcore_region_t *home = &world->regions[world->home_region];
    int32_t supply = 0;
    switch (resource) {
    case SIMCORE_RES_BERRY: supply = home->food; break;
    case SIMCORE_RES_BRANCH: supply = home->wood; break;
    case SIMCORE_RES_STONE: supply = home->stone; break;
    case SIMCORE_RES_IRON_ORE:
    case SIMCORE_RES_COAL: supply = home->ore; break;
    default: supply = 0; break;
    }
    return supply / 6;
}

/* Je Stätte: Knappheit mal Tendenz plus Standortgunst und Bestand. */
static int32_t npc_site_score(const simcore_world_t *world, const simcore_site_t *site,
                              int32_t tendency, int32_t crowd) {
    int32_t resource = npc_site_resource(site);
    if (!npc_site_available(site, resource)) {
        return -1;
    }
    int32_t need = npc_need_percent(world, resource);
    int32_t weight = NPC_SCARCITY_BASE + need;
    /* Hunger schlägt Herkunft: fehlt der Vorrat, geht jeder zuerst ans Essen. */
    if (resource == world->food_resource && need >= NPC_FOOD_URGENT_NEED) {
        weight += NPC_FOOD_URGENCY;
    }
    int32_t score = weight * npc_faction_bias(tendency, resource) / 100;
    score += npc_region_supply(world, resource);
    int64_t stock = site->lots[resource] + site->yield_amount[resource];
    int64_t bonus = stock / NPC_SITE_CAP_SCALE;
    if (bonus > NPC_SITE_CAP_BONUS) {
        bonus = NPC_SITE_CAP_BONUS;
    }
    score += (int32_t)bonus - crowd * NPC_CROWD_PENALTY;
    return score < 0 ? 0 : score;
}

/* Die beste Stätte; bei Gleichstand gewinnt die kleinere Kennung, weil die
   Liste nach Id sortiert ist und nur ein streng größerer Wert tauscht. */
static int32_t npc_best_site(const simcore_world_t *world, int32_t tendency,
                             const uint16_t *crowd) {
    int32_t best = -1;
    int32_t best_score = -1;
    for (uint32_t i = 0; i < world->site_count; ++i) {
        int32_t score = npc_site_score(world, &world->sites[i], tendency, crowd[i]);
        if (score > best_score) {
            best_score = score;
            best = (int32_t)i;
        }
    }
    return best;
}

/* Tendenz der Heimat: wer die Nachbarschaft hält, prägt die Siedlung. Ohne
   Nachbarmacht bleibt die Siedlung ausgleichend (0). */
int32_t world_npc_tendency(const simcore_world_t *world) {
    if (world->npc_tendency != 0) {
        return world->npc_tendency;
    }
    if (world->home_region >= SIMCORE_MAX_REGIONS) {
        return SIMCORE_FACTION_NEUTRAL;
    }
    uint32_t weight[SIMCORE_FACTION_COUNT] = { 0 };
    const simcore_region_t *home = &world->regions[world->home_region];
    for (uint32_t i = 0; i < SIMCORE_MAX_REGIONS; ++i) {
        const simcore_region_t *other = &world->regions[i];
        if (other == home || !world_regions_adjacent(home, other)
            || !world_faction_is_civ(other->faction)) {
            continue;
        }
        weight[other->faction] += other->population;
    }
    int32_t pick = SIMCORE_FACTION_NEUTRAL;
    uint32_t most = 0;
    for (int32_t faction = SIMCORE_FACTION_CROWN; faction <= SIMCORE_FACTION_MARCH; ++faction) {
        if (weight[faction] > most) {
            most = weight[faction];
            pick = faction;
        }
    }
    return pick;
}

static int32_t npc_current_index(const simcore_world_t *world, uint32_t site_id) {
    for (uint32_t i = 0; i < world->site_count; ++i) {
        if (world->sites[i].id == site_id) {
            return (int32_t)i;
        }
    }
    return -1;
}

/* Ein Tag eigenständiger Arbeitssuche. Zuerst wer ohne Platz ist, dann wer an
   einer leeren Stätte steht; ein Wechsel braucht einen klaren Vorsprung. */
void world_npc_step_day(simcore_world_t *world) {
    int32_t tendency = world_npc_tendency(world);
    uint16_t crowd[SIMCORE_MAX_SITES] = { 0 };
    for (uint32_t i = 0; i < world->citizen_count; ++i) {
        int32_t index = npc_current_index(world, world->citizens[i].workplace);
        if (index >= 0) {
            crowd[index] = (uint16_t)(crowd[index] + 1u);
        }
    }
    for (uint32_t i = 0; i < world->citizen_count; ++i) {
        simcore_citizen_t *citizen = &world->citizens[i];
        int32_t best = npc_best_site(world, tendency, crowd);
        if (citizen->workplace == 0) {
            if (best < 0) {
                world->npc_idle += 1u;
                continue;
            }
            if (assign_workplace(world, citizen->id, world->sites[best].id) == SIMCORE_OK) {
                world->npc_decisions += 1u;
                crowd[best] = (uint16_t)(crowd[best] + 1u);
            }
            continue;
        }
        int32_t current = npc_current_index(world, citizen->workplace);
        if (current < 0 || !npc_site_is_work(&world->sites[current])) {
            if (best >= 0
                && assign_workplace(world, citizen->id, world->sites[best].id) == SIMCORE_OK) {
                world->npc_decisions += 1u;
                crowd[best] = (uint16_t)(crowd[best] + 1u);
            }
            continue;
        }
        int32_t current_score = npc_site_score(world, &world->sites[current], tendency,
                                               crowd[current]);
        if (best < 0 || best == current) {
            continue;
        }
        int32_t best_score = npc_site_score(world, &world->sites[best], tendency, crowd[best]);
        int switch_now = current_score < 0
            || (int64_t)best_score * 100 > (int64_t)current_score * NPC_SWITCH_MARGIN;
        if (switch_now
            && assign_workplace(world, citizen->id, world->sites[best].id) == SIMCORE_OK) {
            if (crowd[current] > 0) {
                crowd[current] = (uint16_t)(crowd[current] - 1u);
            }
            crowd[best] = (uint16_t)(crowd[best] + 1u);
            world->npc_decisions += 1u;
            world->npc_switches += 1u;
        }
    }
}

simcore_result_t simcore_set_npc_autonomy(simcore_world_t *world, int32_t enabled) {
    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) {
        return ready;
    }
    world->npc_autonomy = enabled ? 1 : 0;
    world->npc_decisions = 0;
    world->npc_switches = 0;
    world->npc_idle = 0;
    return SIMCORE_OK;
}

simcore_result_t simcore_set_npc_tendency(simcore_world_t *world, int32_t faction) {
    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) {
        return ready;
    }
    if (faction != SIMCORE_FACTION_NEUTRAL && !world_faction_is_civ(faction)) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    world->npc_tendency = faction;
    return SIMCORE_OK;
}

simcore_result_t simcore_get_npc(const simcore_world_t *world, simcore_npc_view_t *out_view) {
    if (!out_view) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) {
        return ready;
    }
    out_view->enabled = world->npc_autonomy ? 1 : 0;
    out_view->tendency = world->npc_tendency;
    out_view->resolved = world_npc_tendency(world);
    out_view->decisions = world->npc_decisions;
    out_view->switches = world->npc_switches;
    out_view->idle = world->npc_idle;
    out_view->unemployed = 0;
    for (uint32_t i = 0; i < world->citizen_count; ++i) {
        if (world->citizens[i].workplace == 0) {
            out_view->unemployed += 1u;
        }
    }
    return SIMCORE_OK;
}
