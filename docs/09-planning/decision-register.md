# Entscheidungsregister

Alle Einträge sind geschlossen. Statusvokabular: VORGESCHLAGEN, IN_PRUEFUNG, ENTSCHIEDEN, PRAEZISIERT, ABGELEHNT, ERSETZT.

| ID | Status | Thema | Festlegung |
|---|---|---|---|
| D-01 | ERSETZT | Stack | Ursprünglich Java 21, LWJGL 3, OpenGL 3.3 Core, Maven. Ersetzt durch D-33. |
| D-02 | ENTSCHIEDEN | Phasen | Genau eine Reihenfolge. Steht nur in content/kernel.json und simulation-kernel.md. |
| D-03 | ENTSCHIEDEN | Kamera | Kamera, FPS und Wanduhr sind kein Simulationsinput und nicht Teil des Zustandshash. |
| D-04 | ENTSCHIEDEN | PersonId | Vergabe bei Geburt oder Gründung aus Weltseed. Individualisierung vergibt nie eine neue Id. |
| D-05 | ENTSCHIEDEN | Modi | Nur INDIVIDUAL und AGGREGATED. Kein dritter Modus. Eine Person zählt genau einmal. |
| D-06 | ENTSCHIEDEN | Kohorten | Schlüssel nur regionId, lifeStage, occupationBand. Obergrenze 384. Keine versteckte Personenliste. |
| D-07 | ENTSCHIEDEN | Tick | 1 Tick = 10 Spielminuten. 144 Ticks = 1 Tag. Renderziel 60 FPS, davon entkoppelt. |
| D-08 | ENTSCHIEDEN | Geld | Konto plus Münz-Lot, doppelte Buchführung, Owner Economy, Schreiben nur in ECONOMY oder eigener INTAKE-Scheibe. |
| D-09 | ENTSCHIEDEN | Bootstrap | Handsammlung und Steinaxt sind Startrezepte. Der Pflug ist eine Erkenntnis und braucht eine Schmiede. |
| D-10 | ENTSCHIEDEN | Wissen | Siedlungspool ohne Personenobergrenze. Pipeline inklusive FAILED. Kein Forschungspunkt, kein sichtbarer Baum. |
| D-11 | ENTSCHIEDEN | Körper | Beruf driftet Stärke und Intellekt in milli-Punkten. Kinder regressieren zur Mitte. Mechaniker gleichen den Bergbau aus. |
| D-12 | ENTSCHIEDEN | Lots | Zustände AVAILABLE, RESERVED, IN_TRANSIT, LOST, PLUNDERED, DAMAGED, CONSUMED. DELIVERED ist ein Event. |
| D-13 | ENTSCHIEDEN | Kausalkette | Bestand geht durch Logistik in die Produktion. Produktion liest keine fernen Güter. |
| D-14 | ENTSCHIEDEN | Vorgeschichte | 40 Jahre nur als Kohorten, Wandbudget 2000 ms auf der Referenzmaschine. Ersetzt den Satz der vollständig individuellen Vorgeschichte. |
| D-15 | ENTSCHIEDEN | Ebenen | World, Region, Settlement, Site, Cell. Ein geladenes Gebiet ist Scheduler-Scope, keine eigene Ebene. |
| D-16 | ENTSCHIEDEN | Priorität | Sortierung tick, phase, priorityClass, sequence, commandId. Klassen: PLAYER, INSTITUTION, INDIVIDUAL, BACKGROUND. |
| D-17 | ENTSCHIEDEN | Schnittstelle | Kohorten existieren ab dem ersten Simulationsskelett, nicht als späterer Umbau. |
| D-18 | ENTSCHIEDEN | Budgets | Tickziele in kernel.json sind Abnahmeschwellen, keine behaupteten Messwerte. |
| D-19 | ENTSCHIEDEN | Begriffe | Kostenklasse, Relevanz, Verdichtung und Hash sind in scaling und persistence definiert. |
| D-20 | ENTSCHIEDEN | Snapshots | Alle 1440 Ticks, zusätzlich bei Spieler-Save. Drei Snapshots bleiben. |
| D-21 | ENTSCHIEDEN | Recht | Der Spieler erlässt Gesetze. Ein besetztes Gericht wendet sie an. Vorher ist der Spieler das Gericht. |
| D-22 | ENTSCHIEDEN | Speicherformat | Versionierter Binärsnapshot plus Command-Log. Keine relationale Sim-Datenbank. |
| D-23 | ENTSCHIEDEN | Hotzone | 500 nichtleere Zeilen. Eine Datei, die über der Grenze liegt und schrumpft, blockiert nicht. |
| D-24 | ENTSCHIEDEN | Start | 48 Personen, eine Siedlung, konkrete Lagerzahlen in start-state.json. |
| D-25 | ENTSCHIEDEN | Maßstab | Bis 16 Regionen, 100000 Menschen Entwurfskappe, höchstens 500 Individuen pro Siedlung. |
| D-26 | ENTSCHIEDEN | Oberfläche | Der Spieler sieht Freischaltungen und Engpässe. Den Baum und die Pools nur im Debug. |
| D-27 | ENTSCHIEDEN | Statusworte | VORGESCHLAGEN, IN_PRUEFUNG, ENTSCHIEDEN, PRAEZISIERT, ABGELEHNT, ERSETZT. |
| D-28 | ENTSCHIEDEN | Menü | Der Eintrag heißt Neues Leben. |
| D-29 | ENTSCHIEDEN | Zufall | SHA-256-Zählerstände, Festkomma, keine Hash-Iteration, kein globaler Zufall. |
| D-30 | ENTSCHIEDEN | Ordner | Vorlagen bleiben in 10-templates, Verträge in 11-interfaces. Ein Wirtschaftsdokument, nicht zwei. |
| D-31 | ENTSCHIEDEN | Preflight | Eine Python-Prüfung. PowerShell startet sie nur. Ohne Interpreter ist das Ergebnis eine Blockade, kein stilles Bestehen. |
| D-32 | ENTSCHIEDEN | Auswahl | SelectPerson und SelectCohortMember sind Commands. Nur sie individualisieren auf Spielerwunsch. |
| D-33 | ENTSCHIEDEN | Plattformen und Hybrid-Speicher | Gemeinsamer Java-Core mit libGDX: Android und Browser gleichberechtigt, Desktop als Entwicklungs-/Zusatzplattform. Gradle Wrapper, JUnit 5. HTML5 über GWT; gemeinsamer Core bleibt im unterstützten GWT-Java/API-Subset. Lokale Saves sind primär (Android-Dateispeicher, Browser-IndexedDB, Desktop-Dateispeicher); Cloud-Sync optional, offline spielbar, divergierende Saves werden nicht automatisch zusammengeführt. |

Ersetzt und damit nicht mehr gültig:

- D-01: native Desktop-Anwendung als einziges Ziel, direktes LWJGL-/OpenGL- und Maven-Setup
- der Satz, die Vorgeschichte sei individuell vollständig simuliert
- der Satz, Beobachtung individualisiere
- der Satz, wiederholte Arbeit ändere den Intellekt nicht
- zwei Phasenlisten, drei Bevölkerungsmodi, ein Kohortenschlüssel aus acht Merkmalen
- offene Nummern zu Stack, Speicherformat, Takt, Start, Maßstab, Oberfläche, Recht und Plattformen

`PRAEZISIERT` wird in dieser Fassung nicht gebraucht. Die Sätze sind eng genug, um gebaut zu werden, oder sie stehen in JSON.
