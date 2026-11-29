/* Erzeugt von scripts/gen_host_content.py. Nicht von Hand editieren. */
#ifndef HOST_GENERATED_CONTENT_H
#define HOST_GENERATED_CONTENT_H

#include <stdint.h>
#include "simcore.h"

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
} host_recipe_def_t;

typedef struct {
    uint32_t id;
    int32_t domain;
    int64_t threshold;
    int64_t half_saturation;
    uint32_t requires;
    int32_t input;
    int64_t input_amount;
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
    { "ui.hud.pause", "Pause" },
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
    { 0, "branch", "Ast" },
    { 1, "wood_log", "Rohholz" },
    { 2, "stone", "Bruchstein" },
    { 3, "flint", "Feuerstein" },
    { 4, "berry", "Beeren" },
    { 5, "fiber", "Fasern" },
    { 6, "grain", "Getreide" },
    { 7, "iron_ore", "Eisenerz" },
    { 8, "charcoal", "Holzkohle" },
    { 9, "iron_bar", "Eisenbarren" },
    { 10, "coal", "Kohle" },
    { 11, "wheel", "Rad" },
    { 12, "gears", "Zahnräder" },
    { 13, "coin", "Mark" },
    { 14, "stone_axe", "Steinaxt" },
    { 15, "stone_pick", "Spitzhacke" },
    { 16, "hoe", "Hacke" },
    { 17, "anvil", "Steinamboss" },
    { 18, "plow", "Pflug" },
    { 19, "cloth", "Tuch" },
    { 20, "cart", "Transportkarren" },
    { 21, "watermill", "Wassermühle" },
    { 22, "simple_mechanism", "Einfacher Mechanismus" },
};
#define HOST_RESOURCE_COUNT (sizeof(HOST_RESOURCES) / sizeof(HOST_RESOURCES[0]))

static const host_recipe_def_t HOST_RECIPES[] = {
    { 10, 0, 14, -1, 0, 1, 1000, 3, 0 },
    { 12, 3, 15, -1, 0, 7, 1000, 3, 0 },
    { 13, 4, 15, -1, 0, 10, 1000, 3, 0 },
    { 14, 3, 15, 1, 6000, 7, 2000, 3, 4 },
};
#define HOST_RECIPE_COUNT (sizeof(HOST_RECIPES) / sizeof(HOST_RECIPES[0]))

static const host_discovery_def_t HOST_DISCOVERIES[] = {
    { 1, 2, 8000, 20000, 0, 0, 10000 },
    { 2, 2, 40000, 80000, 1, 1, 4000 },
    { 3, 2, 60000, 120000, 2, 6, 20000 },
    { 4, 3, 8000, 20000, 0, 1, 6000 },
    { 5, 3, 30000, 60000, 4, 2, 4000 },
    { 6, 5, 24000, 48000, 1, 1, 4000 },
    { 7, 5, 48000, 90000, 6, 9, 2000 },
    { 8, 5, 80000, 160000, 7, 9, 4000 },
};
#define HOST_DISCOVERY_COUNT (sizeof(HOST_DISCOVERIES) / sizeof(HOST_DISCOVERIES[0]))

static const host_site_def_t HOST_SITES[] = {
    { 1, 8, 62, 38, 4, 0, 6, 0, 0, "store_tent" },
    { 2, 0, 58, 36, 0, 6, 0, 0, 1, "tree" },
    { 3, 1, 74, 42, 2, 6, 0, 1, 1, "stone_scatter" },
    { 4, 2, 65, 41, 4, 6, 0, 2, 1, "bush" },
    { 5, 3, 70, 34, -1, 6, 0, 3, 0, "ore_node" },
    { 6, 4, 72, 34, -1, 6, 0, 3, 0, "coal_node" },
    { 7, 5, 68, 42, -1, 6, 0, 3, 0, "clear_ground" },
    { 8, 7, 67, 41, -1, 6, 0, 3, 0, "firepit" },
    { 9, 6, 58, 47, -1, 6, 0, 3, 0, "field" },
};
#define HOST_SITE_COUNT (sizeof(HOST_SITES) / sizeof(HOST_SITES[0]))

static const host_lot_def_t HOST_LOTS[] = {
    { 1, 4, 42000 },
    { 1, 0, 60 },
    { 1, 5, 20 },
    { 1, 3, 10 },
    { 1, 2, 80 },
    { 1, 14, 1 },
};
#define HOST_LOT_COUNT (sizeof(HOST_LOTS) / sizeof(HOST_LOTS[0]))

static const host_yield_def_t HOST_YIELDS[] = {
    { 2, 0, 6000, 24000 },
    { 3, 2, 4000, 16000 },
    { 4, 4, 50000, 120000 },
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
