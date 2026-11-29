#ifndef SIMCORE_H
#define SIMCORE_H
#ifdef __cplusplus
extern "C" {
#endif
#include "simcore_views.h"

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
simcore_result_t simcore_get_resource(const simcore_world_t *world, simcore_resource_t res, int64_t *out_amount);
simcore_result_t simcore_get_site_resource(const simcore_world_t *world, uint32_t site_id, simcore_resource_t res, int64_t *out_amount);
simcore_result_t simcore_get_site_info(const simcore_world_t *world, uint32_t site_id, uint32_t *out_type, int32_t *out_x, int32_t *out_y);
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
simcore_result_t simcore_get_caravan_count(const simcore_world_t *world, uint32_t *out_count);
simcore_result_t simcore_get_caravan(const simcore_world_t *world, uint32_t index, simcore_caravan_view_t *out_view);
simcore_result_t simcore_get_event_count(const simcore_world_t *world, uint32_t *out_count);
simcore_result_t simcore_get_event(const simcore_world_t *world, uint32_t index, simcore_event_view_t *out_view);
simcore_result_t simcore_claim_region(simcore_world_t *world, uint32_t region_id);
/* Vorgeschichte: Jahre, Ereignisse und wer am Ende wo siedelt. */
simcore_result_t simcore_get_history_year(const simcore_world_t *world, int32_t *out_year);
simcore_result_t simcore_get_history_count(const simcore_world_t *world, uint32_t *out_count);
simcore_result_t simcore_get_history(const simcore_world_t *world, uint32_t index, simcore_history_view_t *out_view);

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
/* Gelände der Siedlungsregion: eine materialisierte Karte, keine zweite
   Erzeugung in der Anzeige. Der Digest ist SHA-256 über die Felder. */
simcore_result_t simcore_get_field_terrain(const simcore_world_t *world,
                                           simcore_field_view_t *out_view);
simcore_result_t simcore_get_field_cell(const simcore_world_t *world,
                                        int32_t col, int32_t row, uint8_t *out_cell);
simcore_result_t simcore_get_terrain_digest(const simcore_world_t *world,
                                            uint8_t out_hash[32]);
/* Feldkarte erzeugen: Seed, Anker und Stempel der Stätten. Nur Welten, die
   eine Karte tragen (M4), rufen das; alle anderen bleiben ohne Feldblock. */
simcore_result_t simcore_generate_terrain(simcore_world_t *world);
/* Regionkarte vor dem Anlegen der Stätten einschalten: dann prüft der Kern
   Footprints auf der 128x80-Karte statt auf dem Anzeigeraster. */
simcore_result_t simcore_enable_field_map(simcore_world_t *world);
/* Prüfhaken: ist das Feld belegt? OK heißt belegt, ROOM_BLOCKED heißt frei. */
simcore_result_t simcore_room_occupied(const simcore_world_t *world, int32_t col, int32_t row);
/* Arbeit am Ort: die Person trägt je abgeschlossenem Arbeitszyklus eine Ladung
   der Stätte ins Lager. Ohne Arbeitsplatz entsteht kein Ertrag. */
simcore_result_t simcore_assign_workplace(simcore_world_t *world, uint32_t citizen_id,
                                          uint32_t site_id);
/* Rezepte gehören zum Inhalt, nicht zum Weltzustand: der Host meldet sie aus
   content/recipes.json an. Ort, Werkzeug, Material und Ergebnis stehen hier. */

simcore_result_t simcore_define_recipe(simcore_world_t *world, const simcore_recipe_t *recipe);
/* Weitere Verbrauchsgüter eines Rezepts, etwa Stein und Feuerstein neben dem
   Ast. Höchstens drei Zusatzposten; der Kern prüft und bucht sie zusammen mit
   dem Hauptmaterial. Rezepte bleiben Inhalt, nicht Weltzustand. */
simcore_result_t simcore_add_recipe_input(simcore_world_t *world, uint32_t recipe_id,
                                          int32_t resource, int64_t amount);
simcore_result_t simcore_assign_recipe(simcore_world_t *world, uint32_t citizen_id,
                                       uint32_t recipe_id);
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


/* Geschosse: eigener Kopf, damit dieser Kopf lesbar bleibt. */
#include "simcore_projectile.h"
simcore_fixed_t simcore_fixed_from_int(int64_t value);
simcore_fixed_t simcore_fixed_mul(simcore_fixed_t a, simcore_fixed_t b);
int64_t simcore_fixed_to_int(simcore_fixed_t value);


#ifdef __cplusplus
}
#endif

#endif /* SIMCORE_H */
