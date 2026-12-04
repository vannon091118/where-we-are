/* Weltgeschichte vor dem Spielstart.

   Vorbild ist die Weltgenerierung von Dwarf Fortress: Zuerst entsteht das
   Gelände, dann werden Zivilisationen gesetzt, und danach laufen Jahre, in
   denen Stätten wachsen, Kriege geführt werden und Reiche zerfallen. Was der
   Spieler vorfindet, ist das Ergebnis dieser Jahre, keine ausgewürfelte
   Startaufstellung.

   Alles ist reine Rechnung aus dem Seed: kein Zufallsstrom, keine wachsende
   Zahl im Speicher. Ein Neuladen erzeugt dieselbe Geschichte. */
#include "world_internal.h"
#include "world_regions.h"

/* Wie gut eine Region eine Bevölkerung trägt. */
int32_t world_terrain_capacity(const simcore_region_t *region) {
    static const int32_t bonus[SIMCORE_TERRAIN_COUNT] = { 90, 60, 40, -30, 50, 30 };
    int32_t terrain = region->terrain;
    if (terrain < 0 || terrain >= SIMCORE_TERRAIN_COUNT) {
        terrain = SIMCORE_TERRAIN_PLAIN;
    }
    /* Trockenheit nimmt ein Achtel ihres Werts an Tragfaehigkeit, hoechstens
       120; mehr waere kein Wuestenrand, sondern Ausloeschung. */
    int32_t dryness = region->aridity / 8;
    if (dryness > 120) {
        dryness = 120;
    }
    if (dryness < 0) {
        dryness = 0;
    }
    int32_t capacity = 90 + region->food * 2 + bonus[terrain] - dryness;
    return capacity < 10 ? 10 : capacity;
}

int world_faction_is_civ(int32_t faction) {
    return faction >= SIMCORE_FACTION_CROWN && faction <= SIMCORE_FACTION_MARCH;
}

void world_history_push(simcore_world_t *world, int32_t year, int32_t kind, int32_t region, int32_t faction) {
    uint32_t limit = SIMCORE_HISTORY_SLOTS;
    if (world->history_count < limit) {
        world->history_count += 1u;
    }
    for (uint32_t i = world->history_count - 1u; i > 0u; --i) {
        world->history[i] = world->history[i - 1u];
    }
    world->history[0].year = year;
    world->history[0].kind = kind;
    world->history[0].region = region;
    world->history[0].faction = faction;
}

/* Die Jahre der Vorgeschichte zaehlen rueckwaerts von Jahr 0: das letzte Jahr
   vor dem Spielstart ist -1. Sonst traegen Vorgeschichte und gespielter
   Jahreslauf dieselben Zahlen, und die Chronik waere nicht eindeutig. */
static int32_t prehistory_year(uint32_t year) {
    return (int32_t)year - (SIMCORE_HISTORY_YEARS + 1);
}

int world_regions_adjacent(const simcore_region_t *a, const simcore_region_t *b) {
    return (a->col == b->col && (a->row - b->row == 1 || b->row - a->row == 1))
        || (a->row == b->row && (a->col - b->col == 1 || b->col - a->col == 1));
}

int32_t world_region_wealth(const simcore_region_t *region) {
    return region->food * 2 + region->wood + region->stone + region->ore;
}

uint32_t world_civ_region_count(const simcore_world_t *world, int32_t faction) {
    uint32_t count = 0;
    for (uint32_t i = 0; i < SIMCORE_MAX_REGIONS; ++i) {
        if (world->regions[i].faction == faction) {
            count += 1u;
        }
    }
    return count;
}

/* Drei Völker suchen sich ihren Kern: ertragreich und mit Abstand zueinander,
   damit die Karte nicht in einer Ecke zusammenklebt. */
static void place_civilizations(simcore_world_t *world) {
    static const int32_t civs[3] = { SIMCORE_FACTION_CROWN, SIMCORE_FACTION_HAVEN, SIMCORE_FACTION_MARCH };
    uint32_t taken[SIMCORE_MAX_REGIONS];
    uint32_t taken_count = 0;

    for (uint32_t c = 0; c < 3u; ++c) {
        int32_t best = -1;
        int32_t best_score = -1;
        for (uint32_t i = 0; i < SIMCORE_MAX_REGIONS; ++i) {
            const simcore_region_t *region = &world->regions[i];
            if (region->terrain == SIMCORE_TERRAIN_MOUNTAIN) {
                continue;
            }
            int far = 1;
            for (uint32_t t = 0; t < taken_count; ++t) {
                const simcore_region_t *other = &world->regions[taken[t]];
                int32_t dx = region->col > other->col ? region->col - other->col : other->col - region->col;
                int32_t dy = region->row > other->row ? region->row - other->row : other->row - region->row;
                if (dx + dy < 2) {
                    far = 0;
                    break;
                }
            }
            if (!far) {
                continue;
            }
            int32_t score = world_region_wealth(region) + (int32_t)(world_pick(world->seed, i, 60u + c) % 40u);
            if (score > best_score) {
                best_score = score;
                best = (int32_t)i;
            }
        }
        if (best < 0) {
            /* Kein Platz mit Abstand: die beste freie Region genügt. */
            for (uint32_t i = 0; i < SIMCORE_MAX_REGIONS; ++i) {
                int free_region = 1;
                for (uint32_t t = 0; t < taken_count; ++t) {
                    if (taken[t] == i) {
                        free_region = 0;
                    }
                }
                int32_t score = world_region_wealth(&world->regions[i]);
                if (free_region && score > best_score) {
                    best_score = score;
                    best = (int32_t)i;
                }
            }
        }
        if (best < 0) {
            continue;
        }
        taken[taken_count++] = (uint32_t)best;
        simcore_region_t *region = &world->regions[best];
        region->faction = civs[c];
        region->population = 70u + world_pick(world->seed, (uint32_t)best, 70u + c) % 50u;
        region->sites = 1u;
    }
}

/* Ein Jahr: Wachstum, Städte, Kriege, Hungersnöte. */
static void run_year(simcore_world_t *world, uint32_t year) {
    for (uint32_t i = 0; i < SIMCORE_MAX_REGIONS; ++i) {
        simcore_region_t *region = &world->regions[i];
        if (!world_faction_is_civ(region->faction)) {
            continue;
        }
        int32_t capacity = world_terrain_capacity(region);
        uint32_t growth = 3u + world_pick(world->seed, i * 97u + year, 80u) % 5u;
        if (region->population < (uint32_t)capacity) {
            region->population += region->population * growth / 100u + 1u;
            if (region->population > (uint32_t)capacity) {
                region->population = (uint32_t)capacity;
            }
        } else {
            /* Über der Tragfähigkeit: das Land trägt die Leute nicht mehr. */
            region->population -= region->population * 6u / 100u;
        }

        /* Siedlungen wachsen mit der Bevölkerung: Weiler, Stadt, Festung. */
        uint32_t sites = 1u + region->population / 90u;
        if (sites > SIMCORE_REGION_MAX_SITES) {
            sites = SIMCORE_REGION_MAX_SITES;
        }
        if (sites > region->sites) {
            region->sites = sites;
            if (sites == 2u || sites == SIMCORE_REGION_MAX_SITES) {
                world_history_push(world, prehistory_year(year), SIMCORE_HISTORY_FOUNDING,
                    (int32_t)region->id, region->faction);
            }
        }

        /* Friedliche Landnahme: Ein Volk, das an seine Tragfähigkeit stößt,
           gründet im freien Nachbarland eine Tochtersiedlung. Ohne diesen
           Schritt bliebe die Karte bei drei Startpunkten stehen. */
        if (region->population * 10u >= (uint32_t)capacity * 8u) {
            for (uint32_t j = 0; j < SIMCORE_MAX_REGIONS; ++j) {
                simcore_region_t *free_land = &world->regions[j];
                if (free_land->faction != SIMCORE_FACTION_NEUTRAL
                    || !world_regions_adjacent(region, free_land)) {
                    continue;
                }
                if (world_pick(world->seed, i * 53u + j * 7u + year, 100u) % 100u >= 22u) {
                    continue;
                }
                free_land->faction = region->faction;
                free_land->population = 50u + world_pick(world->seed, j + year, 101u) % 40u;
                free_land->sites = 1u;
                world_history_push(world, prehistory_year(year), SIMCORE_HISTORY_FOUNDING,
                    (int32_t)free_land->id, region->faction);
                break;
            }
        }

        /* Zusammenbruch: zu wenige Menschen tragen keine Herrschaft mehr. */
        if (region->population < 40u) {
            region->faction = SIMCORE_FACTION_NEUTRAL;
            region->sites = region->sites > 1u ? region->sites - 1u : 1u;
            world_history_push(world, prehistory_year(year), SIMCORE_HISTORY_COLLAPSE,
                (int32_t)region->id, SIMCORE_FACTION_NEUTRAL);
        }
    }

    /* Kriege an den Grenzen zweier Völker. */
    for (uint32_t i = 0; i < SIMCORE_MAX_REGIONS; ++i) {
        simcore_region_t *attacker = &world->regions[i];
        if (!world_faction_is_civ(attacker->faction)) {
            continue;
        }
        for (uint32_t j = 0; j < SIMCORE_MAX_REGIONS; ++j) {
            if (i == j) {
                continue;
            }
            simcore_region_t *defender = &world->regions[j];
            if (!world_faction_is_civ(defender->faction) || defender->faction == attacker->faction) {
                continue;
            }
            if (!world_regions_adjacent(attacker, defender)) {
                continue;
            }
            if (world_pick(world->seed, i * 131u + j * 17u + year, 90u) % 100u >= 9u) {
                continue;
            }
            uint32_t loss_a = attacker->population * (8u + world_pick(world->seed, i + year, 91u) % 18u) / 100u;
            uint32_t loss_b = defender->population * (8u + world_pick(world->seed, j + year, 92u) % 18u) / 100u;
            attacker->population = attacker->population > loss_a ? attacker->population - loss_a : 0u;
            defender->population = defender->population > loss_b ? defender->population - loss_b : 0u;
            /* Nur ein deutlich stärkerer Nachbar nimmt das Land. */
            /* Nur der Verlust von Land ist eine Zeile der Geschichte wert;
               Scharmützel ohne Gebietswechsel bleiben Alltag. */
            if (attacker->population > defender->population * 3u / 2u
                && world_pick(world->seed, i + j * 7u + year, 93u) % 100u < 30u) {
                defender->faction = attacker->faction;
                world_history_push(world, prehistory_year(year), SIMCORE_HISTORY_WAR,
                    (int32_t)defender->id, attacker->faction);
            }
        }
    }
}

void world_simulate_history(simcore_world_t *world) {
    for (uint32_t i = 0; i < SIMCORE_MAX_REGIONS; ++i) {
        simcore_region_t *region = &world->regions[i];
        region->faction = SIMCORE_FACTION_NEUTRAL;
        region->sites = 0u;
    }
    world->history_count = 0;
    place_civilizations(world);
    for (uint32_t year = 1u; year <= (uint32_t)SIMCORE_HISTORY_YEARS; ++year) {
        run_year(world, year);
    }
    world_balance_powers(world);
    world_choose_home(world);

    /* Garnison und Anspruchskosten folgen der gespielten Bevölkerung. */
    for (uint32_t i = 0; i < SIMCORE_MAX_REGIONS; ++i) {
        simcore_region_t *region = &world->regions[i];
        if (region->population < 30u) {
            region->population = 30u;
        }
        region->garrison = 3u + region->population / 60u;
        if (region->garrison > 12u) {
            region->garrison = 12u;
        }
    }
}

