# Entscheidungsregister

Statusvokabular: VORGESCHLAGEN, IN_PRUEFUNG, ENTSCHIEDEN, PRAEZISIERT, ABGELEHNT, ERSETZT.

| ID | Status | Thema | Festlegung |
|---|---|---|---|
| D-01 | ERSETZT | Stack | Früher nativer Desktop-Java/LWJGL/OpenGL/Maven-Vorschlag; ersetzt durch D-33, dessen Plattformwahl nun von D-34 überprüft wird. |
| D-02 | ENTSCHIEDEN | Phasen | Genau eine Reihenfolge. Steht nur in content/kernel.json und simulation-kernel.md. |
| D-03 | ENTSCHIEDEN | Kamera | Kamera, FPS und Wanduhr sind kein Simulationsinput und nicht Teil des Zustandshash. |
| D-04 | ENTSCHIEDEN | PersonId | Vergabe bei Geburt oder Gründung aus Weltseed. Individualisierung vergibt nie neue Id. |
| D-05 | ENTSCHIEDEN | Modi | Nur INDIVIDUAL und AGGREGATED. Kein dritter Modus. Eine Person zählt genau einmal. |
| D-06 | ENTSCHIEDEN | Kohorten | Schlüssel nur settlementId, lifeStage, occupationBand. Obergrenze 3072. Keine versteckte Personenliste. |
| D-07 | ENTSCHIEDEN | Tick | 1 Tick = 10 Spielminuten. 144 Ticks = 1 Tag. Renderziel 60 FPS, davon entkoppelt. |
| D-08 | ENTSCHIEDEN | Geld | Konto plus Münz-Lot, doppelte Buchführung, Owner Economy, Schreiben nur in ECONOMY oder eigener INTAKE-Scheibe. |
| D-09 | ENTSCHIEDEN | Bootstrap | Handsammlung und Steinaxt sind Startrezepte. Pflug ist Erkenntnis und braucht Schmiede. |
| D-10 | ENTSCHIEDEN | Wissen | Siedlungspool ohne Personenobergrenze. Pipeline inklusive FAILED. Kein Forschungspunkt, kein sichtbarer Baum. |
| D-11 | ENTSCHIEDEN | Körper | Beruf driftet Stärke und Intellekt in milli-Punkten. Kinder regressieren zur Mitte. Mechaniker gleichen Bergbau aus. |
| D-12 | ENTSCHIEDEN | Lots | Zustände AVAILABLE, RESERVED, IN_TRANSIT, LOST, PLUNDERED, DAMAGED, CONSUMED. DELIVERED ist Event. |
| D-13 | ENTSCHIEDEN | Kausalkette | Bestand geht durch Logistik in Produktion. Produktion liest keine fernen Güter. |
| D-14 | ENTSCHIEDEN | Vorgeschichte | 40 Jahre nur als Kohorten, Wandbudget 2000 ms auf Referenzmaschine. Kein vollständiger Individualverlauf. |
| D-15 | ENTSCHIEDEN | Ebenen | World, Region, Settlement, Site, Cell. Ein geladenes Gebiet ist Scheduler-Scope, keine eigene Ebene. |
| D-16 | ENTSCHIEDEN | Priorität | Sortierung tick, phase, priorityClass, sequence, commandId. Klassen PLAYER, INSTITUTION, INDIVIDUAL, BACKGROUND. |
| D-17 | ERSETZT | Schnittstelle | Kohorten existieren ab erstem Simulationsskelett, nicht als späterer Umbau. Ersetzt durch D-28. |
| D-28 | ENTSCHIEDEN | Kohorten MVP | Kohorten existieren erst ab Phase 2. MVP mit 48 Individuen kommt ohne Kohorten aus. |
| D-29 | ENTSCHIEDEN | MVP-Meilenstein | MVP: „Zehn Spieltage, Spieler sammelt 42 Nahrung, überlebt Tag 1–10.“ |
| D-30 | ENTSCHIEDEN | Maßstab | Bis 16 Regionen, 100000 Menschen Entwurfskappe, höchstens 500 Individuen pro Siedlung. |
| D-31 | ENTSCHIEDEN | Oberfläche | Spieler sieht Freischaltungen und Engpässe. Baum und Pools nur im Debug. |
| D-32 | ENTSCHIEDEN | Recht | Spieler erlässt Gesetze. Besetztes Gericht wendet sie an. Vorher ist Spieler das Gericht. |
| D-33 | ERSETZT | Plattform und Hybrid-Speicher | Der bisherige Java/libGDX/GWT-Vorschlag wird von D-34 neu bewertet. |
| D-34 | VORGESCHLAGEN | Engine, Core, Hosting | Defold für Android/Browser, Desktop ergänzend; engine-unabhängiger C++-Simulationskern über kleine Native Extension; Lua nur Engine-/UI-/Input-Glue. Lokal/offline first. Cloudflare Pages als Web-Auslieferung, Workers und Datendienste nur bei Bedarf. Abnahme durch Android-/HTML5-POC, identisches Replay, Save roundtrip, Build-Privacy und reale Performanceprofile. Noch nicht final beschlossen. |

D-34 wird erst ENTSCHIEDEN, wenn die Abnahmekriterien in native-engine.md und testing-strategy.md mit tatsächlichen Build-/Runtime-Belegen bestanden sind. Bei einem Scheitern wird der Stack-Vorschlag neu bewertet, nicht durch weitere Features kaschiert.
