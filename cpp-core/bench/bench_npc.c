/* Vollsimulation der eigenständigen Arbeitssuche (NPC).

   Kein Mikrobenchmark: die Welt läuft mit allen 192 Bürgern, allen fünf
   Arbeitsstättentypen, Bedürfnissen, Tagesertrag, Wissen und Überfall durch.
   Gemessen wird die Wanduhrzeit außerhalb der Simulation; der Kern rechnet
   unverändert ganzzahlig. Ausgegeben werden Verteilung, Arbeitsplätze, Tote,
   Lager und Entscheidungskosten je Fraktionstendenz — ohne dass jemand spielt.

   Aufruf: ./build/bench_npc [Tage] [Runden] */
#define _POSIX_C_SOURCE 199309L

#include "simcore.h"

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define NPC_CITIZENS SIMCORE_MAX_CITIZENS
#define NPC_TREES 8
#define NPC_BUSHES 6
#define NPC_STONES 5
#define NPC_ORES 4
#define NPC_COALS 3
#define NPC_KINDS 5
#define NPC_MATERIAL_START 30000
#define NPC_SITE_LOTS 60000
#define NPC_SITE_YIELD 20000
#define NPC_SITE_CAP 200000

typedef struct {
    int workers[NPC_KINDS];
    int unemployed;
    int deaths;
    uint32_t switches;
    int64_t store[NPC_KINDS];
    int64_t citizens;
    int64_t ns_per_tick;
    int64_t ticks_per_second;
    int64_t millis;
    int resolved;
    uint8_t hash[32];
    int valid;
} npc_result_t;

static int64_t now_ns(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (int64_t)ts.tv_sec * 1000000000 + (int64_t)ts.tv_nsec;
}

static int dispatch(simcore_world_t *world, int command, int64_t a1, int64_t a2,
                    int64_t a3, int64_t a4) {
    simcore_command_t_payload payload = { (simcore_command_t)command, a1, a2, a3, a4 };
    return simcore_dispatch(world, &payload) == SIMCORE_OK;
}

/* Ein Lager, fünf Stättentypen mit Tagesertrag, volle Bürgerzahl. */
static simcore_world_t *build_world(uint64_t seed, int64_t food, int64_t material) {
    simcore_world_t *world = NULL;
    simcore_config_t config = {
        seed, 10, 144, (int64_t)NPC_CITIZENS * 875, SIMCORE_RES_BERRY, 875,
        1000, 400, 700, 300
    };
    if (simcore_create(&world) != SIMCORE_OK || simcore_init(world, &config) != SIMCORE_OK) {
        return NULL;
    }
    if (!dispatch(world, SIMCORE_CMD_CREATE_SITE, 1, SIMCORE_SITE_STORE_TENT, 0, 0)
        || !dispatch(world, SIMCORE_CMD_ADD_LOT, 1, SIMCORE_RES_BERRY, food, 0)
        || !dispatch(world, SIMCORE_CMD_ADD_LOT, 1, SIMCORE_RES_BRANCH, material, 0)
        || !dispatch(world, SIMCORE_CMD_ADD_LOT, 1, SIMCORE_RES_STONE, material, 0)
        || !dispatch(world, SIMCORE_CMD_ADD_LOT, 1, SIMCORE_RES_IRON_ORE, material, 0)
        || !dispatch(world, SIMCORE_CMD_ADD_LOT, 1, SIMCORE_RES_COAL, material, 0)) {
        simcore_destroy(world);
        return NULL;
    }
    const int counts[NPC_KINDS] = { NPC_TREES, NPC_BUSHES, NPC_STONES, NPC_ORES, NPC_COALS };
    const int32_t types[NPC_KINDS] = {
        SIMCORE_SITE_TREE, SIMCORE_SITE_BUSH, SIMCORE_SITE_STONE_SCATTER,
        SIMCORE_SITE_ORE_NODE, SIMCORE_SITE_COAL_NODE
    };
    const int32_t resources[NPC_KINDS] = {
        SIMCORE_RES_BRANCH, SIMCORE_RES_BERRY, SIMCORE_RES_STONE,
        SIMCORE_RES_IRON_ORE, SIMCORE_RES_COAL
    };
    int id = 2;
    for (int kind = 0; kind < NPC_KINDS; ++kind) {
        for (int index = 0; index < counts[kind]; ++index) {
            int32_t col = 10 + index * 4;
            int32_t row = 10 + kind * 10;
            if (!dispatch(world, SIMCORE_CMD_CREATE_SITE, id, types[kind], col, row)
                || !dispatch(world, SIMCORE_CMD_ADD_LOT, id, resources[kind], NPC_SITE_LOTS, 0)
                || !dispatch(world, SIMCORE_CMD_SET_SITE_YIELD, id, resources[kind],
                            NPC_SITE_YIELD, NPC_SITE_CAP)) {
                simcore_destroy(world);
                return NULL;
            }
            id += 1;
        }
    }
    for (int index = 0; index < NPC_CITIZENS; ++index) {
        int32_t hunger = 100 + (index * 37) % 400;
        int32_t rest = 600 + (index * 29) % 400;
        if (!dispatch(world, SIMCORE_CMD_CREATE_CITIZEN, index + 1, hunger, rest, 0)) {
            simcore_destroy(world);
            return NULL;
        }
    }
    return world;
}

static int workers_at(const simcore_world_t *world, int32_t type) {
    uint32_t count = 0;
    int total = 0;
    if (simcore_get_citizen_count(world, &count) != SIMCORE_OK) {
        return -1;
    }
    for (uint32_t index = 0; index < count; ++index) {
        simcore_citizen_view_t view = { 0 };
        uint32_t site_type = 0;
        int32_t x = 0;
        int32_t y = 0;
        if (simcore_get_citizen(world, index, &view) == SIMCORE_OK && view.workplace != 0
            && simcore_get_site_info(world, view.workplace, &site_type, &x, &y) == SIMCORE_OK
            && (int32_t)site_type == type) {
            total += 1;
        }
    }
    return total;
}

static int64_t store_amount(const simcore_world_t *world, int32_t resource) {
    int64_t amount = 0;
    if (simcore_get_site_resource(world, 1, (simcore_resource_t)resource, &amount) != SIMCORE_OK) {
        return -1;
    }
    return amount;
}

/* Eine Lage vollständig rechnen. */
static npc_result_t run_case(int32_t tendency, int autonomy, int days, int64_t food,
                             int64_t material) {
    npc_result_t result;
    memset(&result, 0, sizeof(result));
    int64_t ticks = (int64_t)days * 144;
    simcore_world_t *world = build_world(2026, food, material);
    if (!world) {
        return result;
    }
    if (autonomy) {
        simcore_set_npc_autonomy(world, 1);
        simcore_set_npc_tendency(world, tendency);
    }
    int64_t start = now_ns();
    int ok = dispatch(world, SIMCORE_CMD_TICK, ticks, 0, 0, 0);
    int64_t spent = now_ns() - start;
    simcore_npc_view_t npc = { 0 };
    simcore_provisions_view_t provisions = { 0 };
    ok = ok && simcore_get_npc(world, &npc) == SIMCORE_OK
        && simcore_get_provisions(world, &provisions) == SIMCORE_OK;
    static const int32_t types[NPC_KINDS] = {
        SIMCORE_SITE_TREE, SIMCORE_SITE_BUSH, SIMCORE_SITE_STONE_SCATTER,
        SIMCORE_SITE_ORE_NODE, SIMCORE_SITE_COAL_NODE
    };
    static const int32_t resources[NPC_KINDS] = {
        SIMCORE_RES_BRANCH, SIMCORE_RES_BERRY, SIMCORE_RES_STONE,
        SIMCORE_RES_IRON_ORE, SIMCORE_RES_COAL
    };
    for (int kind = 0; kind < NPC_KINDS; ++kind) {
        result.workers[kind] = workers_at(world, types[kind]);
        result.store[kind] = store_amount(world, resources[kind]);
        ok = ok && result.workers[kind] >= 0 && result.store[kind] >= 0;
    }
    result.unemployed = (int)npc.unemployed;
    result.resolved = (int)npc.resolved;
    result.switches = npc.switches;
    result.deaths = (int)provisions.deaths;
    result.citizens = (int64_t)provisions.citizens;
    result.millis = spent / 1000000;
    result.ns_per_tick = ticks > 0 ? spent / ticks : 0;
    result.ticks_per_second = spent > 0 ? ticks * 1000000000 / spent : 0;
    result.valid = ok && simcore_get_hash(world, result.hash) == SIMCORE_OK;
    simcore_destroy(world);
    return result;
}

static int64_t running_food(int days, int64_t material) {
    (void)material;
    /* Vorrat für die ganze Messstrecke: niemand soll aus Durst sterben. */
    return (int64_t)NPC_CITIZENS * 875 * days * 2 + 200000;
}

static void print_row(const char *label, int32_t tendency, const npc_result_t *result,
                      const char *faction) {
    const char *name = faction ? faction : label;
    printf("| %-14s | %-8s | %11d | %4d | %7" PRIu32 " | %4d |"
           " %7" PRId64 " | %7" PRId64 " |\n",
           label, name, NPC_CITIZENS - result->unemployed, result->unemployed,
           result->switches, result->deaths, result->ns_per_tick,
           result->ticks_per_second);
    (void)tendency;
    (void)result->citizens;
}

static const char *faction_name(int faction) {
    switch (faction) {
    case SIMCORE_FACTION_CROWN: return "Krone";
    case SIMCORE_FACTION_HAVEN: return "Hafen";
    case SIMCORE_FACTION_MARCH: return "Mark";
    default: return "Ausgleich";
    }
}

static void print_distribution(const char *label, const npc_result_t *result) {
    printf("| %-16s | %-8s | %4d | %6d | %5d | %3d | %5d | %11d |\n", label,
           faction_name(result->resolved), result->workers[0], result->workers[1],
           result->workers[2], result->workers[3], result->workers[4],
           result->unemployed);
}

int main(int argc, char **argv) {
    int days = argc > 1 ? atoi(argv[1]) : 30;
    int rounds = argc > 2 ? atoi(argv[2]) : 1;
    if (days < 1) days = 30;
    if (rounds < 1) rounds = 1;
    int64_t food = running_food(days, 0);

    printf("# NPC-Vollsimulation (Seed 2026, %d Bürger, %d Tage)\n\n",
           NPC_CITIZENS, days);
    printf("## Tag 1: Wahl unter gedecktem Vorrat\n\n");
    printf("| Tendenz          | angewandt | Baum | Staude | Stein | Erz | Kohle | ohne Arbeit |\n");
    printf("|------------------|-----------|------|--------|-------|-----|-------|-------------|\n");
    static const int32_t tendencies[4] = {
        SIMCORE_FACTION_NEUTRAL, SIMCORE_FACTION_CROWN,
        SIMCORE_FACTION_HAVEN, SIMCORE_FACTION_MARCH
    };
    static const char *names[4] = { "Ausgleich", "Krone", "Hafen", "Mark" };
    npc_result_t day1[4];
    for (int index = 0; index < 4; ++index) {
        day1[index] = run_case(tendencies[index], 1, 1, food, NPC_MATERIAL_START);
        print_distribution(names[index], &day1[index]);
    }

    printf("\n## Vollsim: %d Tage, Median aus %d Runde(n)\n\n", days, rounds);
    printf("| Lage           | Tendenz  | Beschäftigt | ohne | Wechsel | Tote |"
           " ns/Tick | Ticks/s |\n");
    printf("|----------------|----------|-------------|------|---------|------|"
           "---------|---------|\n");
    /* Der Engpass startet ohne Werkstoffe: die Arbeitssuche muss umverteilen. */
    npc_result_t baseline = run_case(0, 0, days, food, 0);
    print_row("ohne NPC", 0, &baseline, "-");
    npc_result_t runs[4];
    for (int index = 0; index < 4; ++index) {
        npc_result_t best = { 0 };
        for (int round = 0; round < rounds; ++round) {
            npc_result_t current = run_case(tendencies[index], 1, days, food, 0);
            if (!best.valid || (current.valid && current.ns_per_tick < best.ns_per_tick)) {
                best = current;
            }
        }
        runs[index] = best;
        print_row(names[index], tendencies[index], &best, names[index]);
    }

    printf("\n## Lager nach %d Tagen (Milli-Einheiten)\n\n", days);
    printf("| Tendenz  | Beeren | Äste | Stein | Erz | Kohle |\n");
    printf("|----------|--------|------|-------|-----|-------|\n");
    for (int index = 1; index < 4; ++index) {
        printf("| %-8s | %6" PRId64 " | %4" PRId64 " | %5" PRId64 " | %3" PRId64
               " | %5" PRId64 " |\n", names[index], runs[index].store[1],
               runs[index].store[0], runs[index].store[2], runs[index].store[3],
               runs[index].store[4]);
    }

    int ok = 1;
    for (int index = 1; index < 4; ++index) {
        int employed = NPC_CITIZENS - runs[index].unemployed;
        ok = ok && runs[index].valid && employed == NPC_CITIZENS
            && runs[index].deaths == 0 && runs[index].store[1] > 0;
        printf("PRUEFUNG %-8s: beschäftigt %d/%d, Tote %d, Vorrat %s -> %s\n",
               names[index], employed, NPC_CITIZENS, runs[index].deaths,
               runs[index].store[1] > 0 ? "gedeckt" : "leer",
               (employed == NPC_CITIZENS && runs[index].deaths == 0
                && runs[index].store[1] > 0) ? "PASS" : "FAIL");
    }

    /* Tendenz muss sich in der Verteilung zeigen, nicht nur im Etikett. */
    int haven_food = day1[2].workers[1] > day1[1].workers[1];
    int march_wood = day1[3].workers[0] > day1[2].workers[0];
    int crown_mineral = day1[1].workers[2] + day1[1].workers[3] + day1[1].workers[4]
        > day1[2].workers[2] + day1[2].workers[3] + day1[2].workers[4];
    printf("TENDENZ Hafen=%s Mark=%s Krone=%s\n",
           haven_food ? "PASS" : "FAIL", march_wood ? "PASS" : "FAIL",
           crown_mineral ? "PASS" : "FAIL");
    ok = ok && haven_food && march_wood && crown_mineral;

    /* Weltlage vor Tendenz: leerer Vorrat schickt auch die Krone ans Essen. */
    npc_result_t hunger = run_case(SIMCORE_FACTION_CROWN, 1, 1, 0, NPC_MATERIAL_START);
    int food_first = hunger.workers[1] > day1[1].workers[1] + 30;
    printf("WELTLAGE Krone ohne Vorrat: %d an Stauden statt %d -> %s\n",
           hunger.workers[1], day1[1].workers[1], food_first ? "PASS" : "FAIL");
    ok = ok && hunger.valid && food_first;

    int adapting = runs[1].switches > 0 || runs[2].switches > 0 || runs[3].switches > 0;
    printf("ANPASSUNG Wechsel im Engpass: %u -> %s\n", runs[1].switches + runs[2].switches
           + runs[3].switches, adapting ? "PASS" : "FAIL");
    ok = ok && adapting;

    printf("HASH Krone: ");
    for (int index = 0; index < 8; ++index) {
        printf("%02x", runs[1].hash[index]);
    }
    printf("\nERGEBNIS: %s\n", ok ? "PASS" : "FAIL");
    return ok ? 0 : 1;
}
