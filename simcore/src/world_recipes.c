#include "world_internal.h"

#include <stdint.h>

/* Rezepte: welches Werkzeug an welcher Sammelstätte was hergibt. Der Kern
   kennt nur Zahlen; die Kennungen meldet der Host aus content/recipes.json an. */

static const simcore_recipe_t *find_recipe(const simcore_world_t *world, uint32_t id) {
    for (uint32_t i = 0; i < world->recipe_count; ++i) {
        if (world->recipes[i].id == id) {
            return &world->recipes[i];
        }
    }
    return NULL;
}

/* Erste Stätte eines Typs in Id-Reihenfolge: die Wahl ist damit festgelegt. */
static simcore_site_t *first_site_of_type(simcore_world_t *world, uint32_t type_id) {
    for (uint32_t i = 0; i < world->site_count; ++i) {
        if (world->sites[i].type_id == type_id) {
            return &world->sites[i];
        }
    }
    return NULL;
}

/* Natürliche Stätte: der Ort selbst ist die Quelle des Primaerinputs. */
static int natural_source_site(const simcore_site_t *site) {
    return site && (site->type_id == SIMCORE_SITE_TREE
        || site->type_id == SIMCORE_SITE_STONE_SCATTER
        || site->type_id == SIMCORE_SITE_BUSH);
}

/* Werkzeugrezept an einer Naturstaette: der Primaerinput wird am Ort
   verbraucht, nicht aus dem Siedlungslager. Das gilt fuer `chop_log` am Baum. */
static int consumes_site_source(const simcore_site_t *site,
                                const simcore_recipe_t *recipe) {
    return natural_source_site(site) && recipe->input >= 0 && recipe->tool >= 0;
}

/* Prüft, ob alle Zutaten (primär plus Zusatzmaterialien) verfügbar sind.
   Naturquellen liefern den Primaerinput selbst; Zusatzmaterial bleibt Lagerware. */
static int recipe_inputs_available(const simcore_world_t *world,
                                   const simcore_site_t *site,
                                   const simcore_site_t *store,
                                   const simcore_recipe_t *recipe,
                                   uint32_t recipe_index) {
    const simcore_site_t *source = consumes_site_source(site, recipe) ? site : store;
    if (recipe->input >= 0 && recipe->input_amount > 0
        && source->lots[recipe->input] < recipe->input_amount) {
        return 0;
    }
    for (uint32_t j = 0; j < world->recipe_extra_count[recipe_index]; ++j) {
        int32_t res = world->recipe_extra_input[recipe_index][j];
        int64_t amt = world->recipe_extra_amount[recipe_index][j];
        if (store->lots[res] < amt) {
            return 0;
        }
    }
    return 1;
}

/* Bucht alle Zutaten ab: Primaerinput an der Naturquelle, Zusatzmaterial
   aus dem Lager. */
static void consume_recipe_inputs(simcore_world_t *world,
                                  simcore_site_t *site,
                                  simcore_site_t *store,
                                  const simcore_recipe_t *recipe,
                                  uint32_t recipe_index) {
    simcore_site_t *source = consumes_site_source(site, recipe) ? site : store;
    if (recipe->input >= 0 && recipe->input_amount > 0) {
        source->lots[recipe->input] -= recipe->input_amount;
    }
    for (uint32_t j = 0; j < world->recipe_extra_count[recipe_index]; ++j) {
        store->lots[world->recipe_extra_input[recipe_index][j]]
            -= world->recipe_extra_amount[recipe_index][j];
    }
}

/* Rezeptzyklus: Werkzeug und Material aus dem Lager, Ergebnis ins Lager. Fehlt
   etwas, bleibt der Zyklus ohne Buchung — es gibt keinen Rückfall auf die
   Rohstoffladung, sonst wäre das Rezept nur eine Verzierung. */
void world_run_recipe(simcore_world_t *world, simcore_citizen_t *citizen) {
    const simcore_recipe_t *recipe = find_recipe(world, citizen->recipe);
    if (!recipe) {
        return;
    }
    /* Gesperrtes Rezept: kein Ertrag, auch wenn die Zuweisung einmal galt. */
    if (!world_recipe_unlocked(world, recipe)) {
        return;
    }
    simcore_site_t *site = find_site(world, citizen->workplace);
    if (!site || site->type_id != (uint32_t)recipe->site_type) {
        return;
    }
    simcore_site_t *store = settlement_store(world);
    if (!store || store == site) {
        return;
    }
    if (recipe->tool >= 0 && store->lots[recipe->tool] <= 0) {
        return;
    }
    /* Rezeptindex bestimmen, um Zusatzmaterialien zu prüfen. */
    uint32_t recipe_index = 0;
    int found = 0;
    for (uint32_t i = 0; i < world->recipe_count; ++i) {
        if (world->recipes[i].id == citizen->recipe) {
            recipe_index = i;
            found = 1;
            break;
        }
    }
    if (!found || !recipe_inputs_available(world, site, store, recipe, recipe_index)) {
        return;
    }
    /* Handsammeln: die Stätte selbst ist die Quelle. Ohne Vorrat an der
       Stätte gibt es keinen Ertrag; der Bestand wird dort abgebucht. */
    int hand_source = recipe->input < 0 && recipe->tool < 0
        && (site->type_id == SIMCORE_SITE_TREE
            || site->type_id == SIMCORE_SITE_STONE_SCATTER
            || site->type_id == SIMCORE_SITE_BUSH);
    if (hand_source && site->lots[recipe->output] < recipe->output_amount) {
        return;
    }
    /* Erkannte Verfahren gelingen besser: Können und Pool heben den Ertrag.
       Ohne Erkenntnis bleibt der Ertrag, wie er im Rezept steht. */
    int64_t amount = recipe->output_amount;
    if (recipe->requires_discovery != 0) {
        int64_t ability = world_domain_ability(world, recipe->domain);
        if (ability > 0 && amount <= INT64_MAX / (100 + ability) * 100) {
            amount = amount * (100 + ability) / 100;
        }
    }
    if (store->lots[recipe->output] > INT64_MAX - amount) {
        return;
    }
    consume_recipe_inputs(world, site, store, recipe, recipe_index);
    if (hand_source) {
        site->lots[recipe->output] -= recipe->output_amount;
    }
    store->lots[recipe->output] += amount;
}

/* Rezept zuweisen: Ort, Werkzeug und Material werden hier geprüft, damit der
   Spieler sofort eine Antwort bekommt und kein Zustand halb gesetzt wird. */
static simcore_result_t assign_recipe(simcore_world_t *world, uint32_t citizen_id,
                                      uint32_t recipe_id) {
    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) {
        return ready;
    }
    if (citizen_id == 0) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    simcore_citizen_t *citizen = find_citizen(world, citizen_id);
    if (!citizen) {
        return SIMCORE_ERR_CITIZEN_NOT_FOUND;
    }
    if (recipe_id == 0) {
        citizen->recipe = 0;
        return SIMCORE_OK;
    }
    const simcore_recipe_t *recipe = find_recipe(world, recipe_id);
    if (!recipe) {
        return SIMCORE_ERR_RECIPE_NOT_FOUND;
    }
    /* CRAFTABLE-Gate: ohne die erkannte Voraussetzung ist das Rezept nicht
       herstellbar — die Sperre steht vor jeder anderen Prüfung. */
    if (!world_recipe_unlocked(world, recipe)) {
        return SIMCORE_ERR_RECIPE_LOCKED;
    }
    /* Der bisherige Arbeitsplatz bleibt, wenn er zum Rezept passt. */
    simcore_site_t *site = find_site(world, citizen->workplace);
    if (!site || site->type_id != (uint32_t)recipe->site_type) {
        site = first_site_of_type(world, (uint32_t)recipe->site_type);
    }
    if (!site) {
        return SIMCORE_ERR_RECIPE_SITE;
    }
    simcore_site_t *store = settlement_store(world);
    if (!store) {
        return SIMCORE_ERR_RECIPE_SITE;
    }
    if (recipe->tool >= 0 && store->lots[recipe->tool] <= 0) {
        return SIMCORE_ERR_TOOL_MISSING;
    }
    /* Primär-Input und alle zusätzlichen Inputs müssen im Lager sein. */
    uint32_t recipe_index = 0;
    int found = 0;
    for (uint32_t i = 0; i < world->recipe_count; ++i) {
        if (world->recipes[i].id == recipe_id) {
            recipe_index = i;
            found = 1;
            break;
        }
    }
    if (found
        && !recipe_inputs_available(world, site, store, recipe, recipe_index)) {
        return SIMCORE_ERR_INSUFFICIENT_RESOURCE;
    }
    citizen->workplace = site->id;
    citizen->recipe = recipe_id;
    return SIMCORE_OK;
}

simcore_result_t simcore_assign_recipe(simcore_world_t *world, uint32_t citizen_id,
                                       uint32_t recipe_id) {
    return assign_recipe(world, citizen_id, recipe_id);
}
