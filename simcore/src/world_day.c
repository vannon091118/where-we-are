#include "world_internal.h"

/* Tagesregel nach der Phasenliste des Kerns: NEEDS vor PRODUCTION.
   Feste Reihenfolge: Sites in Id-Reihenfolge, Ressourcen in Index-Reihenfolge.
   Nur ganze Zahlen, damit der Hash über Läufe und Maschinen gleich bleibt. */
void world_step_day(simcore_world_t *world) {
    if (!world || world->ticks_per_day <= 0) {
        return;
    }

    /* NEEDS: jede Vorratssite isst eine Tagesration. Reicht der Vorrat nicht,
       wird der Rest gegessen und der Tag als Hunger gezählt. Der Bestand faellt
       nicht unter null. */
    int shortfall = 0;
    if (world->food_per_day_milli > 0 && valid_resource(world->food_resource)) {
        int food = (int)world->food_resource;
        /* Einzeln modellierte Bürger essen selbst. Was sie seit dem letzten
           Tageswechsel bezahlt haben, zählt gegen die Tagesration; nur der Rest
           wird hier verrechnet. */
        int64_t remainder = world->food_per_day_milli - world->citizens_fed_milli;
        if (remainder < 0) {
            remainder = 0;
        }
        world->citizens_fed_milli = 0;
        for (uint32_t i = 0; i < world->site_count; ++i) {
            simcore_site_t *site = &world->sites[i];
            if (site->type_id != (uint32_t)SIMCORE_SITE_STORE_TENT) {
                continue;
            }
            if (remainder == 0) {
                continue;
            }
            if (site->lots[food] < remainder) {
                site->lots[food] = 0;
                world->hunger_events += 1;
                /* An diesem Tag war die Ration der Siedlung nicht gedeckt. */
                shortfall = 1;
            } else {
                site->lots[food] -= remainder;
            }
        }
    }

    /* PRODUCTION: Naturstaetten erzeugen ihren Tagesertrag, gedeckelt durch die
       Kappe. Der Zuwachs ist nie groesser als der freie Platz. */
    for (uint32_t i = 0; i < world->site_count; ++i) {
        simcore_site_t *site = &world->sites[i];
        for (int resource = 0; resource < SIMCORE_RES_COUNT; ++resource) {
            int64_t amount = site->yield_amount[resource];
            if (amount <= 0) {
                continue;
            }
            int64_t cap = site->yield_cap[resource];
            if (cap <= site->lots[resource]) {
                continue;
            }
            int64_t room = cap - site->lots[resource];
            site->lots[resource] += (amount < room) ? amount : room;
        }
    }

    /* LETZTE STUFE: erst der zweite Tag ohne gedeckte Ration tötet, wer am
       Hungeranschlag steht. Der erste Tag zeigt knappen Vorrat, Hunger und
       Schwäche und lässt sich noch abwenden; der Tod ist das Ende dieser Kette,
       kein plötzliches Spielende. */
    if (shortfall && world->hunger_events >= 2) {
        world_bury_dead(world);
    }
}
