#ifndef WORLD_INTERNAL_H
#define WORLD_INTERNAL_H

#include "simcore.h"
#include "world_water.h"

#include "world_save_internal.h"
#include "world_actor_internal.h"

typedef struct {
    uint32_t id;
    uint32_t target;
    int32_t x;
    int32_t y;
    int32_t height;
    int32_t vertical;
    int32_t dir_x;
    int32_t dir_y;
    int32_t ticks_left;
    int32_t ticks;
} simcore_projectile_t;

typedef struct {
    uint32_t id;
    uint32_t type_id;
    int32_t x;
    int32_t y;
    int64_t lots[SIMCORE_RES_COUNT];
    int64_t yield_amount[SIMCORE_RES_COUNT];
    int64_t yield_cap[SIMCORE_RES_COUNT];
} simcore_site_t;

/* Eine Region: Gelände und Reichtümer aus dem Seed, Besitzer durch Expansion. */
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
    uint32_t sites;
} simcore_region_t;

/* Ein Eintrag der Vorgeschichte; abgeleitet aus dem Seed, nicht gespeichert. */
typedef struct {
    int32_t year;
    int32_t kind;
    int32_t region;
    int32_t faction;
} simcore_history_t;

/* Kartenregeln. Karawanen pendeln, Ereignisse laufen alle zwei Spieltage. */
#define SIMCORE_CARAVANS 3u
#define SIMCORE_EVENT_SLOTS 6u
#define SIMCORE_EVENT_PERIOD_DAYS 2
#define CLAIM_STONE_BASE 10u
#define CLAIM_STONE_PER_GARRISON 2u

/* Ein Raum der Siedlung: Rechteck auf dem Bauraster einer Region. */
typedef struct {
    uint32_t id;
    int32_t type;
    int32_t col;
    int32_t row;
    int32_t w;
    int32_t h;
} simcore_room_t;

typedef struct {
    uint32_t id;
    int32_t hunger;
    int32_t rest;
    int32_t action;
    int32_t ticks_left;
    int32_t work_progress;
    uint32_t work_cycles;
    uint32_t accum_hunger;
    uint32_t accum_rest;
    /* Sammelstätte, an der die Person arbeitet; 0 heißt ohne Arbeitsplatz. */
    uint32_t workplace;
    /* Rezept an diesem Arbeitsplatz; 0 heißt Rohstoffladung. */
    uint32_t recipe;
    /* Physische Arbeitskraft (M0): maximal kraft die er aufwenden darf,
       verbleibende Ausdauer und aktuelle Ermüdung in Milli-Einheiten. */
    int32_t strength_milli;
    int32_t stamina_milli;
    int32_t fatigue_milli;
} simcore_citizen_t;

/* Auftrieb und schwimmende Objekte (M4): Dichte, verdrängtes Volumen,
   Schwimm-/Sink-/Treibzustände, Strömung beeinflusst Objekte. Nicht im Save. */
typedef enum {
    BUOYANCY_SINKING = 0,
    BUOYANCY_FLOATING = 1,
    BUOYANCY_DRIFTING = 2
} simcore_buoyancy_state_t;

#define BUOYANCY_MAX_OBJECTS 16u

typedef struct {
    uint32_t id;
    uint32_t resource;
    int32_t x;
    int32_t y;
    int32_t vx;
    int32_t vy;
    int32_t submerged_milli;
    simcore_buoyancy_state_t state;
    uint32_t ticks_alive;
} simcore_buoyancy_object_t;

typedef struct {
    uint32_t count;
    simcore_buoyancy_object_t objects[BUOYANCY_MAX_OBJECTS];
} simcore_buoyancy_t;

uint32_t world_buoyancy_add(simcore_world_t *world, uint32_t resource,
                            int32_t x, int32_t y);
void world_buoyancy_tick(simcore_world_t *world);
const simcore_buoyancy_object_t *world_buoyancy_object(const simcore_world_t *world,
                                                       uint32_t index);

struct simcore_world {
    int           initialized;
    uint64_t      seed;  int64_t tick;  int32_t year;
    uint32_t      site_count;
    int32_t       ticks_per_day;
    int64_t       food_per_day_milli;
    int32_t       food_resource;
    uint32_t      hunger_events;
    /* Seit dem Tageswechsel bezahlte Mahlzeiten; zählen gegen die Tagesration. */
    int64_t       citizens_fed_milli;
    int64_t       citizen_ration_milli;
    /* Zuwachs je Tick als Quotient und Rest; abgeleitet aus Rate und Tageslänge. */
    uint32_t      hunger_steps;
    uint32_t      hunger_remainder;
    uint32_t      rest_steps;
    uint32_t      rest_remainder;
    int32_t       hunger_per_day;
    int32_t       rest_per_day;
    int32_t       eat_threshold;
    int32_t       rest_threshold;
    uint32_t      citizen_count;
    /* Bevölkerungsbilanz: Tote und Zuwanderer; nur bei Bedarf im Save. */
    uint32_t      deaths;
    uint32_t      arrivals;
    /* Wachen: Bürger, die Wache halten; im Save als Wehrblock. */
    uint32_t      archers;
    /* Anschluss: Welle (0 heißt keine) und gezahlter Tribut; beides im Save. */
    uint32_t      peace_wave;
    uint32_t      tribute;
    /* Rezepte aus content/: vom Host angemeldet, nicht Teil des Saves. */
    uint32_t      recipe_count;
    simcore_recipe_t recipes[SIMCORE_MAX_RECIPES];
    /* Ressourcen-Physik (M0): vom Host nach content/resources.json angemeldet,
       nicht Teil des Saves. Eine Zeile je Ressource, Index = numericId. */
    uint32_t      resource_phys_count;
    simcore_resource_phys_t resource_phys[SIMCORE_RES_COUNT];
    /* Neben dem primären Input gebuchte Zusatzmaterialien; der Host meldet sie
       nach content/recipes.json an. Nicht im Save. */
    uint8_t        recipe_extra_count[SIMCORE_MAX_RECIPES];
    int32_t        recipe_extra_input[SIMCORE_MAX_RECIPES][RECIPE_EXTRA_INPUTS];
    int64_t        recipe_extra_amount[SIMCORE_MAX_RECIPES][RECIPE_EXTRA_INPUTS];
    /* Anzeigezustand: ausgewählte Person, nicht im Save und nicht im Hash. */
    uint32_t      selected_citizen;
    /* Arbeitssuche: Schalter und Tendenz gehören dem Host, Zähler sind
       Auswertung; im Save steht nur der gewählte Arbeitsplatz. */
    int32_t       npc_autonomy;
    int32_t       npc_tendency;
    uint32_t      npc_decisions;
    uint32_t      npc_switches;
    uint32_t      npc_idle;
    uint32_t      home_region;
    uint32_t      claim_count;
    simcore_site_t sites[SIMCORE_MAX_SITES];
    simcore_citizen_t citizens[SIMCORE_MAX_CITIZENS];
            uint32_t      room_count;
    /* Feldkarte (D-72): ein Byte je Feld, im Save und im Hash. */
    uint32_t      terrain_version;
    int32_t       terrain_anchor_x;
    int32_t       terrain_anchor_y;
    uint8_t       terrain[SIMCORE_REGION_FIELD_ROWS][SIMCORE_REGION_FIELD_COLS];
    /* Belegung je Feld: abgeleitet aus den Räumen, nie eigenständig gesetzt. */
    uint8_t occupied[SIMCORE_REGION_FIELD_ROWS][SIMCORE_REGION_FIELD_COLS];
    uint8_t wear[SIMCORE_REGION_FIELD_ROWS][SIMCORE_REGION_FIELD_COLS];
    simcore_room_t rooms[SIMCORE_MAX_ROOMS];
    simcore_region_t regions[SIMCORE_MAX_REGIONS];
    /* Wissen: Pool je Domäne; wächst aus Arbeit, wird nie verbraucht. */
    int64_t practice[SIMCORE_DOMAIN_COUNT];
    /* Können je Domäne: wächst mit Zyklen, Kappe 100; Zähler für den Rest. */
    uint8_t skill[SIMCORE_DOMAIN_COUNT];
    uint16_t skill_work[SIMCORE_DOMAIN_COUNT];
    uint8_t discovery_known[SIMCORE_MAX_DISCOVERIES];
    uint32_t known_discoveries;
    uint32_t discovery_events;
    uint32_t last_discovery;
    /* Kandidaten aus content/discoveries.json; vom Host angemeldet, nicht im Save. */
    uint32_t discovery_count;
    simcore_discovery_t discoveries[SIMCORE_MAX_DISCOVERIES];
    simcore_history_t history[SIMCORE_HISTORY_SLOTS];
    uint32_t history_count;
    /* Wasser-Simulation (M3): Wasser-Level pro Zelle. Weltzustand, im Save
       und im Hash. Der next-Puffer wird bei jedem Tick neu berechnet und
       daher nicht gespeichert. */
    simcore_water_t water;
    /* Geschosse im Flug und die Bilanz der Abschüsse. Beides ist Weltzustand:
       es wandert in den Save und in den Hash — aber nur, wenn je geschossen
       wurde. Welten ohne Schuss speichern und hashen wie bisher. */
    uint32_t projectile_count;
    uint32_t projectile_serial;
    uint32_t shots_fired;
    uint32_t shots_hit;
    uint32_t shots_landed;
    uint32_t shots_missed;
    uint32_t last_shot_target;
    int32_t last_shot_result;
    int32_t last_shot_ticks;
    simcore_projectile_t projectiles[SIMCORE_MAX_PROJECTILES];
    /* Auftrieb und schwimmende Objekte (M4): Dichte, verdrängtes Volumen,
       Schwimm-/Sink-/Treibzustände, Strömung beeinflusst Objekte. Nicht im Save. */
    simcore_buoyancy_t buoyancy; simcore_cargo_t cargo[SIMCORE_MAX_CITIZENS];
};

/* Serialization helpers */
void write_u16_le(uint8_t *out, uint16_t value);
uint16_t read_u16_le(const uint8_t *in);
void write_u32_le(uint8_t *out, uint32_t value);
uint32_t read_u32_le(const uint8_t *in);
void write_u64_le(uint8_t *out, uint64_t value);
uint64_t read_u64_le(const uint8_t *in);
void write_i64_le(uint8_t *out, int64_t value);
int64_t read_i64_le(const uint8_t *in);
void write_i32_le(uint8_t *out, int32_t value);
int32_t read_i32_le(const uint8_t *in);

/* World helpers */
simcore_result_t require_world(const simcore_world_t *world);
simcore_site_t *find_site(simcore_world_t *world, uint32_t site_id);
const simcore_site_t *find_site_const(const simcore_world_t *world, uint32_t site_id);
int valid_resource(int64_t resource_id);
size_t serialized_size(uint32_t site_count, uint32_t citizen_count, uint32_t room_count);
size_t serialized_size_version(uint32_t version, uint32_t site_count,
                               uint32_t citizen_count, uint32_t room_count);
uint32_t world_save_version(const simcore_world_t *world);
void world_clear_rooms(simcore_world_t *world);
/* Gelände: erzeugen, Footprint stanzen, Baubarkeit lesen; reine Kernregeln. */
void world_terrain_generate(simcore_world_t *world);
void world_terrain_stamp_site(simcore_world_t *world, int32_t x, int32_t y,
                              int32_t w, int32_t h);
int world_field_buildable(const simcore_world_t *world, int32_t col, int32_t row);
int world_room_cell_walkable(const simcore_world_t *world, int32_t col,
                             int32_t row);
int world_room_house_interior(const simcore_world_t *world, int32_t col,
                              int32_t row);
int world_has_wear(const simcore_world_t *world);
void world_site_span(uint32_t site_type_id, int32_t *out_w, int32_t *out_h);
simcore_result_t world_validate_site_footprint(const simcore_world_t *world,
                                               int32_t x, int32_t y,
                                               int32_t w, int32_t h);
/* Feldblock eines Saves lesen; aeltere Versionen liefern die Defaults. */
simcore_result_t world_load_field_block(const uint8_t *buffer, size_t *position,
                                        uint32_t version,
                                        uint8_t terrain[SIMCORE_REGION_FIELD_ROWS]
                                                      [SIMCORE_REGION_FIELD_COLS],
                                        uint32_t *out_version,
                                        int32_t *out_anchor_x,
                                        int32_t *out_anchor_y);
/* Quotient und Rest der Bedürfnisraten cachen; nach init und load aufrufen. */
void world_cache_need_steps(simcore_world_t *world);
/* Einzige Umrechnung Tick -> Tag; alle Tagesregeln fragen hier. */
int64_t world_day_of_tick(const simcore_world_t *world);
void world_rebuild_occupancy(simcore_world_t *world);
size_t serialize_world(const simcore_world_t *world, uint8_t *out);
simcore_result_t world_compute_hash(const simcore_world_t *world, uint8_t out_hash[32]);

/* Command implementations */
simcore_result_t create_site(simcore_world_t *world, uint32_t site_id, uint32_t site_type_id, int32_t x, int32_t y);
simcore_result_t add_lot(simcore_world_t *world, uint32_t site_id, int64_t resource_id, int64_t amount);
simcore_result_t consume_lot(simcore_world_t *world, uint32_t site_id, int64_t resource_id, int64_t amount);
simcore_result_t transfer_lot(simcore_world_t *world, uint32_t source_id, uint32_t dest_id, int64_t resource_id, int64_t amount);
simcore_result_t set_site_yield(simcore_world_t *world, uint32_t site_id, int64_t resource_id, int64_t amount, int64_t cap);
/* Tagesregel: Mahlzeit der Vorratssites (NEEDS), dann Ertrag der Naturstätten
   (PRODUCTION). Feste Reihenfolge, keine Gleitkommazahl. */
void world_step_day(simcore_world_t *world);
/* Die erste Ressource mit Ertrag oder Bestand einer Stätte; -1 wenn leer.
   Wird von der Bürgerarbeit und von der Einzelarbeit genutzt. */
int primary_resource(const simcore_site_t *site);
simcore_result_t create_citizen(simcore_world_t *world, uint32_t id, int32_t hunger, int32_t rest);
simcore_result_t assign_workplace(simcore_world_t *world, uint32_t citizen_id, uint32_t site_id);
simcore_citizen_t *find_citizen(simcore_world_t *world, uint32_t id);
simcore_site_t *settlement_store(simcore_world_t *world);
int64_t world_region_yield(const simcore_world_t *world, const simcore_region_t *region, int32_t *out_resource);
void world_region_yield_at_day(simcore_world_t *world);
/* Rezeptzyklus: Werkzeug und Material aus dem Lager, Ergebnis ins Lager. */
void world_run_recipe(simcore_world_t *world, simcore_citizen_t *citizen);
/* Bedürfnisse je Tick: Anstieg, Handlungswahl, Mahlzeit aus dem Lager, Ruhe. */
void world_step_citizens(simcore_world_t *world);
/* Eigenständige Arbeitssuche je Tag; nur aufgerufen, wenn sie eingeschaltet ist. */
void world_npc_step_day(simcore_world_t *world);
int32_t world_npc_tendency(const simcore_world_t *world);
/* Wer am Hunger stirbt, wird gezählt und entfernt. */
void world_bury_dead(simcore_world_t *world);
/* Wer im Überfall stirbt, geht denselben Weg: gezählt, entfernt, im Save. */
void world_kill_citizens(simcore_world_t *world, uint32_t count);
/* Überfall am Tagesende: der Zug erreicht die Heimat und fordert seine Toten. */
void world_resolve_raid(simcore_world_t *world);
/* Anschluss: Tribut aus dem Lager, der Zug kehrt um. Ohne laufenden Zug oder
   ohne genug Vorrat wird der Befehl abgelehnt statt gebucht. */
simcore_result_t simcore_make_peace(simcore_world_t *world);
/* Ressourcen-Physik anmelden (M0): Masse, Volumen, abgeleitete Dichte. */
simcore_result_t define_resource(
    simcore_world_t *world, uint32_t resource_id,
    int64_t mass_milli, int64_t volume_milli);

/* Einzelarbeit (M1): eine Person versucht, eine Last an einer Stätte zu bewegen
   (lift/carry/push/pull). Kraft aus Masse, Reibung und Grund; prüft Stärke und
   Ausdauer, erhöht Ermüdung bei Erfolg, lehnt überlastete Orders ab. */
simcore_result_t work_order(
    simcore_world_t *world, uint32_t citizen_id, uint32_t site_id,
    uint32_t mode);

/* Gemeinsame Arbeit (M2): mehrere Bürger bewegen gemeinsam eine Last.
   Kräfte addieren sich, Ermüdung wird verteilt. */
simcore_result_t shared_work(
    simcore_world_t *world, uint32_t first_citizen, uint32_t count,
    uint32_t site_id, uint32_t mode);
/* Bürger-Physik als optionaler Block (ab Version 14): nur wenn Werte von den
   Standardwerten abweichen, damit alte Hashes erhalten bleiben. */
int world_has_citizen_phys(const simcore_world_t *world);
void serialize_citizen_phys(const simcore_world_t *world, uint8_t *out);
simcore_result_t load_citizen_phys(simcore_world_t *world, const uint8_t *in,
                                   size_t size, uint32_t citizen_count);
/* Wer die Heimat nimmt, wenn der Ring geschlossen ist. 0 heißt: niemand. */
int32_t world_home_attacker(const simcore_world_t *world);
/* Wissen: Arbeit mehrt den Pool der Domäne, der Tageswurf erkennt Verfahren. */
void world_practice_add(simcore_world_t *world, int32_t domain, int64_t units);
void world_practice_tick(simcore_world_t *world, const simcore_citizen_t *citizen);
int32_t world_recipe_domain(const simcore_world_t *world, uint32_t recipe_id);
int world_discovery_known(const simcore_world_t *world, uint32_t id);
void world_step_knowledge(simcore_world_t *world);
/* Können: wächst aus Arbeit, trägt zusammen mit dem Pool die Fähigkeit. */
void world_skill_grow(simcore_world_t *world, int32_t domain);
int32_t world_domain_skill(const simcore_world_t *world, int32_t domain);
int32_t world_domain_ability(const simcore_world_t *world, int32_t domain);
int world_recipe_unlocked(const simcore_world_t *world, const simcore_recipe_t *recipe);
/* Domäne einer Tätigkeit: Rezept oder Handsammlung. */
int32_t world_practice_domain(const simcore_world_t *world, const simcore_citizen_t *citizen);

/* Geschosse: Abschuss, Flug je Tick, Bilanz. Alles ganzzahlig. */
simcore_result_t world_fire_projectile(simcore_world_t *world, uint32_t from_site,
                                       uint32_t target_site, int64_t speed);
void world_step_projectiles(simcore_world_t *world);
/* Der Geschossblock im Save ist optional: er fehlt, solange nie geschossen
   wurde, damit alte Hashes und alte Saves gleich bleiben. */
int world_has_projectile_history(const simcore_world_t *world);
size_t projectile_block_size(uint32_t projectile_count);
void serialize_projectiles(const simcore_world_t *world, uint8_t *out);
simcore_result_t load_projectiles(simcore_world_t *world, const uint8_t *in, size_t size);
size_t serialized_size_world(const simcore_world_t *world);

#include "world_blocks_internal.h"

void world_load_wear(simcore_world_t *world, const uint8_t *buffer,
                     const simcore_blocks_t *blocks);

#endif /* WORLD_INTERNAL_H */
