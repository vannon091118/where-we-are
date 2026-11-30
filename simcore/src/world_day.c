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
        /* Jede eigene Region kostet eine Ration je Tag. Expansion wird gefühlt,
           bevor sie zum Angriff führt. */
        int64_t supply = (int64_t)world->claim_count * world->citizen_ration_milli;
        int64_t remainder = world->food_per_day_milli + supply - world->citizens_fed_milli;
        if (remainder < 0) {
            remainder = 0;
        }
        world->citizens_fed_milli = 0;
        /* Genau ein Lager bucht die Ration. Ein zweites Zelt aus einem alten
           oder manipulierten Stand wird nicht mitgegessen, sonst entstünde
           derselbe Tagesbedarf aus zwei Quellen. */
        simcore_site_t *store = settlement_store(world);
        if (store && remainder > 0) {
            if (store->lots[food] < remainder) {
                store->lots[food] = 0;
                world->hunger_events += 1;
                /* An diesem Tag war die Ration der Siedlung nicht gedeckt. */
                shortfall = 1;
            } else {
                store->lots[food] -= remainder;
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

    /* DOC-014: TERRITORIUM — jede eigene Region ausser der Heimat liefert den Rohstoff,
       den die Heimat nicht selbst nachzieht. Die Ration derselben Region ist oben
       schon gebucht; der Ertrag ist ihre Gegenleistung. */
    world_region_yield_at_day(world);

    /* LABOR: eigenständige Arbeitssuche nach dem Ertrag des Tages, damit die
       Wahl den frischen Bestand sieht. Ohne Autonomie ändert sich kein Byte. */
    if (world->npc_autonomy) {
        world_npc_step_day(world);
    }

    /* WISSEN: einmal je Tag und Kandidat. Der Wurf beendet nichts und kostet
       nichts, außer dem Material, das ein gelungenes Experiment verbraucht. */
    world_step_knowledge(world);

    /* EROBERUNG: der einzige Weg zum Spielende. Wer expandiert hat und den Ring
       um die Heimat nicht halten kann, verliert sie an die stärkste Macht. Alle
       anderen Wege — Vorrat, Hunger, Tod — bleiben Zustände. */
    if (world->home_region < SIMCORE_MAX_REGIONS) {
        int32_t attacker = world_home_attacker(world);
        if (attacker != 0) {
            world->regions[world->home_region].faction = attacker;
        }
    }

    /* LETZTE STUFE: erst der zweite Tag ohne gedeckte Ration tötet, wer am
       Hungeranschlag steht. Der erste Tag zeigt knappen Vorrat, Hunger und
       Schwäche und lässt sich noch abwenden; der Tod ist das Ende dieser Kette,
       kein plötzliches Spielende. */
    if (shortfall && world->hunger_events >= 2) {
        world_bury_dead(world);
    }

    /* ÜBERFALL: der Zug einer Fremdmacht erreicht die Heimat. Die Auflösung ist
       genau am Ankunftstag fällig; danach ist der Tag vorbei, und derselbe Zug
       fordert an keinem weiteren Tag noch einmal Tote. */
    world_resolve_raid(world);
}
