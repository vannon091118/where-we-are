#ifndef SIMCORE_TYPES_H
#define SIMCORE_TYPES_H
#ifdef __cplusplus
extern "C" {
#endif
#include <stddef.h>
#include <stdint.h>

#define SIMCORE_MAX_SITES 32
#define SIMCORE_MAX_CITIZENS 192
#define SIMCORE_MAX_RECIPES 21
/* Weltkarte: feste Regionen in einem Raster. Die Zahl ist Teil des Vertrags. */
#define SIMCORE_MAX_REGIONS 12
#define SIMCORE_REGION_COLS 4
#define SIMCORE_REGION_ROWS 3
/* Siedlungen je Region: dieselbe Zahl fuer Vorgeschichte und Langzeit. */
#define SIMCORE_REGION_MAX_SITES 4
/* Bauraster einer Region: ebenso Teil des Vertrags wie die Kartenmaße. */
#define SIMCORE_MAX_ROOMS 48
#define SIMCORE_REGION_FIELD_COLS 128
#define SIMCORE_REGION_FIELD_ROWS 80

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
    SIMCORE_ERR_DISCOVERY_NOT_FOUND = -28,
    /* Das Rezept braucht eine Erkenntnis, die die Siedlung noch nicht hat. */
    SIMCORE_ERR_RECIPE_LOCKED = -29,
    /* Kein Zug unterwegs: es gibt nichts, was sich abkaufen ließe. */
    SIMCORE_ERR_NO_RAID = -30,
    /* Ohne Lager gibt es nichts, woraus der Tribut bezahlt werden könnte. */
    SIMCORE_ERR_NO_STORE = -31,
    /* Stätte außerhalb der Region oder überlappt eine andere Stätte. */
    SIMCORE_ERR_SITE_BLOCKED = -32,
    /* Die Last ist zu schwer für die Kraft der Person: die Order schlägt fehl. */
    SIMCORE_ERR_TOO_HEAVY = -33,
    /* Die Ausdauer reicht nicht für die Anstrengung: die Order schlägt fehl. */
    SIMCORE_ERR_TOO_TIRED = -34,
    /* Zwischen Start und Ziel gibt es keinen begehbaren Weg. */
    SIMCORE_ERR_NO_PATH = -35
} simcore_result_t;

typedef struct simcore_world simcore_world_t;
typedef int64_t simcore_fixed_t;

typedef struct {
    uint32_t citizen_id;
    int32_t resource;
    int64_t amount;
} simcore_cargo_t;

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
    SIMCORE_CMD_RECRUIT = 17,
    /* Wachen setzen: arg1 ist die Zahl der Bürger, die Wache halten. Der Kern
       löst dafür so viele Bürger von ihrer Arbeit, wie neu dazukommen; wer
       nicht arbeitet, kann Wache halten. Die Zahl ist Weltzustand und
       überlebt das Laden. */
    SIMCORE_CMD_SET_WATCH = 18,
    /* Anschluss kaufen: der laufende Zug kehrt um und fordert an diesem Tag
       keine Toten, dafür zahlt die Siedlung Tribut aus dem Lager. Der Frieden
       gilt für diese eine Welle; die nächste zieht wieder los. */
    SIMCORE_CMD_MAKE_PEACE = 19,
    /* Ressourcen-Physik anmelden: Masse, Volumen und Dichte einer Ressource
       (M0). Nicht gespeichert, wird vom Host nach content/resources.json
       angemeldet, wie Rezepte. */
    SIMCORE_CMD_DEFINE_RESOURCE = 20,
    /* Einzelarbeit: eine Person versucht, eine Last an einer Stätte zu bewegen
       (lift/carry/push/pull). Der Kern rechnet Kraft aus Masse, Reibung und
       Grund und prüft, ob die Person stark und ausdauernd genug ist.
       Eine überlastete Order schlägt fehl statt still weiterzurechnen. */
    SIMCORE_CMD_WORK_ORDER = 21,
    /* Gemeinsame Arbeit: mehrere Bürger bewegen gemeinsam eine Last. Die
       Kräfte addieren sich, Werkzeuge senken den Kraftbedarf, Ermüdung wird
       auf alle Arbeiter verteilt. Ein fehlgeschlagener Versuch bucht nichts. */
    SIMCORE_CMD_SHARED_WORK = 22,
    /* Eigenständige Arbeitssuche: arg1 schaltet sie ein (1) oder aus (0),
       arg2 setzt die Fraktionstendenz (0 heißt aus der Welt gelesen). Der
       Befehl ist Führung wie ASSIGN_WORK, kein Seeding. */
    SIMCORE_CMD_SET_NPC_POLICY = 23,
    /* Stätte aufziehen: arg1 ist die Stätte, die bebaut wird. Aus freiem Boden
       wird die Schmiede; der Kern prüft Bauplatz, Lager und Kosten und bucht
       sie ab. Kein Effekt-Handling, keine zweite Wahrheit im Host. */
    SIMCORE_CMD_RAISE_SITE = 24
} simcore_command_t;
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
typedef enum {
    SIMCORE_FACTION_NEUTRAL = 0,
    SIMCORE_FACTION_PLAYER = 1,
    SIMCORE_FACTION_CROWN = 2,
    SIMCORE_FACTION_HAVEN = 3,
    SIMCORE_FACTION_MARCH = 4,
    SIMCORE_FACTION_COUNT = 5
} simcore_faction_t;

/* Überfall: der erste Tag, der Abstand der Wellen und die Stärke Y. Jede Welle
   ist einen Bürger stärker, bis zur Kappe; eine wachsende Siedlung wächst mit,
   der Zug bleibt aber bezwingbar. */
#define SIMCORE_RAID_FIRST_DAY 3
#define SIMCORE_RAID_PERIOD_DAYS 10
#define SIMCORE_RAID_BASE_STRENGTH 4
#define SIMCORE_RAID_GAIN 1
#define SIMCORE_RAID_MAX_STRENGTH 9

/* Tribut für einen Anschluss: der Preis steigt mit jeder Welle, damit ein
   Aufschub nicht billiger wird als das Aufrüsten. Die Zahlen sind Mengen im
   Lager, dieselbe Einheit wie die Steinkosten eines Anspruchs. */
#define SIMCORE_TRIBUTE_BASE 30
#define SIMCORE_TRIBUTE_PER_WAVE 10

/* Vorgeschichte: Jahre vor dem Spielstart; 2048 Chronikzeilen im Block RGN3. */
#define SIMCORE_HISTORY_YEARS 60
#define SIMCORE_HISTORY_SLOTS 2048
#define SIMCORE_PREHISTORY_LAST_YEAR (-1)

/* Langzeit-Welt: Jahresmodule auf der Regionsebene. Sie werden sequenziell
   zugeschaltet; jeder Lauf ist reine Rechnung aus Seed, Jahr und Zustand. */
#define SIMCORE_LONGTERM_MAX_YEARS 100000
/* Reihenfolge der vier Vorratsarten im Regions-Trace: Nahrung, Holz, Stein, Erz. */
#define SIMCORE_LONGTERM_REGION_RESOURCES 4
/* Ursachen einer Zustandsänderung. Die Reihenfolge ist Teil des Trace. */
typedef enum {
    SIMCORE_LONGTERM_CAUSE_WORLD_EVENT = 0,
    SIMCORE_LONGTERM_CAUSE_WEATHER = 1,
    SIMCORE_LONGTERM_CAUSE_DISASTER = 2,
    SIMCORE_LONGTERM_CAUSE_NPC = 3,
    SIMCORE_LONGTERM_CAUSE_MIGRATION = 4,
    SIMCORE_LONGTERM_CAUSE_TRADE = 5,
    SIMCORE_LONGTERM_CAUSE_WAR = 6,
    SIMCORE_LONGTERM_CAUSE_WAR_LOOT = 7,
    SIMCORE_LONGTERM_CAUSE_WAR_DAMAGE = 8,
    SIMCORE_LONGTERM_CAUSE_COUNT = 9
} simcore_longterm_cause_t;

typedef enum {
    SIMCORE_LONGTERM_FACTION_EVENTS = 1u << 0,
    SIMCORE_LONGTERM_NPC_ACTIONS = 1u << 1,
    SIMCORE_LONGTERM_CARAVANS = 1u << 2,
    SIMCORE_LONGTERM_ENVIRONMENT = 1u << 3,
    SIMCORE_LONGTERM_ALL = 15u
} simcore_longterm_module_t;

typedef enum {
    SIMCORE_HISTORY_FOUNDING = 0,
    SIMCORE_HISTORY_WAR = 1,
    SIMCORE_HISTORY_COLLAPSE = 2,
    SIMCORE_HISTORY_SECESSION = 3,
    SIMCORE_HISTORY_ARRIVAL = 4,
    SIMCORE_HISTORY_DISASTER = 5,
    SIMCORE_HISTORY_KINDS = 6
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

/* Feldarten der Siedlungsregion. Sie sind Weltzustand (D-72), nicht Anzeige:
   ein Byte je Feld, im Save und im Hash. Die Reihenfolge ist Vertrag; neue
   Arten werden angehängt. */
typedef enum {
    SIMCORE_FIELD_GRASS = 0,
    SIMCORE_FIELD_GRASS_TUFT = 1,
    SIMCORE_FIELD_GRASS_DRY = 2,
    SIMCORE_FIELD_FOREST = 3,
    SIMCORE_FIELD_SAND = 4,
    SIMCORE_FIELD_WATER_SHALLOW = 5,
    SIMCORE_FIELD_WATER_DEEP = 6,
    SIMCORE_FIELD_MOUNTAIN = 7,
    SIMCORE_FIELD_CLIFF_N = 8,
    SIMCORE_FIELD_CLIFF_E = 9,
    SIMCORE_FIELD_CLIFF_S = 10,
    SIMCORE_FIELD_CLIFF_W = 11,
    SIMCORE_FIELD_SHORE_N = 12,
    SIMCORE_FIELD_SHORE_E = 13,
    SIMCORE_FIELD_SHORE_S = 14,
    SIMCORE_FIELD_SHORE_W = 15,
    SIMCORE_FIELD_CLEAR = 16,
    SIMCORE_FIELD_SOIL = 17,
    SIMCORE_FIELD_ROAD_H = 18,
    SIMCORE_FIELD_ROAD_V = 19,
    SIMCORE_FIELD_ROAD_CROSS = 20,
    SIMCORE_FIELD_FORD = 21,
    SIMCORE_FIELD_MUD = 22,
    SIMCORE_FIELD_COUNT = 23
} simcore_field_type_t;

#define SIMCORE_FIELD_VERSION 2
#define SIMCORE_FIELD_SETTLEMENT_X 64
#define SIMCORE_FIELD_SETTLEMENT_Y 40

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
    int32_t aridity;
    int32_t capacity;
} simcore_region_view_t;

/* Tagesertrag einer eigenen Region: der Rohstoff, den die Heimat nicht selbst
   nachzieht, in Lagereinheiten. Die Heimat ist ausgenommen; ihre Staetten erzeugen selbst. */
typedef struct {
    uint32_t region;  /* Kennung der Region, wie in der Karte */
    int32_t resource; /* simcore_resource_t des Ertrags */
    int64_t amount;   /* Menge je Tag, Lagereinheiten */
} simcore_territory_view_t;

#ifdef __cplusplus
}
#endif

#endif /* SIMCORE_TYPES_H */
