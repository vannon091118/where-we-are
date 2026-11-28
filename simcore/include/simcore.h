#ifndef SIMCORE_H
#define SIMCORE_H
#ifdef __cplusplus
extern "C" {
#endif
#include <stddef.h>
#include <stdint.h>
#define SIMCORE_MAX_SITES 32
/* Platz für den Prüfbestand von 150 Individuen, die 48 Startpersonen und
   Reserve für Geburten. Die Siedlung und der Prüfbestand stehen nie zusammen. */
#define SIMCORE_MAX_CITIZENS 192
/* Rezepte, die der Host anmeldet. Acht reichen für die Sammelstätten und ihre
   Werkzeuge; mehr wäre ein Zeichen, dass die Rezepte in den Kern gehören. */
#define SIMCORE_MAX_RECIPES 8
/* Weltkarte: feste Regionen in einem Raster. Die Zahl ist Teil des Vertrags. */
#define SIMCORE_MAX_REGIONS 12
#define SIMCORE_REGION_COLS 4
#define SIMCORE_REGION_ROWS 3
/* Bauraster einer Region: ebenso Teil des Vertrags wie die Kartenmaße. */
#define SIMCORE_MAX_ROOMS 48
#define SIMCORE_REGION_FIELD_COLS 96
#define SIMCORE_REGION_FIELD_ROWS 60

typedef enum {
    SIMCORE_OK = 0,
    SIMCORE_ERR_INVALID_ARG = -1,
    SIMCORE_ERR_OUT_OF_MEMORY = -2,
    SIMCORE_ERR_NOT_INITIALIZED = -3,
    SIMCORE_ERR_ALREADY_INITIALIZED = -4,
    SIMCORE_ERR_SAVE_CORRUPT = -5,
    SIMCORE_ERR_INSUFFICIENT_RESOURCE = -6,
    SIMCORE_ERR_OVERFLOW = -7,
    SIMCORE_ERR_SITE_NOT_FOUND = -8,
    SIMCORE_ERR_SITE_EXISTS = -9,
    SIMCORE_ERR_SITE_LIMIT = -10,
    SIMCORE_ERR_REGION_OWNED = -11,
    SIMCORE_ERR_REGION_FAR = -12,
    SIMCORE_ERR_REGION_TOO_STRONG = -13,
    SIMCORE_ERR_ROOM_EXISTS = -14,
    SIMCORE_ERR_ROOM_BLOCKED = -15,
    SIMCORE_ERR_ROOM_LIMIT = -16,
    SIMCORE_ERR_CITIZEN_NOT_FOUND = -17,
    SIMCORE_ERR_NO_WORKPLACE = -18,
    SIMCORE_ERR_RECIPE_NOT_FOUND = -19,
    /* Keine Stätte für das Rezept: falscher Ort oder gar keine passende Stätte. */
    SIMCORE_ERR_RECIPE_SITE = -20,
    SIMCORE_ERR_TOOL_MISSING = -21,
    SIMCORE_ERR_RECIPE_LIMIT = -22,
    /* Genau ein Lager: ein zweites Vorratszelt wird abgewiesen, statt still
       unerreichbar neben dem ersten zu stehen. */
    SIMCORE_ERR_STORE_EXISTS = -23,
    /* Es fliegen schon so viele Geschosse, wie die Welt gleichzeitig trägt. */
    SIMCORE_ERR_PROJECTILE_LIMIT = -24,
    /* Die Siedlung trägt keine weitere Person (SIMCORE_MAX_CITIZENS). */
    SIMCORE_ERR_CITIZEN_LIMIT = -25,
    /* Mehr Kandidaten, als die Welt gleichzeitig führt. */
    SIMCORE_ERR_DISCOVERY_LIMIT = -26,
    /* Dieselbe Kennung wurde schon angemeldet. */
    SIMCORE_ERR_DISCOVERY_EXISTS = -27,
    SIMCORE_ERR_DISCOVERY_NOT_FOUND = -28
} simcore_result_t;

typedef struct simcore_world simcore_world_t;
typedef int64_t simcore_fixed_t;

typedef enum {
    SIMCORE_CMD_INIT_WORLD = 0,
    SIMCORE_CMD_TICK = 3,
    SIMCORE_CMD_SET_SEED = 4,
    SIMCORE_CMD_CREATE_SITE = 5,
    SIMCORE_CMD_ADD_LOT = 6,
    SIMCORE_CMD_TRANSFER_LOT = 7,
    SIMCORE_CMD_CONSUME_LOT = 8,
    SIMCORE_CMD_SET_SITE_YIELD = 9,
    SIMCORE_CMD_CREATE_CITIZEN = 10,
    SIMCORE_CMD_CLAIM_REGION = 11,
    SIMCORE_CMD_BUILD_ROOM = 12,
    /* Person an einen Arbeitsplatz am Ort binden; Ort 0 hebt die Bindung auf. */
    SIMCORE_CMD_ASSIGN_WORK = 13,
    /* Person für die Anzeige auswählen; 0 hebt die Auswahl auf. Reiner
       Anzeigezustand: nicht gespeichert, nicht gehasht, kein Tick-Einfluss. */
    SIMCORE_CMD_SELECT = 14,
    /* Person an ein Rezept binden: Stätte plus Werkzeug erzeugt das Ergebnis
       statt einer Rohstoffladung. 0 nimmt das Rezept wieder weg. */
    SIMCORE_CMD_ASSIGN_RECIPE = 15,
    /* Pfeil abschießen: arg1 ist die Stätte des Schützen, arg2 das Ziel,
       arg3 die waagerechte Geschwindigkeit in Festkomma (0 heißt Vorgabe).
       Das Geschoss lebt danach im Weltzustand und fliegt über Ticks. */
    SIMCORE_CMD_FIRE = 16,
    /* Zuwanderung: arg1 ist die gewünschte Zahl ankommender Personen. Der Kern
       nimmt nur so viele auf, wie Vorrat und Platz hergeben. */
    SIMCORE_CMD_RECRUIT = 17
} simcore_command_t;

/* Raumarten der Siedlung. Maße und Kosten setzt der Kern durch; die Anzeige
   liest sie über die Read-Views, nicht aus einer eigenen Tabelle. */
typedef enum {
    SIMCORE_ROOM_HOUSE = 0,
    SIMCORE_ROOM_FIELD = 1,
    SIMCORE_ROOM_WORKSHOP = 2,
    SIMCORE_ROOM_STORAGE = 3,
    SIMCORE_ROOM_ROAD = 4,
    SIMCORE_ROOM_TYPE_COUNT = 5
} simcore_room_type_t;

typedef enum {
    SIMCORE_RES_BRANCH = 0,
    SIMCORE_RES_WOOD_LOG = 1,
    SIMCORE_RES_STONE = 2,
    SIMCORE_RES_FLINT = 3,
    SIMCORE_RES_BERRY = 4,
    SIMCORE_RES_FIBER = 5,
    SIMCORE_RES_GRAIN = 6,
    SIMCORE_RES_IRON_ORE = 7,
    SIMCORE_RES_CHARCOAL = 8,
    SIMCORE_RES_IRON_BAR = 9,
    SIMCORE_RES_COAL = 10,
    SIMCORE_RES_WHEEL = 11,
    SIMCORE_RES_GEARS = 12,
    SIMCORE_RES_COIN = 13,
    SIMCORE_RES_STONE_AXE = 14,
    SIMCORE_RES_STONE_PICK = 15,
    SIMCORE_RES_HOE = 16,
    SIMCORE_RES_ANVIL = 17,
    SIMCORE_RES_PLOW = 18,
    SIMCORE_RES_CLOTH = 19,
    SIMCORE_RES_CART = 20,
    SIMCORE_RES_WATERMILL = 21,
    SIMCORE_RES_SIMPLE_MECHANISM = 22,
    SIMCORE_RES_COUNT = 23
} simcore_resource_t;

typedef enum {
    SIMCORE_SITE_TREE = 0,
    SIMCORE_SITE_STONE_SCATTER = 1,
    SIMCORE_SITE_BUSH = 2,
    SIMCORE_SITE_ORE_NODE = 3,
    SIMCORE_SITE_COAL_NODE = 4,
    SIMCORE_SITE_CLEAR_GROUND = 5,
    SIMCORE_SITE_FIELD = 6,
    SIMCORE_SITE_FIREPIT = 7,
    SIMCORE_SITE_STORE_TENT = 8,
    SIMCORE_SITE_FORGE = 9,
    SIMCORE_SITE_ENGINEERING_SHOP = 10,
    SIMCORE_SITE_TYPE_COUNT = 11
} simcore_site_type_t;

/* Wer eine Region hält. Drei Völker entstehen in der Vorgeschichte, die eigene
   Siedlung kommt in freiem Land zwischen ihnen an. */
typedef enum {
    SIMCORE_FACTION_NEUTRAL = 0,
    SIMCORE_FACTION_PLAYER = 1,
    SIMCORE_FACTION_CROWN = 2,
    SIMCORE_FACTION_HAVEN = 3,
    SIMCORE_FACTION_MARCH = 4,
    SIMCORE_FACTION_COUNT = 5
} simcore_faction_t;

/* Vorgeschichte: so viele Jahre werden vor dem Spielstart simuliert. */
#define SIMCORE_HISTORY_YEARS 60
#define SIMCORE_HISTORY_SLOTS 12

typedef enum {
    SIMCORE_HISTORY_FOUNDING = 0,
    SIMCORE_HISTORY_WAR = 1,
    SIMCORE_HISTORY_COLLAPSE = 2,
    SIMCORE_HISTORY_SECESSION = 3,
    SIMCORE_HISTORY_ARRIVAL = 4,
    SIMCORE_HISTORY_KINDS = 5
} simcore_history_kind_t;

/* Geländeart einer Region. Die Darstellung wählt danach ihre Kachel. */
typedef enum {
    SIMCORE_TERRAIN_PLAIN = 0,
    SIMCORE_TERRAIN_FOREST = 1,
    SIMCORE_TERRAIN_HILLS = 2,
    SIMCORE_TERRAIN_MOUNTAIN = 3,
    SIMCORE_TERRAIN_COAST = 4,
    SIMCORE_TERRAIN_WETLAND = 5,
    SIMCORE_TERRAIN_COUNT = 6
} simcore_terrain_t;

typedef enum {
    SIMCORE_CLIMATE_WARM = 0,
    SIMCORE_CLIMATE_TEMPERATE = 1,
    SIMCORE_CLIMATE_COLD = 2,
    SIMCORE_CLIMATE_COUNT = 3
} simcore_climate_t;

typedef enum {
    SIMCORE_EVENT_WEATHER = 0,
    SIMCORE_EVENT_GROWTH = 1,
    SIMCORE_EVENT_RAID = 2,
    SIMCORE_EVENT_HAVEN = 3,
    SIMCORE_EVENT_KINDS = 4
} simcore_event_kind_t;

typedef struct {
    uint32_t id;
    int32_t col;
    int32_t row;
    int32_t climate;
    int32_t terrain;
    int32_t wood;
    int32_t stone;
    int32_t ore;
    int32_t food;
    uint32_t population;
    uint32_t garrison;
    int32_t faction;
    int32_t claim_cost;
    int32_t neighbour_of_player;
    /* Siedlungen des Volkes und seine Herkunft aus der Vorgeschichte. */
    int32_t sites;
} simcore_region_view_t;

typedef struct {
    int32_t year;
    int32_t kind;
    int32_t region;
    int32_t faction;
} simcore_history_view_t;

typedef struct {
    uint32_t id;
    int32_t from;
    int32_t to;
    int32_t progress;
} simcore_caravan_view_t;

typedef struct {
    int64_t tick;
    int32_t kind;
    int32_t region;
} simcore_event_view_t;

typedef struct {
    simcore_command_t cmd;
    int64_t arg1;
    int64_t arg2;
    int64_t arg3;
    int64_t arg4;
} simcore_command_t_payload;

/* Tagesregel: ticks_per_day > 0 ist Pflicht. food_per_day_milli ist die
   Tagesration je Vorratssite, 0 schaltet die Mahlzeit ab. */
typedef struct {
    uint64_t seed;
    int32_t tick_length;
    int32_t ticks_per_day;
    int64_t food_per_day_milli;
    int32_t food_resource;
    /* Bedürfnisse: Ration je Person, Anstieg pro Tag, Schwellen 0..1000. */
    int64_t citizen_ration_milli;
    int32_t hunger_per_day;
    int32_t rest_per_day;
    int32_t eat_threshold;
    int32_t rest_threshold;
} simcore_config_t;

/* Handlung eines Bürgers. Der Kern entscheidet sie aus dem Zustand,
   die Darstellung liest sie nur. */
typedef enum {
    SIMCORE_CITIZEN_WORK = 0,
    SIMCORE_CITIZEN_TO_FOOD = 1,
    SIMCORE_CITIZEN_EATING = 2,
    SIMCORE_CITIZEN_TO_REST = 3,
    SIMCORE_CITIZEN_RESTING = 4,
    SIMCORE_CITIZEN_BLOCKED = 5
} simcore_citizen_action_t;

typedef struct {
    uint32_t id;
    int32_t hunger;
    int32_t rest;
    int32_t action;
    int32_t ticks_left;
    int32_t work_progress;
    uint32_t work_cycles;
    /* Arbeitsplatz am Ort: Kennung einer Sammelstätte, 0 heißt ohne Arbeit. */
    uint32_t workplace;
    /* Rezept, das an diesem Arbeitsplatz läuft; 0 heißt Rohstoffladung. */
    uint32_t work_recipe;
} simcore_citizen_view_t;

simcore_result_t simcore_create(simcore_world_t **out_world);
simcore_result_t simcore_destroy(simcore_world_t *world);
simcore_result_t simcore_init(simcore_world_t *world, const simcore_config_t *cfg);
simcore_result_t simcore_dispatch(simcore_world_t *world, const simcore_command_t_payload *cmd);
simcore_result_t simcore_tick(simcore_world_t *world, int32_t count);
simcore_result_t simcore_get_tick(const simcore_world_t *world, int64_t *out_tick);
simcore_result_t simcore_get_day(const simcore_world_t *world, int64_t *out_day);
simcore_result_t simcore_get_hunger_events(const simcore_world_t *world, uint32_t *out_events);
/* Vorratslage als Lesart des Zustands: vier Stufen vor dem Tod, dazu Tote und
   Ankünfte. Kein zweiter Speicher, alles aus Lager, Hunger und Bilanz. */
typedef struct {
    int32_t level;          /* 0 ruhig, 1 knapp, 2 Hunger, 3 Schwäche, 4 Sterben */
    int64_t missing_milli;  /* fehlende Tagesration, 0 wenn gedeckt */
    uint32_t hungry;        /* Personen ab Essensschwelle */
    uint32_t critical;      /* Personen ab 900 von 1000 */
    uint32_t citizens;
    uint32_t deaths;
    uint32_t arrivals;
} simcore_provisions_view_t;

simcore_result_t simcore_get_provisions(const simcore_world_t *world, simcore_provisions_view_t *out_view);
/* Zuwanderung: was heute aufgenommen würde und was eine Person kostet. */
simcore_result_t simcore_plan_recruit(const simcore_world_t *world, uint32_t *out_possible,
                                      int64_t *out_ration_milli);
simcore_result_t simcore_recruit(simcore_world_t *world, uint32_t requested,
                                 uint32_t *out_arrived);

/* Druck der Welt: Expansion und Zurückbleiben. Beides ist eine Lesart aus
   Regionen, Bürgern und Tagen — kein zweiter Speicher, keine eigene Regel. */
typedef struct {
    int32_t expansion_level;   /* 0 ruhig, 1 spürbar, 2 hoch, 3 überdehnt */
    int32_t stagnation_level;  /* 0 ruhig, 1 spürbar, 2 hoch, 3 kritisch */
    int32_t claims;            /* eigene Regionen außer der Heimat */
    int32_t open_neighbours;   /* erreichbare, noch fremde Nachbarn */
    int32_t threat;            /* Garnison der Mächte rings um das Eigene */
    int32_t defense;           /* Bürger plus zwei je eigener Region */
    int32_t idle_days;         /* Tage ohne neue Region */
    int64_t supply_milli;      /* Tagesration für die eigenen Regionen */
} simcore_pressure_view_t;

simcore_result_t simcore_get_pressure(const simcore_world_t *world, simcore_pressure_view_t *out_view);

/* Spielstand aus Sicht der Siedlung. Eroberung ist das einzige Ende. */
typedef enum {
    SIMCORE_STATUS_PLAYING = 0,
    SIMCORE_STATUS_CONQUERED = 1
} simcore_status_t;

typedef struct {
    int32_t status;    /* simcore_status_t */
    int32_t faction;   /* wer die Heimat hält, wenn erobert */
} simcore_status_view_t;

simcore_result_t simcore_get_status(const simcore_world_t *world, simcore_status_view_t *out_view);
simcore_result_t simcore_get_citizen_count(const simcore_world_t *world, uint32_t *out_count);
simcore_result_t simcore_get_citizen(const simcore_world_t *world, uint32_t index, simcore_citizen_view_t *out_view);
simcore_result_t simcore_get_resource(const simcore_world_t *world, simcore_resource_t res, int64_t *out_amount);
simcore_result_t simcore_get_site_resource(const simcore_world_t *world, uint32_t site_id, simcore_resource_t res, int64_t *out_amount);
simcore_result_t simcore_get_site_info(const simcore_world_t *world, uint32_t site_id, uint32_t *out_type, int32_t *out_x, int32_t *out_y);
simcore_result_t simcore_get_site_count(const simcore_world_t *world, uint32_t *out_count);
simcore_result_t simcore_get_hash(const simcore_world_t *world, uint8_t out_hash[32]);
simcore_result_t simcore_save_size(const simcore_world_t *world, size_t *out_size);
simcore_result_t simcore_save(const simcore_world_t *world, uint8_t *buffer, size_t buffer_size);
simcore_result_t simcore_load(simcore_world_t *world, const uint8_t *buffer, size_t buffer_size);
simcore_result_t simcore_sha256(const uint8_t *data, size_t len, uint8_t out_hash[32]);

/* Weltkarte: feste Regionen, Karawanen aus dem Tick, Ereignisse aus dem Kalender.
   Lesemodell; geändert wird nur der Besitz, und zwar über CLAIM_REGION. */
simcore_result_t simcore_get_region_count(const simcore_world_t *world, uint32_t *out_count);
simcore_result_t simcore_get_region(const simcore_world_t *world, uint32_t index, simcore_region_view_t *out_view);
simcore_result_t simcore_get_home_region(const simcore_world_t *world, uint32_t *out_region);
simcore_result_t simcore_get_claim_count(const simcore_world_t *world, uint32_t *out_count);
simcore_result_t simcore_get_caravan_count(const simcore_world_t *world, uint32_t *out_count);
simcore_result_t simcore_get_caravan(const simcore_world_t *world, uint32_t index, simcore_caravan_view_t *out_view);
simcore_result_t simcore_get_event_count(const simcore_world_t *world, uint32_t *out_count);
simcore_result_t simcore_get_event(const simcore_world_t *world, uint32_t index, simcore_event_view_t *out_view);
simcore_result_t simcore_claim_region(simcore_world_t *world, uint32_t region_id);
/* Vorgeschichte: Jahre, Ereignisse und wer am Ende wo siedelt. */
simcore_result_t simcore_get_history_year(const simcore_world_t *world, int32_t *out_year);
simcore_result_t simcore_get_history_count(const simcore_world_t *world, uint32_t *out_count);
simcore_result_t simcore_get_history(const simcore_world_t *world, uint32_t index, simcore_history_view_t *out_view);
/* Siedlung: Räume auf dem Bauraster. Belegt wird je Feld, nicht je Raum. */
typedef struct {
    uint32_t id;
    int32_t type;
    int32_t col;
    int32_t row;
    int32_t width;
    int32_t height;
} simcore_room_view_t;

/* Maße und Kosten je Raumtyp. Die Preise stehen im Kern, nicht in der Anzeige. */
typedef struct {
    int32_t type;
    int32_t width;
    int32_t height;
    int32_t cost_branch;
    int32_t cost_stone;
} simcore_room_type_view_t;

simcore_result_t simcore_get_room_type(int32_t type, simcore_room_type_view_t *out_view);
/* Trockenlauf derselben Regel, die das Bauen durchsetzt: ändert nichts,
   liefert nur den Grund und die Kosten. Die Anzeige ratet damit nicht. */
simcore_result_t simcore_plan_room(const simcore_world_t *world, int32_t type,
                                   int32_t col, int32_t row,
                                   int32_t *out_branch, int32_t *out_stone);
simcore_result_t simcore_build_room(simcore_world_t *world, uint32_t room_id,
                                    int32_t type, int32_t col, int32_t row);
simcore_result_t simcore_get_room_count(const simcore_world_t *world, uint32_t *out_count);
simcore_result_t simcore_get_room(const simcore_world_t *world, uint32_t index,
                                  simcore_room_view_t *out_view);
/* Prüfhaken: ist das Feld belegt? OK heißt belegt, ROOM_BLOCKED heißt frei. */
simcore_result_t simcore_room_occupied(const simcore_world_t *world, int32_t col, int32_t row);
/* Arbeit am Ort: die Person trägt je abgeschlossenem Arbeitszyklus eine Ladung
   der Stätte ins Lager. Ohne Arbeitsplatz entsteht kein Ertrag. */
simcore_result_t simcore_assign_workplace(simcore_world_t *world, uint32_t citizen_id,
                                          uint32_t site_id);
/* Rezepte gehören zum Inhalt, nicht zum Weltzustand: der Host meldet sie aus
   content/recipes.json an. Ort, Werkzeug, Material und Ergebnis stehen hier. */
typedef struct {
    uint32_t id;
    int32_t site_type;
    int32_t tool;          /* Werkzeugressource im Lager, -1 heißt ohne */
    int32_t input;         /* Material aus dem Lager, -1 heißt ohne */
    int64_t input_amount;
    int32_t output;        /* Ergebnisressource, die ins Lager geht */
    int64_t output_amount;
    /* Domäne, in die Arbeit an diesem Rezept Wissen schreibt; 0 heißt keine. */
    int32_t domain;
} simcore_recipe_t;

simcore_result_t simcore_define_recipe(simcore_world_t *world, const simcore_recipe_t *recipe);
simcore_result_t simcore_assign_recipe(simcore_world_t *world, uint32_t citizen_id,
                                       uint32_t recipe_id);

/* Wissen und Erkenntnis: ein gemeinsamer Pool je Domäne, kein Forschungsbaum
   und keine persönlichen Punkte. Der Host meldet die Kandidaten aus
   content/discoveries.json an; erkannt wird im Kern am Tageswechsel. */
#define SIMCORE_DOMAIN_COUNT 10
#define SIMCORE_MAX_DISCOVERIES 8
typedef enum {
    SIMCORE_DOMAIN_NONE = 0,
    SIMCORE_DOMAIN_FORAGING = 1,
    SIMCORE_DOMAIN_FARMING = 2,
    SIMCORE_DOMAIN_EXTRACTION = 3,
    SIMCORE_DOMAIN_SMITHING = 4,
    SIMCORE_DOMAIN_MECHANICS = 5,
    SIMCORE_DOMAIN_CRAFTING = 6,
    SIMCORE_DOMAIN_BUILDING = 7,
    SIMCORE_DOMAIN_HAULING = 8,
    SIMCORE_DOMAIN_CARE = 9,
    SIMCORE_DOMAIN_ADMINISTRATION = 10
} simcore_domain_t;

typedef struct {
    uint32_t id;
    int32_t domain;
    int64_t threshold;        /* Pool, ab dem der Kandidat in den Wurf kommt */
    int64_t half_saturation;  /* Pool, bei dem die Chance die Hälfte erreicht */
    uint32_t requires;        /* Kennung, die vorher erkannt sein muss; 0 keine */
    int32_t input;            /* Material für den Versuch, -1 heißt ohne */
    int64_t input_amount;
} simcore_discovery_t;

simcore_result_t simcore_define_discovery(simcore_world_t *world,
                                          const simcore_discovery_t *discovery);

typedef struct {
    int64_t pools[SIMCORE_DOMAIN_COUNT];
    uint32_t candidates;
    uint32_t known;
    uint32_t events;
    uint32_t last;
} simcore_knowledge_view_t;

simcore_result_t simcore_get_knowledge(const simcore_world_t *world,
                                       simcore_knowledge_view_t *out_view);

typedef struct {
    uint32_t id;
    int32_t domain;
    int64_t pool;
    int64_t threshold;
    int64_t probability_milli;
    uint32_t requires;
    int32_t known;
} simcore_discovery_view_t;

simcore_result_t simcore_get_discovery(const simcore_world_t *world, uint32_t index,
                                       simcore_discovery_view_t *out_view);
/* Auswahl für die Anzeige: dieselbe Kennung, die Touch und Maus schicken. */

simcore_result_t simcore_select_citizen(simcore_world_t *world, uint32_t citizen_id);
simcore_result_t simcore_get_selected_citizen(const simcore_world_t *world, uint32_t *out_id);
simcore_fixed_t simcore_fixed_from_int(int64_t value);
simcore_fixed_t simcore_fixed_mul(simcore_fixed_t a, simcore_fixed_t b);
int64_t simcore_fixed_to_int(simcore_fixed_t value);

/* Geschosse: eigener Kopf, damit dieser Kopf lesbar bleibt. */
#include "simcore_projectile.h"

#ifdef __cplusplus
}
#endif
#endif
