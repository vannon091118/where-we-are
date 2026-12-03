/* Erzeugt von scripts/gen_host_content.py. Nicht von Hand editieren. */
#ifndef HOST_GENERATED_CONTENT_H
#define HOST_GENERATED_CONTENT_H

#include <stdint.h>
#include <stdbool.h>
#include "simcore.h"
#include "animation_clips.h"

typedef struct {
    const char *id;
    const char *action;
    const char *direction;
    const char *asset;
    int frame_count;
    int frame_indices[HOST_CLIP_FRAMES];
    int durations_ms[HOST_CLIP_FRAMES];
    int anchor_x;
    int anchor_y;
    bool loop;
    int equipment_count;
    const char *equipment[8];
} host_clip_def_t;

static const host_clip_def_t HOST_CLIPS[] = {
    { "human-worker-idle-north", "idle", "north", "human-worker-idle-up", 2, { 0, 1 }, { 620, 620 }, 8, 22, true, 0, {  } },
    { "human-worker-idle-east", "idle", "east", "human-worker-idle-right", 2, { 0, 1 }, { 620, 620 }, 8, 22, true, 0, {  } },
    { "human-worker-idle-south", "idle", "south", "human-worker-idle-down", 2, { 0, 1 }, { 620, 620 }, 8, 22, true, 0, {  } },
    { "human-worker-idle-west", "idle", "west", "human-worker-idle-left", 2, { 0, 1 }, { 620, 620 }, 8, 22, true, 0, {  } },
    { "human-worker-walk-north", "walk", "north", "human-worker-walk-up", 4, { 0, 1, 2, 3 }, { 118, 118, 118, 118 }, 8, 22, true, 0, {  } },
    { "human-worker-walk-east", "walk", "east", "human-worker-walk-right", 4, { 0, 1, 2, 3 }, { 118, 118, 118, 118 }, 8, 22, true, 0, {  } },
    { "human-worker-walk-south", "walk", "south", "human-worker-walk-down", 4, { 0, 1, 2, 3 }, { 118, 118, 118, 118 }, 8, 22, true, 0, {  } },
    { "human-worker-walk-west", "walk", "west", "human-worker-walk-left", 4, { 0, 1, 2, 3 }, { 118, 118, 118, 118 }, 8, 22, true, 0, {  } },
    { "human-worker-carry-north", "carry", "north", "human-worker-carry-up", 4, { 0, 1, 2, 3 }, { 132, 132, 132, 132 }, 8, 22, true, 1, { "sack" } },
    { "human-worker-carry-east", "carry", "east", "human-worker-carry-right", 4, { 0, 1, 2, 3 }, { 132, 132, 132, 132 }, 8, 22, true, 1, { "sack" } },
    { "human-worker-carry-south", "carry", "south", "human-worker-carry-down", 4, { 0, 1, 2, 3 }, { 132, 132, 132, 132 }, 8, 22, true, 1, { "sack" } },
    { "human-worker-carry-west", "carry", "west", "human-worker-carry-left", 4, { 0, 1, 2, 3 }, { 132, 132, 132, 132 }, 8, 22, true, 1, { "sack" } },
    { "human-worker-work-north", "work", "north", "human-worker-work-up", 2, { 0, 1 }, { 320, 320 }, 8, 22, true, 1, { "axe" } },
    { "human-worker-work-east", "work", "east", "human-worker-work-right", 2, { 0, 1 }, { 320, 320 }, 8, 22, true, 1, { "axe" } },
    { "human-worker-work-south", "work", "south", "human-worker-work-down", 2, { 0, 1 }, { 320, 320 }, 8, 22, true, 1, { "axe" } },
    { "human-worker-work-west", "work", "west", "human-worker-work-left", 2, { 0, 1 }, { 320, 320 }, 8, 22, true, 1, { "axe" } },
    { "human-worker-eat-north", "eat", "north", "human-worker-eat-up", 2, { 0, 1 }, { 420, 420 }, 8, 22, true, 0, {  } },
    { "human-worker-eat-east", "eat", "east", "human-worker-eat-right", 2, { 0, 1 }, { 420, 420 }, 8, 22, true, 0, {  } },
    { "human-worker-eat-south", "eat", "south", "human-worker-eat-down", 2, { 0, 1 }, { 420, 420 }, 8, 22, true, 0, {  } },
    { "human-worker-eat-west", "eat", "west", "human-worker-eat-left", 2, { 0, 1 }, { 420, 420 }, 8, 22, true, 0, {  } },
    { "human-worker-rest-north", "rest", "north", "human-worker-rest-up", 2, { 0, 1 }, { 900, 900 }, 8, 22, true, 0, {  } },
    { "human-worker-rest-east", "rest", "east", "human-worker-rest-right", 2, { 0, 1 }, { 900, 900 }, 8, 22, true, 0, {  } },
    { "human-worker-rest-south", "rest", "south", "human-worker-rest-down", 2, { 0, 1 }, { 900, 900 }, 8, 22, true, 0, {  } },
    { "human-worker-rest-west", "rest", "west", "human-worker-rest-left", 2, { 0, 1 }, { 900, 900 }, 8, 22, true, 0, {  } },
};
#define HOST_CLIP_COUNT (sizeof(HOST_CLIPS) / sizeof(HOST_CLIPS[0]))

#define HOST_SEED 20261128ULL
#define HOST_TICKS 144
#define HOST_M2_STEP 12
#define HOST_M2_TICKS 24
#define HOST_M3_STEP 12
#define HOST_M3_TICKS 288
#define HOST_M3_CLICKS 24
#define HOST_M3_WORK_SITE 4
#define HOST_M3_WORK_CITIZEN 2
#define HOST_TICK_MINUTES 10
#define HOST_TICKS_PER_DAY 144
#define HOST_FOOD_PER_DAY_MILLI 4375
#define HOST_FOOD_RESOURCE 4
#define HOST_RATION_MILLI 875
#define HOST_HUNGER_PER_DAY 1000
#define HOST_REST_PER_DAY 400
#define HOST_EAT_THRESHOLD 700
#define HOST_REST_THRESHOLD 300
#define HOST_STORE_SITE 1
#define HOST_TREE_SITE 2
#define HOST_WORK_CITIZEN 1
#define HOST_BRANCH_RESOURCE 0

typedef struct {
    uint32_t id;
    int32_t site_type;
    int32_t tool;
    int32_t input;
    int64_t input_amount;
    int32_t output;
    int64_t output_amount;
    int32_t domain;
    uint32_t requires;
    const char *content_id;
} host_recipe_def_t;

typedef struct {
    uint32_t recipe;
    int32_t resource;
    int64_t amount;
} host_recipe_input_def_t;

typedef struct {
    uint32_t id;
    int32_t domain;
    int64_t threshold;
    int64_t half_saturation;
    uint32_t requires;
    int32_t input;
    int64_t input_amount;
    const char *display;
} host_discovery_def_t;

typedef struct {
    uint32_t id;
    int32_t type;
    int32_t x;
    int32_t y;
    int32_t primary_resource;
    uint32_t lot_start;
    uint32_t lot_count;
    uint32_t yield_start;
    uint32_t yield_count;
    const char *type_key;
} host_site_def_t;

typedef struct {
    uint32_t site;
    int32_t resource;
    int64_t amount;
} host_lot_def_t;

typedef struct {
    uint32_t site;
    int32_t resource;
    int64_t amount;
    int64_t cap;
} host_yield_def_t;

typedef struct {
    uint32_t id;
    int32_t hunger;
    int32_t rest;
} host_citizen_def_t;

typedef struct {
    int32_t id;
    const char *key;
    const char *display;
    int64_t mass_milli;
    int64_t volume_milli;
} host_resource_def_t;

typedef struct {
    const char *id;
    const char *text;
} host_string_def_t;

static const host_string_def_t HOST_STRINGS[] = {
    { "ui.main.new_game", "Neues Leben" },
    { "ui.main.load_game", "Laden" },
    { "ui.main.options", "Optionen" },
    { "ui.sim.pause", "Pause" },
    { "ui.sim.speed", "Geschwindigkeit: {speed}×" },
    { "ui.population.selected", "Ausgewählt: {name}" },
    { "ui.knowledge.discovery", "Neue Erkenntnis: {discovery}" },
    { "ui.knowledge.blocked", "Herstellung blockiert: {missing}" },
    { "ui.logistics.delivery", "Lieferung eingetroffen: {amount} {resource}" },
    { "ui.social.petition", "Eine Gruppe fordert: {demand}" },
    { "ui.security.threat", "Bedrohung erkannt: {threat}" },
    { "ui.hud.day", "Tag {day}" },
    { "ui.hud.store", "Lager {amount}" },
    { "ui.hud.hunger", "Hunger {level}" },
    { "ui.hud.citizens", "{count} Bürger" },
    { "ui.hud.work", "Arbeit" },
    { "ui.hud.build", "Bauen" },
    { "ui.hud.map", "Weltkarte" },
    { "ui.hud.pause", "Zeit anhalten" },
    { "ui.hud.resume", "Weiter" },
    { "ui.hud.step", "Schritt" },
    { "ui.hud.day_step", "Tag" },
    { "ui.hud.zoom", "Sicht {zoom} %" },
    { "ui.hud.selected", "Stätte: {name}" },
    { "ui.hud.none", "keine Stätte" },
    { "ui.site.store_tent", "Lagerzelt" },
    { "ui.site.tree", "Baum" },
    { "ui.site.stone_scatter", "Stein" },
    { "ui.site.bush", "Staude" },
    { "ui.site.ore_node", "Erz" },
    { "ui.site.coal_node", "Kohle" },
    { "ui.site.clear_ground", "Boden" },
    { "ui.site.firepit", "Feuerstelle" },
    { "ui.site.field", "Feld" },
};
#define HOST_STRING_COUNT (sizeof(HOST_STRINGS) / sizeof(HOST_STRINGS[0]))

static const host_resource_def_t HOST_RESOURCES[] = {
    { 0, "branch", "Ast", 1000, 2000 },
    { 1, "wood_log", "Rohholz", 8000, 12000 },
    { 2, "stone", "Bruchstein", 4000, 2000 },
    { 3, "flint", "Feuerstein", 300, 200 },
    { 4, "berry", "Beeren", 50, 80 },
    { 5, "fiber", "Fasern", 100, 400 },
    { 6, "grain", "Getreide", 200, 300 },
    { 7, "iron_ore", "Eisenerz", 5000, 2000 },
    { 8, "charcoal", "Holzkohle", 1000, 3000 },
    { 9, "iron_bar", "Eisenbarren", 2000, 400 },
    { 10, "coal", "Kohle", 3000, 2500 },
    { 11, "wheel", "Rad", 7000, 15000 },
    { 12, "gears", "Zahnräder", 2500, 1500 },
    { 13, "coin", "Mark", 10, 5 },
    { 14, "stone_axe", "Steinaxt", 1500, 2000 },
    { 15, "stone_pick", "Spitzhacke", 1800, 2000 },
    { 16, "hoe", "Hacke", 1200, 1500 },
    { 17, "anvil", "Steinamboss", 20000, 8000 },
    { 18, "plow", "Pflug", 12000, 20000 },
    { 19, "cloth", "Tuch", 500, 1000 },
    { 20, "cart", "Transportkarren", 30000, 60000 },
    { 21, "watermill", "Wassermühle", 80000, 120000 },
    { 22, "simple_mechanism", "Einfacher Mechanismus", 800, 500 },
};
#define HOST_RESOURCE_COUNT (sizeof(HOST_RESOURCES) / sizeof(HOST_RESOURCES[0]))

static const host_recipe_def_t HOST_RECIPES[] = {
        { 1, 0, -1, -1, 0, 0, 1000, 1, 0, "hand_gather_branch" },     { 2, 1, -1, -1, 0, 2, 1000, 1, 0, "hand_gather_stone" },     { 3, 1, -1, -1, 0, 3, 1000, 1, 0, "hand_gather_flint" },
        { 4, 2, -1, -1, 0, 4, 2000, 1, 0, "hand_gather_berry" },     { 5, 2, -1, -1, 0, 5, 1000, 1, 0, "hand_gather_fiber" },     { 8, 6, 16, -1, 0, 6, 4000, 2, 0, "grain_harvest" },
        { 10, 0, 14, 0, 1000, 1, 1000, 3, 0, "chop_log" },     { 11, 7, -1, 1, 2000, 8, 1000, 3, 0, "charcoal" },     { 12, 3, 15, -1, 0, 7, 1000, 3, 0, "mine_ore" },
        { 13, 4, 15, -1, 0, 10, 1000, 3, 0, "mine_coal" },     { 14, 3, 15, 1, 6000, 7, 2000, 3, 4, "timbered_shaft" },     { 15, 9, -1, 10, 1000, 8, 1000, 3, 5, "coal_sorting" },
        { 20, 9, 17, 7, 2000, 9, 1000, 4, 0, "iron_bar" },     { 21, 9, 17, 1, 2000, 18, 1000, 4, 1, "plow" },     { 22, 9, -1, 1, 2000, 11, 1000, 5, 6, "wheel" },
        { 23, 9, -1, 9, 2000, 12, 1000, 5, 7, "gears" },
};
#define HOST_RECIPE_COUNT (sizeof(HOST_RECIPES) / sizeof(HOST_RECIPES[0]))

static const host_recipe_input_def_t HOST_RECIPE_INPUTS[] = { { 20, 8, 1000 }, { 21, 9, 1000 }, { 21, 8, 1000 }, { 22, 9, 1000 },};
#define HOST_RECIPE_INPUT_COUNT (sizeof(HOST_RECIPE_INPUTS) / sizeof(HOST_RECIPE_INPUTS[0]))

static const host_recipe_def_t HOST_M34_RECIPES[] = {
    { 24, 5, -1, 0, 1000, 15, 1000, 4, 0, NULL },
    { 25, 5, -1, 2, 4000, 17, 1000, 4, 0, NULL },
    { 26, 7, -1, 1, 2000, 8, 1000, 3, 0, NULL },
    { 27, 9, 17, 7, 2000, 9, 1000, 4, 0, NULL },
    { 28, 1, -1, -1, 0, 3, 1000, 1, 0, NULL },
};
#define HOST_M34_RECIPE_COUNT (sizeof(HOST_M34_RECIPES) / sizeof(HOST_M34_RECIPES[0]))

static const host_recipe_input_def_t HOST_M34_INPUTS[] = {
    { 24, 2, 2000 },
    { 24, 3, 1000 },
    { 25, 0, 1000 },
    { 27, 8, 1000 },
};
#define HOST_M34_INPUT_COUNT (sizeof(HOST_M34_INPUTS) / sizeof(HOST_M34_INPUTS[0]))
#define HOST_M34_FORGE_SITE 10
#define HOST_M34_FORGE_X 6
#define HOST_M34_FORGE_Y 1

static const host_discovery_def_t HOST_DISCOVERIES[] = {
    { 1, 2, 8000, 20000, 0, 0, 10000, "Pflug" },
    { 2, 2, 40000, 80000, 1, 1, 4000, "Bewässerung" },
    { 3, 2, 60000, 120000, 2, 6, 20000, "Fruchtfolge" },
    { 4, 3, 8000, 20000, 0, 1, 6000, "Verzimmerter Schacht" },
    { 5, 3, 30000, 60000, 4, 2, 4000, "Kohlesortierung" },
    { 6, 5, 24000, 48000, 1, 1, 4000, "Rad" },
    { 7, 5, 48000, 90000, 6, 9, 2000, "Zahnräder" },
    { 8, 5, 80000, 160000, 7, 9, 4000, "Ingenieurswerkstatt" },
};
#define HOST_DISCOVERY_COUNT (sizeof(HOST_DISCOVERIES) / sizeof(HOST_DISCOVERIES[0]))

static const host_site_def_t HOST_SITES[] = {
    { 1, 8, 0, 0, 4, 0, 6, 0, 0, "store_tent" },
    { 2, 0, 2, 0, 0, 6, 1, 0, 0, "tree" },
    { 3, 1, 3, 0, 3, 7, 1, 0, 2, "stone_scatter" },
    { 4, 2, 4, 0, 4, 8, 2, 2, 2, "bush" },
    { 5, 3, 5, 0, -1, 10, 0, 4, 0, "ore_node" },
    { 6, 4, 6, 0, -1, 10, 0, 4, 0, "coal_node" },
    { 7, 5, 2, 1, -1, 10, 0, 4, 0, "clear_ground" },
    { 8, 7, 3, 1, -1, 10, 0, 4, 0, "firepit" },
    { 9, 6, 4, 1, -1, 10, 0, 4, 0, "field" },
};
#define HOST_SITE_COUNT (sizeof(HOST_SITES) / sizeof(HOST_SITES[0]))

/* M4: absolute Feldkoordinaten der 128x80-Region. Sie stehen neben dem
   LAYOUT der M3-Schale; beide kommen aus content/site-instances.json. */
static const int32_t HOST_SITE_MAP_X[] = {
    62, 58, 74, 65, 70, 72, 68, 67, 58
};
static const int32_t HOST_SITE_MAP_Y[] = {
    38, 36, 42, 41, 34, 34, 42, 41, 47
};

static const host_lot_def_t HOST_LOTS[] = {
    { 1, 4, 42000 },
    { 1, 0, 60 },
    { 1, 5, 20 },
    { 1, 3, 10 },
    { 1, 2, 80 },
    { 1, 14, 1 },
    { 2, 0, 24000 },
    { 3, 3, 1000 },
    { 4, 4, 42000 },
    { 4, 5, 2000 },
};
#define HOST_LOT_COUNT (sizeof(HOST_LOTS) / sizeof(HOST_LOTS[0]))

static const host_yield_def_t HOST_YIELDS[] = {
    { 3, 3, 1000, 4000 },
    { 3, 2, 4000, 16000 },
    { 4, 4, 50000, 120000 },
    { 4, 5, 20000, 40000 },
};
#define HOST_YIELD_COUNT (sizeof(HOST_YIELDS) / sizeof(HOST_YIELDS[0]))

static const host_citizen_def_t HOST_CITIZENS[] = {
    { 1, 120, 900 },
    { 2, 157, 871 },
    { 3, 194, 842 },
    { 4, 231, 813 },
    { 5, 268, 250 },
};
#define HOST_CITIZEN_COUNT (sizeof(HOST_CITIZENS) / sizeof(HOST_CITIZENS[0]))

#endif /* HOST_GENERATED_CONTENT_H */
