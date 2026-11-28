# Abgleich: Vision und Stand

Diese Datei stellt jede Aussage der [Spielvision](game-vision.md) gegen den
Stand von `main` (Zyklus 27). Sie erfindet keine Features und
schönt nichts: „umgesetzt" heißt, der Kern führt den Zustand und ein Test belegt
ihn; „teilweise" heißt, ein Teil der Kette steht; „offen" heißt, es gibt keine
Regel im Kern.

Die Reihenfolge bleibt die der [Roadmap](../09-planning/implementation-roadmap.md).
Der Abgleich ändert sie nicht, er sagt nur, wo die Vision schon trägt.

## Die Welt

| Aussage | Stand | Beleg | Nächster Schritt |
|---|---|---|---|
| Welt existiert vor dem Spieler | umgesetzt: 60 Jahre Vorgeschichte, zwölf Regionen, drei Mächte, Besitz, Karawanen | `simcore/src/world_history.c`, `world_regions.c`, `cpp-core/tests/test_world.c` | Mächte handeln (Bündnis, Krieg) statt nur Garnison zu wachsen |
| Kleine Siedlung, überschaubare Bevölkerung | umgesetzt: fünf Startpersonen, Kappe 192, Zuwanderung | `content/start-state.json`, `simcore/src/world_migration.c`, `cpp-core/tests/test_migration.c` | Haushalte und Beziehungen als Personen-Daten |
| Individuelle Eigenschaften, Fähigkeiten, Bedürfnisse, Beziehungen, Lebensgeschichten | teilweise: Kennung, Namen, Hunger, Erholung, Arbeitsplatz, Erfahrungstakte (`work_cycles`); **kein** Können, **keine** Beziehungskante, **kein** Alter | `simcore/src/world_needs.c`, `world_citizens.c`, `docs/05-simulation/skills-knowledge-innovation.md` | Können 0–100 und eine Beziehungskante je Paar |
| Wachsen, altern, sterben, migrieren | teilweise: Zuwanderung und Tod am Hunger; Altern und Geburt nur als Daten (`content/traits.json`), nicht als Tagesregel | `world_migration.c`, `world_day.c` | Altern und Geburt als Tagesregel mit denselben Körperwerten |
| Hybride Skalierung, Kohorten | offen: Kohortenschlüssel und Kappenzahl stehen in `content/kernel.json`, es gibt keinen Kohortenpfad | `content/kernel.json` (`cohortKey`, `maxCohorts`), D-35 | Kohortenausführung (Phase 2) |
| Welt außerhalb der Beobachtung | umgesetzt: der Kern rechnet unabhängig von Kamera und Auswahl; Regionen, Besitz und Karawanen laufen weiter | `world_regions.c`, `world_history.c`, `test_world.c` | — |

## Simulation und Arbeit

| Aussage | Stand | Beleg | Nächster Schritt |
|---|---|---|---|
| Arbeit ist Tätigkeit, kein Button | umgesetzt: Zuweisung an Stätte oder Rezept, Takt je Person, Ertrag am Ort | `world_recipes.c`, `cpp-core/tests/test_work.c`, `test_recipe.c` | — |
| Berufe und Fähigkeiten | offen: Arbeitsbänder (`FOOD`, `EXTRACT`, `CRAFT`, `HAUL`, `CARE`, `GUARD`, `ADMIN`) stehen nur als Daten (`adultBands`, `domainForBand`); im Kern ist Arbeit eine Zuweisung an Stätte oder Rezept, kein Beruf mit Können | `content/start-state.json`, `content/practice.json`, `world_recipes.c` | Können als Feld, Beruf aus Können abgeleitet |
| Ressourcen verfügbar, transportiert, verarbeitet | teilweise: Lots je Stätte, `transfer` mit Kapazität, Rezepte verbrauchen am Ort; **kein** Träger, keine Transportdauer, kein Weg als Kostenfaktor | `world_commands.c`, `world_recipes.c`, `docs/02-gameplay/economy-logistics-contract.md` | Transportdauer je Träger und Weg |
| Gebäude, Werkzeug, Rohstoff, Arbeitskraft verbunden | teilweise: Räume kosten Material und belegen Zellen, Rezepte brauchen Werkzeug im Lager; **keine** Produktion in Werkstatt oder Feuerstelle | `world_rooms.c`, `test_build.c`, `test_recipe.c` | Werkstatt und Feuerstelle als Produktionsort |
| Schmied scheitert ohne Eisen, Werkzeug, Wissen | teilweise: Werkzeug und Material werden geprüft (`SIMCORE_ERR_TOOL_MISSING`, `-6`); **Wissen fehlt als Bedingung**, weil es keinen Pool gibt | `world_recipes.c` | Wissenspool mit `CRAFTABLE`-Gate (Phase 4) |
| Fähigkeiten durch Erfahrung | teilweise: `work_cycles` zählt Tätigkeit, aber es gibt keinen Könnenswert, der daraus wächst | `world_internal.h` (`work_cycles`) | Pool und Können (Phase 4) |

## Wissen und Technologie

| Aussage | Stand | Beleg | Nächster Schritt |
|---|---|---|---|
| Kein Forschungsbaum, gemeinsamer Pool | umgesetzt: Pool je Domäne aus echten Arbeitstakten, kein persönlicher Punkt; Domäne kommt vom Rezept, ohne Rezept Handsammlung | `simcore/src/world_knowledge.c`, `cpp-core/tests/test_knowledge.c` | — |
| Wissen erhöht die Wahrscheinlichkeit einer Erkenntnis | umgesetzt: Tageswurf `min(350, pool * 1000 / (pool + halfSaturation))` je Kandidat, eigener Strom aus Seed, Tag und Kennung; Material fehlt → Tag vertan | `world_knowledge.c`, `/api/edge` „Der Pool wird zur Erkenntnis, nicht verbraucht" | — |
| Wissen ist nicht Fähigkeit | teilweise: die Erkenntnis ist Besitz der Siedlung, überlebt Laden (Save v9) und schaltet **noch keine** Herstellung frei; Werkzeug und Material bleiben Pflicht | `world_knowledge.c`, `docs/05-simulation/skills-knowledge-innovation.md` | Könnensfeld 0–100, Erfolgsschwelle am Experiment, `CRAFTABLE`-Gate |

## Wirtschaft und Gesellschaft

| Aussage | Stand | Beleg | Nächster Schritt |
|---|---|---|---|
| Landwirtschaft und Ernährung | teilweise: Felder als Raumtyp, Tagesration, Hunger, Essen am Feuer; **keine** Aussaat und Ernte als Kette | `world_day.c`, `world_needs.c`, `content/rooms.json` | Ackerbau als Rezeptkette |
| Rohstoffe und Produktion | teilweise: Sammelstätten, Rezepte mit Werkzeug, Lagerbestand; Verarbeitungsketten (Holz, Eisen) erst im Ansatz | `world_recipes.c`, `content/recipes.json` | Eisenkette und Werkstatt (Phase 3) |
| Handel und Logistik | teilweise: Karawanen pendeln als Weltbewegung durch die Regionen; **kein** Markt, kein Preis, keine Buchung | `world_regions.c`, `world_history.c` | lokaler Markt mit Buchung |
| Eigentum und Wohlstand | teilweise: Regionen gehören einer Macht, Räume der Siedlung; **kein** Eigentum je Person oder Haushalt und kein Wohlstandswert | `world_regions.c`, `world_rooms.c` | Eigentum je Haushalt |
| Vertrauen und Beziehungen | offen: kein Kernfeld; die Regel steht nur im Vertrag | `docs/02-gameplay/trust-and-diplomacy.md` | Vertrauenskante je Partei |
| Politik, Institutionen, Gesetze | offen | `docs/02-gameplay/` | Gesetz und Fallliste (Phase 5) |
| Diplomatie, Konflikte, Militär | teilweise: Expansions- und Stagnationsdruck, aufrüstende Mächte, Eroberung; Projektile als Waffe. **Kein** Verband, keine Ausbildung, keine Versorgung | `world_pressure.c`, `world_projectile.c`, `docs/02-gameplay/security-and-conflict.md` | Wache als Personengruppe mit Ausrüstung |
| Ketten von Folgen über Jahre | teilweise: Vorgeschichte und Regionsbesitz tragen Folgen; die Tagesregeln sind kurz | `world_history.c` | Ereignisse mit Ursache im Log |

## Vertrauen und Konflikte

| Aussage | Stand | Beleg | Nächster Schritt |
|---|---|---|---|
| Vertrauen ist persistent, keine Anzeige | offen | `docs/02-gameplay/trust-and-diplomacy.md` | Kante mit Wert, Ursache und Ablauf |
| Konflikte aus Mangel, Abhängigkeit, Reichtum | teilweise: Aufrüstung und Eroberung folgen aus Expansion und Schwäche | `world_pressure.c` | Fraktionspolitik auf denselben Werten |
| Militär aus Menschen, Ausbildung, Ausrüstung, Versorgung | offen: es gibt Projektile, aber keinen Verband und keine Versorgungskette | `world_projectile.c` | Wache mit Ausrüstung und Sold |

## Spieler und NPCs

| Aussage | Stand | Beleg | Nächster Schritt |
|---|---|---|---|
| Spieler ist kein Gott | teilweise: der Spieler setzt Räume, Ansprüche und Arbeit, jede Wirkung läuft über den Kern | `world_commands.c`, `preview/` | — |
| NPCs handeln selbstständig | offen: Personen arbeiten nur nach Zuweisung; Essen und Ruhe sind die einzigen eigenen Entscheidungen | `world_needs.c` | eigene Arbeitssuche, Berufswechsel, Fehler |

## Skalierung und Plattform

| Aussage | Stand | Beleg | Nächster Schritt |
|---|---|---|---|
| Personen einzeln, Hintergrund als Kohorte | teilweise: Personenpfad bis Kappe 192 und Prüfbestand 150; Kohortenpfad fehlt | `test_population.c`, `content/kernel.json` | Kohortenausführung (Phase 2) |
| Beobachtung verändert nichts | umgesetzt: die Kamera liest nur Snapshots, der Kern kennt keine Sichtbarkeit | `world_queries.c`, `preview/` | — |
| Android und Browser gleichwertig | teilweise: Defold-Projekt und Browser-Vorschau stehen, ein Android-Build ist in dieser Umgebung **nicht geprüft** (kein `bob.jar`) | `game.project`, `main/`, `preview/` | Gate 0 mit echten Builds |
| Offline-first, lokale Spielstände, keine Anmeldung | teilweise: Kern-Save und -Load mit Hash, die Vorschau speichert den Befehlsstrom in `localStorage`; IndexedDB und Export fehlen | `world_persistence.c`, `preview/game.js` | Phase 6 |
| Determinismus, reproduzierbare Ergebnisse | umgesetzt: fester Seed, eigener Zähler, Hash je Zustand, Goldhashes in der Prüfung | `determinism.c`, `test_perf.c` | Goldhashes je Zyklus neu messen und begründen |

## Nächste Scheiben, zur Wahl

Drei Scheiben passen zur Vision und zur Roadmap; jede ist klein genug für einen
Zyklus mit Kern, Tests, Oberfläche und Beleg.

1. **Können und Freischaltung** (Phase 4, Fortsetzung von Zyklus 27). Der Pool
   steht; jetzt fehlt die zweite Hälfte von „Wissen ist nicht Fähigkeit": ein
   Könnensfeld 0–100 je Person, `pool + skill/25` je Arbeitstakt, eine
   Erfolgsschwelle am Experiment und ein `CRAFTABLE`-Gate, das eine Erkenntnis
   erst zur Herstellung macht. Werkzeug und Material bleiben Pflicht.
2. **Vertrauen als Kante** (Phase 5). Ein Wert je Partei mit Ursache und Ablauf,
   aus Handlungen gespeist; Konflikte lesen ihn, statt nur Garnison zu zählen.
   Braucht eine Partei-Liste, die es heute nur als Region und Fraktion gibt.
3. **Kohortenpfad** (Phase 2). Hintergrundbevölkerung als Kohorte mit denselben
   Regeln, ohne dass Beobachtung Personen erzeugt; Voraussetzung für jede
   Aussage über große Bevölkerungen.

Der Abgleich wird mit jedem Zyklus fortgeschrieben; „offen" bleibt offen, bis ein
Test es schließt.
