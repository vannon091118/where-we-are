#ifndef SIMCORE_H
#define SIMCORE_H
#ifdef __cplusplus
extern "C" {
#endif
#include "simcore_views.h"
#include "simcore_agent_view.h"
#include "simcore_field.h"

/* Platz für den Prüfbestand von 150 Individuen, die 48 Startpersonen und
   Reserve für Geburten. Die Siedlung und der Prüfbestand stehen nie zusammen. */
/* Rezepte, die der Host anmeldet. Acht reichen für die Sammelstätten und ihre
   Werkzeuge; mehr wäre ein Zeichen, dass die Rezepte in den Kern gehören. */

/* Raumarten der Siedlung. Maße und Kosten setzt der Kern durch; die Anzeige
   liest sie über die Read-Views, nicht aus einer eigenen Tabelle. */

/* Wer eine Region hält. Drei Völker entstehen in der Vorgeschichte, die eigene
   Siedlung kommt in freiem Land zwischen ihnen an. */

/* Tagesregel: ticks_per_day > 0 ist Pflicht. food_per_day_milli ist die
   Tagesration je Vorratssite, 0 schaltet die Mahlzeit ab. */

/* Handlung eines Bürgers. Der Kern entscheidet sie aus dem Zustand,
   die Darstellung liest sie nur. */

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

simcore_result_t simcore_get_provisions(const simcore_world_t *world, simcore_provisions_view_t *out_view);
/* Zuwanderung: was heute aufgenommen würde und was eine Person kostet. */
simcore_result_t simcore_plan_recruit(const simcore_world_t *world, uint32_t *out_possible,
                                      int64_t *out_ration_milli);
simcore_result_t simcore_recruit(simcore_world_t *world, uint32_t requested,
                                 uint32_t *out_arrived);

/* Druck der Welt: Expansion und Zurückbleiben. Beides ist eine Lesart aus
   Regionen, Bürgern und Tagen — kein zweiter Speicher, keine eigene Regel. */

simcore_result_t simcore_get_pressure(const simcore_world_t *world, simcore_pressure_view_t *out_view);

/* Überfall: der Zug einer Fremdmacht auf der Weltkarte. Position, Zustand und
   Ankunftstag sind Lesart aus Karte und Tag; gesetzt ist nur die Zahl der
   Wachen, und die stirbt oder hält. */
simcore_result_t simcore_get_threat(const simcore_world_t *world, simcore_threat_view_t *out_view);
simcore_result_t simcore_set_watch(simcore_world_t *world, uint32_t archers);
/* Anschluss statt Kampf: der laufende Zug kehrt gegen Tribut um. Der Befehl
   zahlt aus dem Lager und lehnt ab, wenn der Vorrat nicht reicht. */
simcore_result_t simcore_make_peace(simcore_world_t *world);

simcore_result_t simcore_get_status(const simcore_world_t *world, simcore_status_view_t *out_view);
simcore_result_t simcore_get_citizen_count(const simcore_world_t *world, uint32_t *out_count);
simcore_result_t simcore_get_citizen(const simcore_world_t *world, uint32_t index, simcore_citizen_view_t *out_view);
simcore_result_t simcore_get_agent(const simcore_world_t *world, uint32_t index,
                                   simcore_agent_view_t *out_view);
simcore_result_t simcore_get_resource(const simcore_world_t *world, simcore_resource_t res, int64_t *out_amount);
simcore_result_t simcore_get_site_resource(const simcore_world_t *world, uint32_t site_id, simcore_resource_t res, int64_t *out_amount);
simcore_result_t simcore_get_site_info(const simcore_world_t *world, uint32_t site_id, uint32_t *out_type, int32_t *out_x, int32_t *out_y);
/* Footprint einer Stätte als Kern-View; die Anzeige rät keine Sprite-Maße. */
simcore_result_t simcore_get_site_span(const simcore_world_t *world, uint32_t site_id,
                                       int32_t *out_width, int32_t *out_height);
/* Ressourcen-Physik (M0): Masse, Volumen, Dichte. Vom Host angemeldet, nicht
   im Save. Siehe simcore_resource_phys_t. */
simcore_result_t simcore_get_resource_phys(const simcore_world_t *world, simcore_resource_t res,
                                           simcore_resource_phys_t *out_phys);
/* Welche Stätte belegt dieses Feld? Der Footprint ist Kernregel; die Anzeige
   fragt hier, statt ihn aus Zeichnungen zu raten. */
simcore_result_t simcore_get_site_at(const simcore_world_t *world, int32_t col,
                                     int32_t row, uint32_t *out_site_id);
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
simcore_result_t simcore_get_territory_count(const simcore_world_t *world, uint32_t *out_count);
simcore_result_t simcore_get_territory(const simcore_world_t *world, uint32_t index, simcore_territory_view_t *out_view);
simcore_result_t simcore_get_caravan_count(const simcore_world_t *world, uint32_t *out_count);
simcore_result_t simcore_get_caravan(const simcore_world_t *world, uint32_t index, simcore_caravan_view_t *out_view);
simcore_result_t simcore_get_event_count(const simcore_world_t *world, uint32_t *out_count);
simcore_result_t simcore_get_event(const simcore_world_t *world, uint32_t index, simcore_event_view_t *out_view);
simcore_result_t simcore_claim_region(simcore_world_t *world, uint32_t region_id);
/* Vorgeschichte: Jahre, Ereignisse und wer am Ende wo siedelt. */
simcore_result_t simcore_get_history_year(const simcore_world_t *world, int32_t *out_year);
simcore_result_t simcore_get_history_count(const simcore_world_t *world, uint32_t *out_count);
simcore_result_t simcore_get_year(const simcore_world_t *world, int32_t *out_year);
simcore_result_t simcore_get_history(const simcore_world_t *world, uint32_t index, simcore_history_view_t *out_view);

#include "simcore_start.h"
simcore_result_t simcore_check_start(const simcore_config_t *cfg, int32_t years,
                                     simcore_viability_t *out);
simcore_result_t simcore_start_world(simcore_world_t *world, const simcore_config_t *cfg,
                                     int32_t zieljahr, simcore_longterm_view_t *out_view);

/* Langzeit-Welt: rechnet `years` Jahre auf der Regionsebene weiter, beginnend
   hinter `start_year`. Die Module lassen sich zwischen zwei Läufen zuschalten
   (sequenzieller Aufbau). Der Besitz der Siedlung bleibt unangetastet; jede
   Änderung ist aus Seed, absolutem Jahr und Weltzustand abgeleitet. Derselbe
   Plan ergibt dieselbe Welt. Der Plan gehört dem Host — wie Rezepte wird er
   nicht gespeichert; der Save trägt weiterhin nur Besitz und Siedlung. */
simcore_result_t simcore_longterm_run(simcore_world_t *world, int32_t start_year,
                                      int32_t years, uint32_t modules,
                                      simcore_longterm_view_t *out_view);
/* Derselbe Lauf mit einem Prüfsatz je Jahr. `out_records` muss `years` Plätze
   haben; zu wenig Platz wird vor jeder Änderung abgelehnt. Jeder Satz trägt
   die Zählerdeltas und eine Prüfsumme des Regionenzustands nach dem Jahr. */
simcore_result_t simcore_longterm_run_traced(simcore_world_t *world, int32_t start_year,
                                             int32_t years, uint32_t modules,
                                             simcore_longterm_view_t *out_view,
                                             simcore_longterm_record_t *out_records,
                                             uint32_t capacity);
/* Zusätzlich ein Regionssatz je Jahr und Region. `out_regions` muss
   years * SIMCORE_MAX_REGIONS Plätze haben; zu wenig Platz wird vor jeder
   Änderung abgelehnt. Jeder Satz enthält Anfangsstand, Endstand und die
   tatsächlichen Beiträge je Ursache. */
simcore_result_t simcore_longterm_run_regions(simcore_world_t *world, int32_t start_year,
                                              int32_t years, uint32_t modules,
                                              simcore_longterm_view_t *out_view,
                                              simcore_longterm_record_t *out_records,
                                              uint32_t record_capacity,
                                              simcore_longterm_region_record_t *out_regions,
                                              uint32_t region_capacity);
/* Wie `simcore_longterm_run_regions`, zusätzlich ein Satz je Kriegspaar. So
   bleibt die Standardspur unverändert; der Extremlauf bekommt die vollständige
   gegnerweise Zuordnung. Der Extrempfad bucht Kriegsfolgen ohne stille
   0-Klemme; `out_war_count` meldet die geschriebenen Sätze, ein zu kleiner
   Puffer wird als SIMCORE_ERR_OVERFLOW abgewiesen, nicht still gekürzt. */
simcore_result_t simcore_longterm_run_regions_war(
    simcore_world_t *world, int32_t start_year, int32_t years, uint32_t modules,
    simcore_longterm_view_t *out_view,
    simcore_longterm_record_t *out_records, uint32_t record_capacity,
    simcore_longterm_region_record_t *out_regions, uint32_t region_capacity,
    simcore_longterm_war_record_t *out_wars, uint32_t war_capacity,
    uint32_t *out_war_count);

simcore_result_t simcore_get_room_type(int32_t type, simcore_room_type_view_t *out_view);
/* Trockenlauf derselben Regel, die das Bauen durchsetzt: ändert nichts,
   liefert nur den Grund und die Kosten. Die Anzeige ratet damit nicht. */
simcore_result_t simcore_plan_room(const simcore_world_t *world, int32_t type,
                                   int32_t col, int32_t row,
                                   int32_t *out_branch, int32_t *out_stone);
simcore_result_t simcore_build_room(simcore_world_t *world, uint32_t room_id,
                                    int32_t type, int32_t col, int32_t row);
simcore_result_t simcore_raise_site(simcore_world_t *world, uint32_t site_id);
simcore_result_t simcore_get_site_build_cost(int32_t site_type,
                                             int32_t *out_stone, int32_t *out_wood);
simcore_result_t simcore_get_room_count(const simcore_world_t *world, uint32_t *out_count);
simcore_result_t simcore_get_room(const simcore_world_t *world, uint32_t index,
                                  simcore_room_view_t *out_view);
/* Gelände der Siedlungsregion: eine materialisierte Karte, keine zweite
   Erzeugung in der Anzeige. Der Digest ist SHA-256 über die Felder. */
simcore_result_t simcore_get_field_terrain(const simcore_world_t *world,
                                           simcore_field_view_t *out_view);
simcore_result_t simcore_get_field_cell(const simcore_world_t *world,
                                        int32_t col, int32_t row, uint8_t *out_cell);
simcore_result_t simcore_walk_route(const simcore_world_t *world,
                                    int32_t from_col, int32_t from_row,
                                    int32_t to_col, int32_t to_row,
                                    int32_t *out_cols, int32_t *out_rows,
                                    uint32_t step_capacity,
                                    uint32_t *out_count);
simcore_result_t simcore_walk_trace(simcore_world_t *world,
                                    int32_t from_col, int32_t from_row,
                                    int32_t to_col, int32_t to_row,
                                    uint32_t *out_count);
simcore_result_t simcore_get_wear(const simcore_world_t *world, int32_t col,
                                  int32_t row, uint32_t *out_wear,
                                  int32_t *out_level);
simcore_result_t simcore_walk_cost(const simcore_world_t *world,
                                   int32_t from_col, int32_t from_row,
                                   int32_t to_col, int32_t to_row,
                                   uint32_t *out_cost);
simcore_result_t simcore_transport_pickup(simcore_world_t *world,
                                          uint32_t citizen_id, uint32_t site_id,
                                          int32_t resource, int64_t amount,
                                          int64_t *out_loaded);
simcore_result_t simcore_transport_dropoff(simcore_world_t *world,
                                           uint32_t citizen_id, uint32_t site_id,
                                           int64_t *out_dropped);
simcore_result_t simcore_get_cargo(const simcore_world_t *world,
                                   uint32_t citizen_id, int32_t *out_resource,
                                   int64_t *out_amount, int64_t *out_capacity);
simcore_result_t simcore_get_terrain_digest(const simcore_world_t *world,
                                            uint8_t out_hash[32]);
/* Prüfhaken: ist das Feld belegt? OK heißt belegt, ROOM_BLOCKED heißt frei. */
simcore_result_t simcore_room_occupied(const simcore_world_t *world, int32_t col, int32_t row);
/* Arbeit am Ort: die Person trägt je abgeschlossenem Arbeitszyklus eine Ladung
   der Stätte ins Lager. Ohne Arbeitsplatz entsteht kein Ertrag. */
simcore_result_t simcore_assign_workplace(simcore_world_t *world, uint32_t citizen_id,
                                          uint32_t site_id);
/* Rezepte gehören zum Inhalt, nicht zum Weltzustand: der Host meldet sie aus
   content/recipes.json an. Ort, Werkzeug, Material und Ergebnis stehen hier. */

simcore_result_t simcore_define_recipe(simcore_world_t *world, const simcore_recipe_t *recipe);
simcore_result_t simcore_assign_recipe(simcore_world_t *world, uint32_t citizen_id,
                                       uint32_t recipe_id);
/* Ein zusätzliches Rezeptmaterial anmelden: mehr als ein Material pro Rezept.
   Der Host meldet sie nach content/recipes.json an. Nicht im Save. */
simcore_result_t simcore_add_recipe_input(simcore_world_t *world, uint32_t recipe_id,
                                          int32_t resource, int64_t amount);
/* Können und Freischaltung je Rezept: ob es frei ist und wie gut es gelingt. */
simcore_result_t simcore_get_recipe(const simcore_world_t *world, uint32_t recipe_id,
                                    simcore_recipe_view_t *out_view);
/* Alle angemeldeten Rezepte in Anmeldereihenfolge: Kennung und Anzahl. */
simcore_result_t simcore_get_recipe_count(const simcore_world_t *world, uint32_t *out_count);
simcore_result_t simcore_get_recipe_id(const simcore_world_t *world, uint32_t index,
                                       uint32_t *out_id);

/* Wissen und Erkenntnis: ein gemeinsamer Pool je Domäne, kein Forschungsbaum
   und keine persönlichen Punkte. Der Host meldet die Kandidaten aus
   content/discoveries.json an; erkannt wird im Kern am Tageswechsel. */

simcore_result_t simcore_define_discovery(simcore_world_t *world,
                                          const simcore_discovery_t *discovery);

simcore_result_t simcore_get_knowledge(const simcore_world_t *world,
                                       simcore_knowledge_view_t *out_view);

simcore_result_t simcore_get_discovery(const simcore_world_t *world, uint32_t index,
                                       simcore_discovery_view_t *out_view);
/* Auswahl für die Anzeige: dieselbe Kennung, die Touch und Maus schicken. */

simcore_result_t simcore_select_citizen(simcore_world_t *world, uint32_t citizen_id);
simcore_result_t simcore_get_selected_citizen(const simcore_world_t *world, uint32_t *out_id);

/* Eigenständige Arbeitssuche: Personen wählen ihren Arbeitsplatz aus Weltlage
   (Knappheit im Lager, Reichtum der Heimatregion) und Fraktionstendenz der
   Nachbarschaft. Ohne simcore_set_npc_autonomy bleibt der Kern unverändert.
   Die Einstellung gehört dem Host und wird wie Rezepte nach dem Laden erneut
   gesetzt; die gewählten Arbeitsplätze selbst stehen im Save. */
simcore_result_t simcore_set_npc_autonomy(simcore_world_t *world, int32_t enabled);
simcore_result_t simcore_set_npc_tendency(simcore_world_t *world, int32_t faction);
simcore_result_t simcore_get_npc(const simcore_world_t *world, simcore_npc_view_t *out_view);


/* Geschosse: eigener Kopf, damit dieser Kopf lesbar bleibt. */
#include "simcore_projectile.h"
simcore_fixed_t simcore_fixed_from_int(int64_t value);
simcore_fixed_t simcore_fixed_mul(simcore_fixed_t a, simcore_fixed_t b);
int64_t simcore_fixed_to_int(simcore_fixed_t value);


#ifdef __cplusplus
}
#endif

#endif /* SIMCORE_H */
