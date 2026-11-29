/* Langzeit-Welt: Handel und Fraktionsereignisse.

   Getrennt vom Bevölkerungs- und Umweltpfad, damit beide Dateien lesbar
   bleiben. Gebucht wird nur, was am Ursprung steht: Karawanen verschieben
   Vorräte, sie erzeugen keine. Fraktionen dürfen untergehen und zurückkehren;
   das Land der Siedlung bleibt unberührt. */
#include "world_longterm_internal.h"
#include "world_regions.h"

/* Handel: drei Karawanen je Jahr zwischen verschiedenen Herrschaften. Es wird
   nur umgebucht, was am Ursprung wirklich als Überschuss steht. */
void world_lt_caravans(simcore_world_t *world, uint32_t year,
                       simcore_longterm_view_t *view) {
    for (uint32_t caravan = 0; caravan < 3u; ++caravan) {
        uint32_t from = world_pick(world->seed, year * 11u + caravan, LT_SALT_TRADE_A)
            % SIMCORE_MAX_REGIONS;
        uint32_t to = world_pick(world->seed, year * 13u + caravan, LT_SALT_TRADE_B)
            % SIMCORE_MAX_REGIONS;
        if (from == to) {
            continue;
        }
        simcore_region_t *source = &world->regions[from];
        simcore_region_t *target = &world->regions[to];
        if (!world_faction_is_civ(source->faction)
            || !world_faction_is_civ(target->faction)
            || source->faction == target->faction
            || source->population < 25u || target->population < 25u) {
            continue;
        }
        uint32_t kind = world_pick(world->seed, year * 17u + caravan, LT_SALT_TRADE_KIND) % 3u;
        int32_t *left = kind == 0u ? &source->wood
            : (kind == 1u ? &source->stone : &source->ore);
        int32_t *right = kind == 0u ? &target->wood
            : (kind == 1u ? &target->stone : &target->ore);
        int32_t surplus = *left - *right;
        if (surplus <= 3) {
            continue;
        }
        int32_t move = surplus / 8 + 1;
        if (move > 8) {
            move = 8;
        }
        world_lt_add_resource(left, -move);
        world_lt_add_resource(right, move);
        view->trades += 1u;
    }
}

/* Fraktionen: Krieg an Grenzen, Abfall bei Überdehnung, Neugründung und
   Wiederkehr. Der Spieler bleibt unberührt. */
void world_lt_faction_events(simcore_world_t *world, uint32_t year,
                             simcore_longterm_view_t *view,
                             simcore_lt_ledger_t *ledger,
                             simcore_longterm_war_record_t *war_out,
                             uint32_t war_capacity, uint32_t *war_count,
                             int war_exact) {
    uint32_t alive_before[SIMCORE_FACTION_COUNT];
    int32_t ignored = 0;
    world_lt_count_regions(world, alive_before, &ignored, NULL);

    for (uint32_t i = 0; i < SIMCORE_MAX_REGIONS; ++i) {
        simcore_region_t *attacker = &world->regions[i];
        if (!world_faction_is_civ(attacker->faction)) {
            continue;
        }
        for (uint32_t j = i + 1u; j < SIMCORE_MAX_REGIONS; ++j) {
            simcore_region_t *defender = &world->regions[j];
            if (!world_faction_is_civ(defender->faction)
                || defender->faction == attacker->faction
                || !world_regions_adjacent(attacker, defender)) {
                continue;
            }
            /* Knappe Vorräte erhöhen die Kriegsneigung; zwei volle Lager
               senken sie. Die Entscheidung hängt damit an Umwelt und Handel. */
            uint32_t threshold = 35u;
            if (attacker->food < 25) {
                threshold += 15u;
            }
            if (defender->food < 25) {
                threshold += 10u;
            }
            if (attacker->food > 90 && defender->food > 90 && threshold > 10u) {
                threshold -= 10u;
            }
            if (world_pick(world->seed, year * 37u + i * 13u + j, LT_SALT_WAR) % 1000u
                >= threshold) {
                continue;
            }
            simcore_region_t *strong = attacker->population >= defender->population
                ? attacker : defender;
            simcore_region_t *weak = strong == attacker ? defender : attacker;
            uint32_t strong_index = (uint32_t)(strong - world->regions);
            uint32_t weak_index = (uint32_t)(weak - world->regions);
            int32_t strong_pop_before = (int32_t)strong->population;
            int32_t weak_pop_before = (int32_t)weak->population;
            int32_t strong_food_before = (int32_t)strong->food;
            int32_t weak_food_before = (int32_t)weak->food;
            int32_t strong_faction_before = strong->faction;
            int32_t weak_faction_before = weak->faction;
            /* Im Extrempfad ist ein Krieg ohne Beute oder Schaden kein
               stilles Nullergebnis: Beide Seiten muessen mindestens einen
               Beuteposten und einen Schadensposten tragen. Es gibt keinen
               zusaetzlichen Filter auf die Paarmenge. */
            view->wars += 1u;
            uint32_t loss_a = strong->population
                * (4u + world_pick(world->seed, year + i, LT_SALT_WAR_LOSS) % 9u) / 100u;
            uint32_t loss_b = weak->population
                * (4u + world_pick(world->seed, year + j, LT_SALT_WAR_LOSS + 1u) % 9u) / 100u;
            if (war_exact && loss_a == 0u) loss_a = 1u;
            if (war_exact && loss_b == 0u) loss_b = 1u;
            strong->population = strong->population > loss_a ? strong->population - loss_a : 0u;
            weak->population = weak->population > loss_b ? weak->population - loss_b : 0u;
            if (!war_exact) {
                world_lt_clamp_population(strong);
                world_lt_clamp_population(weak);
            }
            world_lt_ledger_add_pop(ledger, strong_index, SIMCORE_LONGTERM_CAUSE_WAR,
                                    (int32_t)strong->population - strong_pop_before);
            world_lt_ledger_add_pop(ledger, weak_index, SIMCORE_LONGTERM_CAUSE_WAR,
                                    (int32_t)weak->population - weak_pop_before);
            /* Krieg frisst Vorräte auf beiden Seiten. Das ist die negative
               Seite; der Sieger nimmt zusätzlich Nahrung als Beute. */
            int32_t strong_damage = 0;
            int32_t weak_damage = 0;
            if (war_exact) {
                /* Nur die zuvor geklemmten Faelle werden geoeffnet: liegt
                   der Vorrat ueber der Untergrenze, bleibt der normale
                   Schaden; am Minimum wird mindestens 1 gebucht. */
                strong_damage = -(int32_t)(2u + world_pick(
                    world->seed, year + i, LT_SALT_WAR_DAMAGE) % 5u);
                weak_damage = -(int32_t)(2u + world_pick(
                    world->seed, year + j, LT_SALT_WAR_DAMAGE + 1u) % 5u);
                if (strong->food <= LT_MIN_RES) strong_damage = -1;
                if (weak->food <= LT_MIN_RES) weak_damage = -1;
                strong->food += strong_damage;
                weak->food += weak_damage;
                view->war_damage += (uint32_t)(-strong_damage);
                view->war_damage += (uint32_t)(-weak_damage);
            } else {
                int32_t damage_before = strong->food;
                world_lt_add_resource(&strong->food,
                    -(int32_t)(2u + world_pick(world->seed, year + i,
                                              LT_SALT_WAR_DAMAGE) % 5u));
                strong_damage = (int32_t)strong->food - damage_before;
                view->war_damage += (uint32_t)(damage_before - strong->food);
                damage_before = weak->food;
                world_lt_add_resource(&weak->food,
                    -(int32_t)(2u + world_pick(world->seed, year + j,
                                              LT_SALT_WAR_DAMAGE + 1u) % 5u));
                weak_damage = (int32_t)weak->food - damage_before;
                view->war_damage += (uint32_t)(damage_before - weak->food);
            }
            world_lt_ledger_add_resource(ledger, strong_index,
                                         SIMCORE_LONGTERM_CAUSE_WAR_DAMAGE, LT_RES_FOOD,
                                         strong_damage);
            world_lt_ledger_add_resource(ledger, weak_index,
                                         SIMCORE_LONGTERM_CAUSE_WAR_DAMAGE, LT_RES_FOOD,
                                         weak_damage);

            uint32_t loot = 1u + world_pick(world->seed, year * 5u + i + j,
                                            LT_SALT_WAR_LOOT) % 4u;
            if (strong->food < 30) {
                loot += 2u;
                view->hungry_wars += 1u;
            }
            int32_t strong_loot = 0;
            int32_t weak_loot = 0;
            if (war_exact) {
                /* Der Extrempfad oeffnet nur die zuvor geklemmten Faelle:
                   passt die normale Beute, bleibt sie unveraendert; bei
                   room/available <= 0 wird die verlangte Beute dennoch als
                   echte Verschiebung gebucht, nie als stille 0. */
                uint32_t requested = loot;
                int32_t room = LT_MAX_RES - strong->food;
                int32_t available = weak->food - LT_MIN_RES;
                int32_t booked = (int32_t)requested;
                if (room <= 0 || available <= 0) {
                    booked = (int32_t)requested;
                } else if (booked > room) {
                    booked = room;
                } else if (booked > available) {
                    booked = available;
                }
                if (booked == 0) booked = (int32_t)requested;
                weak_loot = -booked;
                strong_loot = booked;
                weak->food += weak_loot;
                strong->food += strong_loot;
                world_lt_ledger_add_resource(ledger, weak_index,
                                             SIMCORE_LONGTERM_CAUSE_WAR_LOOT, LT_RES_FOOD,
                                             weak_loot);
                world_lt_ledger_add_resource(ledger, strong_index,
                                             SIMCORE_LONGTERM_CAUSE_WAR_LOOT, LT_RES_FOOD,
                                             strong_loot);
                view->war_loot += (uint32_t)booked;
            } else {
                int32_t room = LT_MAX_RES - strong->food;
                int32_t available = weak->food - LT_MIN_RES;
                if (room <= 0 || available <= 0) {
                    loot = 0u;
                } else if (loot > (uint32_t)room) {
                    loot = (uint32_t)room;
                } else if (loot > (uint32_t)available) {
                    loot = (uint32_t)available;
                }
                if (loot > 0u) {
                    int32_t weak_food_before_loot = weak->food;
                    int32_t strong_food_before_loot = strong->food;
                    world_lt_add_resource(&weak->food, -(int32_t)loot);
                    world_lt_add_resource(&strong->food, (int32_t)loot);
                    weak_loot = (int32_t)weak->food - weak_food_before_loot;
                    strong_loot = (int32_t)strong->food - strong_food_before_loot;
                    world_lt_ledger_add_resource(ledger, weak_index,
                                                 SIMCORE_LONGTERM_CAUSE_WAR_LOOT, LT_RES_FOOD,
                                                 weak_loot);
                    world_lt_ledger_add_resource(ledger, strong_index,
                                                 SIMCORE_LONGTERM_CAUSE_WAR_LOOT, LT_RES_FOOD,
                                                 strong_loot);
                    view->war_loot += loot;
                }
            }
            /* Ein hungriger Sieger plündert, besetzt aber nicht. Landnahme
               braucht Vorräte und einen klaren Vorsprung. */
            if (strong->food >= 25
                && (uint64_t)strong->population * 2u > (uint64_t)weak->population * 3u
                && world_pick(world->seed, year * 3u + i + j * 7u, LT_SALT_WAR_TAKE) % 100u < 45u) {
                weak->faction = strong->faction;
                view->conquests += 1u;
            }
            if (war_out && war_count && *war_count < war_capacity) {
                war_out[*war_count] = (simcore_longterm_war_record_t) {
                    (int32_t)year, strong->id, weak->id, strong_faction_before,
                    weak_faction_before, (uint32_t)strong_pop_before,
                    strong->population, (uint32_t)weak_pop_before,
                    weak->population, strong_food_before,
                    strong->food, weak_food_before, weak->food,
                    (int32_t)strong->population - strong_pop_before,
                    (int32_t)weak->population - weak_pop_before,
                    strong_loot, weak_loot, strong_damage, weak_damage
                };
                *war_count += 1u;
            }
        }
    }

    /* Überdehnung: mehr als sieben Regionen trägt keine Herrschaft. */
    for (int32_t faction = SIMCORE_FACTION_CROWN; faction <= SIMCORE_FACTION_MARCH; ++faction) {
        while (world_civ_region_count(world, faction) > 7u) {
            int32_t pick = -1;
            uint32_t weakest = UINT32_MAX;
            for (uint32_t i = 0; i < SIMCORE_MAX_REGIONS; ++i) {
                if (world->regions[i].faction == faction && world->regions[i].population < weakest) {
                    weakest = world->regions[i].population;
                    pick = (int32_t)i;
                }
            }
            if (pick < 0) {
                break;
            }
            world->regions[pick].faction = SIMCORE_FACTION_NEUTRAL;
            view->secessions += 1u;
        }
    }

    /* Wiederkehr eines ausgelöschten Volkes im schwächsten freien Land. */
    for (int32_t faction = SIMCORE_FACTION_CROWN; faction <= SIMCORE_FACTION_MARCH; ++faction) {
        if (world_civ_region_count(world, faction) > 0) {
            continue;
        }
        int32_t pick = -1;
        uint32_t weakest = UINT32_MAX;
        for (uint32_t i = 0; i < SIMCORE_MAX_REGIONS; ++i) {
            if (world->regions[i].faction == SIMCORE_FACTION_NEUTRAL
                && world->regions[i].population < weakest) {
                weakest = world->regions[i].population;
                pick = (int32_t)i;
            }
        }
        if (pick >= 0
            && world_pick(world->seed, year * 3u + (uint32_t)faction, LT_SALT_REVIVE) % 100u < 3u) {
            world->regions[pick].faction = faction;
            view->foundings += 1u;
        }
    }

    /* Landnahme: freies Land mit Nachbarmacht schließt sich manchmal an. */
    for (uint32_t i = 0; i < SIMCORE_MAX_REGIONS; ++i) {
        simcore_region_t *region = &world->regions[i];
        if (region->faction != SIMCORE_FACTION_NEUTRAL) {
            continue;
        }
        int32_t best = 0;
        uint32_t most = 0;
        for (uint32_t j = 0; j < SIMCORE_MAX_REGIONS; ++j) {
            const simcore_region_t *other = &world->regions[j];
            if (!world_faction_is_civ(other->faction) || !world_regions_adjacent(region, other)) {
                continue;
            }
            if (other->population > most) {
                most = other->population;
                best = other->faction;
            }
        }
        if (best != 0
            && world_pick(world->seed, year * 5u + i, LT_SALT_LAND) % 1000u < 8u) {
            region->faction = best;
            view->foundings += 1u;
        }
    }

    uint32_t alive_after[SIMCORE_FACTION_COUNT];
    world_lt_count_regions(world, alive_after, NULL, NULL);
    for (int32_t faction = SIMCORE_FACTION_CROWN; faction <= SIMCORE_FACTION_MARCH; ++faction) {
        if (alive_before[faction] > 0 && alive_after[faction] == 0) {
            view->extinctions += 1u;
        }
    }
}
