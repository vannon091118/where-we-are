# Abgleich: Vision und Stand

Diese Datei stellt jede Aussage der [Spielvision](game-vision.md) gegen den
Stand von `main` (Zyklus 39). Sie erfindet keine Features und
schönt nichts: „umgesetzt" heißt, der Kern führt den Zustand und ein Test belegt
ihn; „teilweise" heißt, ein Teil der Kette steht; „offen" heißt, es gibt keine
Regel im Kern.

Die Reihenfolge bleibt die der [Roadmap](../09-planning/implementation-roadmap.md).
Der Abgleich ändert sie nicht, er sagt nur, wo die Vision schon trägt.

## Die Welt

| Aussage | Stand | Beleg | Nächster Schritt |
|---|---|---|---|
| Welt existiert vor dem Spieler | umgesetzt: 60 Jahre Vorgeschichte, zwölf Regionen, drei Mächte, Besitz, Karawanen; dazu ein Langzeitplan über 100 bis 100.000 Jahre auf Regionsebene | `simcore/src/world_history.c`, `world_longterm.c`, `cpp-core/tests/test_world.c`, `test_longterm.c` | Host-Anbindung der Langzeit vor dem Start; Mächte handeln im Tick |
| Kleine Siedlung, überschaubare Bevölkerung | umgesetzt: fünf Startpersonen, Kappe 192, Zuwanderung | `content/start-state.json`, `simcore/src/world_migration.c`, `cpp-core/tests/test_migration.c` | Haushalte und Beziehungen als Personen-Daten |
| Individuelle Eigenschaften, Fähigkeiten, Bedürfnisse, Beziehungen, Lebensgeschichten | teilweise: Kennung, Namen, Hunger, Erholung, Arbeitsplatz, Erfahrungstakte (`work_cycles`); Können gibt es als Feld der **Siedlung**, nicht der Person; **keine** Beziehungskante, **kein** Alter | `simcore/src/world_needs.c`, `world_citizens.c`, `world_skill.c`, `docs/05-simulation/skills-knowledge-innovation.md` | persönliches Können und eine Beziehungskante je Paar |
| Wachsen, altern, sterben, migrieren | teilweise: Zuwanderung und Tod am Hunger; Altern und Geburt nur als Daten (`content/traits.json`), nicht als Tagesregel | `world_migration.c`, `world_day.c` | Altern und Geburt als Tagesregel mit denselben Körperwerten |
| Hybride Skalierung, Kohorten | offen: Kohortenschlüssel und Kappenzahl stehen in `content/kernel.json`, es gibt keinen Kohortenpfad | `content/kernel.json` (`cohortKey`, `maxCohorts`), D-35 | Kohortenausführung (Phase 2) |
| Welt außerhalb der Beobachtung | umgesetzt: der Kern rechnet unabhängig von Kamera und Auswahl; Regionen, Besitz und Karawanen laufen weiter | `world_regions.c`, `world_history.c`, `test_world.c` | — |
| Welt entwickelt sich über Jahrtausende | umgesetzt: Jahresplan mit Umwelt, NPC-Arbeit, Karawanen und Fraktionsereignissen; deterministisch aus Seed und absolutem Jahr, ohne Save-Block | `world_longterm.c`, `world_longterm_events.c`, `test_longterm.c`, `docs/05-simulation/longterm-world.md`, `host/longturn.c` | **Host-Anbindung belegt:** `--longturn` faehrt 500 Jahre sichtbar nach der Platzierung, Legends-Chronik und Kartenbild, `verify_longturn.py` PASS; Biografien bleiben offen |

## Simulation und Arbeit

| Aussage | Stand | Beleg | Nächster Schritt |
|---|---|---|---|
| Arbeit ist Tätigkeit, kein Button | umgesetzt: Zuweisung an Stätte oder Rezept, Takt je Person, Ertrag am Ort | `world_recipes.c`, `cpp-core/tests/test_work.c`, `test_recipe.c` | — |
| Berufe und Fähigkeiten | teilweise: Arbeitsbänder (`FOOD`, `EXTRACT`, …) stehen als Daten; im Kern ist Arbeit eine Zuweisung an Stätte oder Rezept. Können je Domäne ist da (`skill[10]`), ein Beruf wird daraus noch nicht abgeleitet | `content/start-state.json`, `content/practice.json`, `world_skill.c` | Beruf aus Können ableiten (Bänder × Domänen) |
| Ressourcen verfügbar, transportiert, verarbeitet | teilweise: Lots je Stätte, `transfer` mit Kapazität, Rezepte verbrauchen am Ort; **kein** Träger, keine Transportdauer, kein Weg als Kostenfaktor | `world_commands.c`, `world_recipes.c`, `docs/02-gameplay/economy-logistics-contract.md` | Transportdauer je Träger und Weg |
| Gebäude, Werkzeug, Rohstoff, Arbeitskraft verbunden | teilweise: Räume kosten Material und belegen Zellen, Rezepte brauchen Werkzeug im Lager; **keine** Produktion in Werkstatt oder Feuerstelle | `world_rooms.c`, `test_build.c`, `test_recipe.c` | Werkstatt und Feuerstelle als Produktionsort |
| Schmied scheitert ohne Eisen, Werkzeug, Wissen | umgesetzt: Werkzeug (`-21`), Material (`-6`) und Erkenntnis (`SIMCORE_ERR_RECIPE_LOCKED`, `-29`) sind Bedingungen; die Sperre steht vor allen anderen Prüfungen | `world_recipes.c`, `world_skill.c`, `/api/edge` „Ohne Erkenntnis ist das Rezept gesperrt" | — |
| Fähigkeiten durch Erfahrung | umgesetzt: je 24 abgeschlossener Arbeitszyklen ein Könnenspunkt in der Domäne (Kappe 100), `skill` und `skill_work` im Save (ab Version 12) | `world_skill.c`, `cpp-core/tests/test_skill.c` | — |

## Wissen und Technologie

| Aussage | Stand | Beleg | Nächster Schritt |
|---|---|---|---|
| Kein Forschungsbaum, gemeinsamer Pool | umgesetzt: Pool je Domäne aus echten Arbeitstakten, kein persönlicher Punkt; Domäne kommt vom Rezept, ohne Rezept Handsammlung | `simcore/src/world_knowledge.c`, `cpp-core/tests/test_knowledge.c` | — |
| Wissen erhöht die Wahrscheinlichkeit einer Erkenntnis | umgesetzt: Tageswurf `min(350, pool * 1000 / (pool + halfSaturation))` je Kandidat, eigener Strom aus Seed, Tag und Kennung; Material fehlt → Tag vertan | `world_knowledge.c`, `/api/edge` „Der Pool wird zur Erkenntnis, nicht verbraucht" | — |
| Wissen ist nicht Fähigkeit | umgesetzt: Können 0–100 je Domäne, Fähigkeit `Können + Pool/25`, `CRAFTABLE`-Gate (`-29`), erkannte Rezepte liefern `Ertrag × (100 + Fähigkeit) / 100` | `world_skill.c`, `world_recipes.c`, `test_skill.c`, `/api/edge` „Die Erkenntnis schaltet die Herstellung frei" | Erfolgsschwelle `successSkill` am Experiment |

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
| Ketten von Folgen über Jahre | teilweise: Vorgeschichte, Regionsbesitz und Langzeitplan tragen Folgen; die Tagesregeln sind kurz | `world_history.c`, `world_longterm.c` | Ereignisse mit Ursache im Log |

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
| NPCs handeln selbstständig | teilweise: eigene Arbeitssuche im Tageslauf nach Weltlage, Fraktionstendenz und Hunger; Schalter und Tendenz gehören dem Host. Keine Berufe, keine Fehler | `world_npc.c`, `cpp-core/tests/test_npc.c` | Berufswechsel und Fehler als eigene Entscheidung |

## Skalierung und Plattform

| Aussage | Stand | Beleg | Nächster Schritt |
|---|---|---|---|
| Personen einzeln, Hintergrund als Kohorte | teilweise: Personenpfad bis Kappe 192 und Prüfbestand 150; Kohortenpfad fehlt | `test_population.c`, `content/kernel.json` | Kohortenausführung (Phase 2) |
| Beobachtung verändert nichts | umgesetzt: die Kamera liest nur Snapshots, der Kern kennt keine Sichtbarkeit | `world_queries.c`, `preview/` | — |
| Desktop-Host und spätere Plattformen | Desktop: Raylib-Host Gate 0 sowie M1–M4, M5.0–M5.5 und M6 belegt; `verify_m5.py` ist für M5.1–M5.5 inklusive M5.3-Dach PASS, `verify_roof_lod.py` zusätzlich für die Dachprüfung plus M6-LOD (Fenster, 144-Tick-Sequenz, 480×270-Letterbox, Klicks/Auswahl, Kern-Gelände, neun Stätten, Chunk-Weltbild, HUD im Bildschirmraum, Host-/CLI-Hashes, Kern-Tests grün ([Taskstatus](../09-planning/task-status.md))); `--world-live` zeigt die Karte bedienbar mit Anker-Zoom, Pan, Stättenklick, Arbeit, freier Platzierung, Räumen, Panels und Dachordnung in 480×270/2×/4×. Android/Browser: **kein Build**; Defold ist Archiv (D-79) | `host/`, `docs/08-validation/raylib-m4-evidence.md`, `docs/08-validation/m5-evidence.md`, `docs/09-planning/bilder/save-store-check.json`, `preview/` | First/Traufe belegt; Android/Browser als eigene Gates |
| Offline-first, lokale Spielstände, keine Anmeldung | teilweise: Kern-Save und -Load mit Hash, Desktop-SaveStore mit drei Slots belegt; Browser-IndexedDB, Export und Cloud fehlen | `world_persistence.c`, `host/save_store.c`, `preview/game.js` | Browser-Gate und Export/Cloud |
| Determinismus, reproduzierbare Ergebnisse | umgesetzt: fester Seed, eigener Zähler, Hash je Zustand, Goldhashes in der Prüfung | `determinism.c`, `test_perf.c` | Goldhashes je Zyklus neu messen und begründen |

## Nächste Scheiben

Die nächste Scheibe passt zur Vision und zur Roadmap; sie ist klein genug für
einen Zyklus mit Kern, Test und Beleg.

1. **M5 — Spielbarkeit im Weltbild (belegt).** Arbeit und Bauen am
   Stättenklick, freie Platzierung, Auswahl-/Inspektoransicht, Räume und Panels
   sind belegt; der Live-Nachweis einer Figur unter dem Fern-Dach ist in
   `verify_m5.py` (M5.3) und zusätzlich in `verify_roof_lod.py` PASS. Beleg: bedienbare Karte mit Bildmatrix und Hash,
   [M5-Beleg](../08-validation/m5-evidence.md). Scope, Dateien und Abnahme:
   [m5-scope.md](../09-planning/m5-scope.md).
2. **M6 — Wege, Agenten, Transport, LOD (belegt).** Der Kern liefert Route,
   Agentenposition, Wear, Cargo und LOD; `verify_m6.py` ist PASS. M6 bleibt
   post-MVP; die M5.3-Dachprüfung ist im M5-Verifier und zusätzlich in `verify_roof_lod.py` belegt.
3. **SaveStore (Phase 6, Desktop belegt).** Der Desktop-Adapter speichert drei
   Slots atomar, lädt hashgleich und hat ein Live-Menü; `--save-check` und
   `verify_save_store.py` sind PASS. Offen sind Android-/Browser-Save,
   Export/Import und Cloud-Sync.

Der Abgleich wird mit jedem Zyklus fortgeschrieben; „offen" bleibt offen, bis ein
Test es schließt.
