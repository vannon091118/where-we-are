#ifndef SIMCORE_VIEWS_H
#define SIMCORE_VIEWS_H
#ifdef __cplusplus
extern "C" {
#endif
#include "simcore_types.h"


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
    /* Physische Arbeitskraft des Bürgers (M0): maximal kraft die er aufwenden
       darf, verbleibende Ausdauer und aktuelle Ermüdung in Milli-Einheiten. */
    int32_t strength_milli;
    int32_t stamina_milli;
    int32_t fatigue_milli;
} simcore_citizen_view_t;
/* Ein Jahr der Langzeit-Welt als Prüfsatz. `chain` verkettet die Sätze; die
   Summe der Zähler muss zur Bilanz des Laufs passen. */
typedef struct {
    int32_t year;
    uint32_t population;
    int32_t dominant;
    uint32_t factions_alive;
    uint32_t wars;
    uint32_t conquests;
    uint32_t secessions;
    uint32_t foundings;
    uint32_t settlements;
    uint32_t migrations;
    uint32_t trades;
    uint32_t disasters;
    uint32_t extinctions;
    /* Globale Weltlagen und ihre Folgen: Weltlagen, geraubte Vorräte,
       zerstörte Nahrung. Sie sind Teil des Jahres, nicht der Anzeige. */
    uint32_t world_events;
    uint32_t war_loot;
    uint32_t war_damage;
    uint32_t hungry_wars;
    uint64_t region_hash;
    uint64_t chain;
} simcore_longterm_record_t;

/* Langzeit-Welt: Bilanz eines Jahreslaufs. Die Zahlen sind Lesart des
   Regionenzustands, kein zweiter Speicher. `regions` ist je Fraktion gezählt. */
typedef struct {
    int32_t start_year;
    int32_t end_year;
    uint32_t modules;
    uint32_t wars;
    uint32_t conquests;
    uint32_t secessions;
    uint32_t foundings;
    uint32_t settlements;
    uint32_t migrations;
    uint32_t trades;
    uint32_t disasters;
    uint32_t extinctions;
    uint32_t world_events;
    uint32_t war_loot;
    uint32_t war_damage;
    uint32_t hungry_wars;
    uint32_t population_start;
    uint32_t population_end;
    uint32_t regions[SIMCORE_FACTION_COUNT];
    int32_t dominant;
    uint32_t factions_alive;
    /* Prüfpfad: Jahre, Regionen-Jahre und ausgeführte Modul-Jahre. */
    uint32_t years_run;
    uint32_t region_years;
    uint32_t module_years;
    uint64_t trace_digest;
} simcore_longterm_view_t;

/* Eigenständige Arbeitssuche: Weltlage und Fraktionstendenz als Lesart. */
typedef struct {
    int32_t enabled;    /* 1, wenn die Arbeitssuche läuft */
    int32_t tendency;   /* gesetzte Tendenz; 0 heißt aus der Welt gelesen */
    int32_t resolved;   /* angewandte Tendenz: 0 Ausgleich, 2..4 Volk */
    uint32_t decisions; /* Arbeitsentscheidungen seit dem Einschalten */
    uint32_t switches;  /* Wechsel des Arbeitsplatzes darunter */
    uint32_t idle;      /* Entscheidungen ohne freie Stätte */
    uint32_t unemployed;/* Personen ohne Arbeitsplatz, jetzt */
} simcore_npc_view_t;

typedef struct {
    int32_t level;          /* 0 ruhig, 1 knapp, 2 Hunger, 3 Schwäche, 4 Sterben */
    int64_t missing_milli;  /* fehlende Tagesration, 0 wenn gedeckt */
    int64_t fed_milli;      /* seit dem letzten Tageswechsel gezahlte Mahlzeiten */
    uint32_t hungry;        /* Personen ab Essensschwelle */
    uint32_t critical;      /* Personen ab 900 von 1000 */
    uint32_t citizens;
    uint32_t deaths;
    uint32_t arrivals;
} simcore_provisions_view_t;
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

/* Der Zug einer Fremdmacht auf der Weltkarte. Position, Zustand und Ankunftstag
   folgen aus Karte und Tag; gesetzt ist nur die Zahl der Wachen. */
typedef enum {
    SIMCORE_THREAT_NEUTRAL = 0,
    SIMCORE_THREAT_MARCH = 1,
    SIMCORE_THREAT_ARRIVED = 2,
    SIMCORE_THREAT_HELD = 3,
    /* Angeschlossen: der Zug ist gegen Tribut umgekehrt. Der Frieden gilt für
       diese eine Welle. */
    SIMCORE_THREAT_TRIBUTE = 4
} simcore_threat_state_t;

typedef struct {
    int32_t active;      /* 0 solange der Zug noch nicht losgezogen ist */
    int32_t state;       /* simcore_threat_state_t */
    int32_t wave;        /* 1, 2, 3 ... */
    int32_t faction;     /* wer marschiert */
    int32_t region;      /* wo der Zug heute steht */
    int32_t from;        /* wo er losgezogen ist */
    int32_t target;      /* die eigene Heimatregion */
    int32_t distance;    /* Schritte bis zur Heimat */
    int32_t travelled;   /* heute zurückgelegte Schritte */
    int32_t arrives_day; /* Tag, an dem er ankommt */
    int32_t strength;    /* Y: Bürger, die ohne Abwehr sterben */
    int32_t archers;     /* zugewiesene Wachen */
    int32_t losses;      /* was nach Abwehr noch stirbt */
    int32_t price;       /* Tribut für einen Anschluss, in Lagermengen */
    int32_t paid;        /* bisher gezahlter Tribut, dieselbe Einheit */
    int32_t period_days; /* Abstand der Wellen: der nächste Zug kommt so viel später */
} simcore_threat_view_t;

/* Spielstand aus Sicht der Siedlung. Eroberung ist ein Zustand, kein Ende;
   die Sandbox endet nur, wenn kein Bewohner mehr lebt. */
typedef enum {
    SIMCORE_STATUS_PLAYING = 0,
    SIMCORE_STATUS_CONQUERED = 1
} simcore_status_t;

typedef struct {
    int32_t status;    /* simcore_status_t: Besatzung, kein Spielende */
    int32_t faction;   /* wer die Heimat hält, wenn besetzt */
    int32_t game_over; /* 1 nur, wenn kein Bewohner mehr lebt */
} simcore_status_view_t;
/* Siedlung: Räume auf dem Bauraster. Belegt wird je Feld, nicht je Raum. */
/* Geländekarte der Siedlungsregion. `cells` zeigt auf den Weltzustand und
   bleibt gültig, solange die Welt lebt; die Anzeige kopiert nicht. */
typedef struct {
    int32_t width;
    int32_t height;
    int32_t version;
    int32_t settlement_x;
    int32_t settlement_y;
    uint32_t cell_count;
    const uint8_t *cells;
} simcore_field_view_t;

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
    /* Erkenntnis, die das Rezept freischaltet; 0 heißt ohne Voraussetzung. */
    uint32_t requires_discovery;
} simcore_recipe_t;

/* Können und Freischaltung als Lesart: die Seite fragt je Rezept, ob es frei
   ist und wie gut die Siedlung es beherrscht. */
typedef struct {
    uint32_t id;
    int32_t domain;
    int32_t skill;         /* Können der Siedlung in der Domäne, 0..100 */
    int32_t ability;       /* Können plus Beitrag des Pools */
    int32_t unlocked;      /* 1, wenn die Voraussetzung erkannt ist */
    uint32_t requires;     /* Erkenntnis, die freischaltet; 0 keine */
} simcore_recipe_view_t;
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

typedef struct {
    int64_t pools[SIMCORE_DOMAIN_COUNT];
    /* Können der Siedlung je Domäne: 0..100, wächst nur aus Arbeit. */
    int32_t skill[SIMCORE_DOMAIN_COUNT];
    uint32_t candidates;
    uint32_t known;
    uint32_t events;
    uint32_t last;
} simcore_knowledge_view_t;

typedef struct {
    uint32_t id;
    int32_t domain;
    int64_t pool;
    int64_t threshold;
    int64_t probability_milli;
    uint32_t requires;
    int32_t known;
} simcore_discovery_view_t;

/* Ressourcen-Physik (M0): Masse, Volumen und Dichte einer Ressource. Nicht
   gespeichert, wird vom Host nach content/resources.json angemeldet, wie
   Rezepte. Dichte ist abgeleitet (kgMilli / literMilli) und steht im View. */
typedef struct {
    uint32_t id;
    int64_t mass_milli;     /* Masse in Milligramm (kgMilli * 1_000_000) */
    int64_t volume_milli;   /* Volumen in Millilitern (literMilli * 1_000_000) */
    int64_t density_milli;  /* Dichte in Milligramm pro Milliliter */
} simcore_resource_phys_t;

#ifdef __cplusplus
}
#endif

/* Ein Regionen-Satz desselben Jahres. `population_start` und
   `resources_start` sind der Stand vor der ersten Jahresregel;
   `population_cause` und `resources_cause` sind die tatsaechlich gebuchten
   Aenderungen je Ursache. Es gilt ohne Rest:
   start + Summe(cause) == ende. Die Ressourcenreihenfolge ist
   SIMCORE_LONGTERM_REGION_RESOURCES. */
typedef struct {
    int32_t year;
    uint32_t region;
    int32_t faction_start;
    int32_t faction_end;
    uint32_t population_start;
    uint32_t population_end;
    int32_t resources_start[SIMCORE_LONGTERM_REGION_RESOURCES];
    int32_t resources_end[SIMCORE_LONGTERM_REGION_RESOURCES];
    uint32_t sites_start;
    uint32_t sites_end;
    uint32_t garrison_start;
    uint32_t garrison_end;
    int32_t population_cause[SIMCORE_LONGTERM_CAUSE_COUNT];
    int32_t resources_cause[SIMCORE_LONGTERM_CAUSE_COUNT]
                           [SIMCORE_LONGTERM_REGION_RESOURCES];
} simcore_longterm_region_record_t;

/* Ein einzelner Krieg zwischen zwei Regionen. Die Werte sind die tatsächlich
   gebuchten Differenzen; der Extrempfad bucht ohne stille 0-Klemme, der
   Standardpfad behält seine bisherigen Grenzen. `strong` ist die Seite mit
   der größeren Bevölkerung vor dem Krieg, nicht eine moralische Bewertung. */
typedef struct {
    int32_t year;
    uint32_t strong_region;
    uint32_t weak_region;
    int32_t strong_faction;
    int32_t weak_faction;
    uint32_t strong_population_start;
    uint32_t strong_population_end;
    uint32_t weak_population_start;
    uint32_t weak_population_end;
    int32_t strong_food_start;
    int32_t strong_food_end;
    int32_t weak_food_start;
    int32_t weak_food_end;
    int32_t strong_population_war;
    int32_t weak_population_war;
    int32_t strong_food_loot;
    int32_t weak_food_loot;
    int32_t strong_food_damage;
    int32_t weak_food_damage;
} simcore_longterm_war_record_t;

#endif /* SIMCORE_VIEWS_H */
