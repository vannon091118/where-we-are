# Skalierung

Hunderttausend ist ein Architekturziel mit einer Abnahmeschwelle, kein Versprechen, dass Pre-0.1 das schon rechnet. Die Schwellen stehen in `content/kernel.json` als Median der Tickzeit auf der dort beschriebenen Maschine, headless. Wer sie als gemessen ausgibt, lügt, bis ein Protokoll existiert.

## Was teuer sein darf

Heiße Individuen bewegen sich und arbeiten jeder Tick. Kohorten schreiben Histogramme alle 144 Ticks. Wegfindung im Nahbereich nur für HOT. Zwischen Siedlungen reicht der regionale Graph.

## Relevanz

Formel und Klassen stehen im Kern. Hier steht, was „relevante Weltänderung“ für Wege heißt: eine Zelle ändert Begehbarkeit, eine Stätte ändert ihren Fußabdruck, oder eine Straße ändert ihre Stufe. Ein vorbeigehender Mensch invalidiert keine Pfade.

## Kostenklasse

Siehe Systemverträge. Der Scheduler lehnt `EXPENSIVE` auf einer Kohorte ab.

## Parallelität

Worker schreiben Puffer. Der Owner mischt sie sortiert in seiner Phase. Kein gemeinsamer Zufallsstrom ohne eigenen Indexbereich je Worker: der Indexbereich wird vor dem Tick zugeteilt, nicht beim Ziehen vergeben.

## Profile

48, 150, 500, 10000, 100000. Die 48 sind das Startleben. Die 150 sind die Unterkante der dauerhaft individuellen Spielersiedlung. Die 500 sind die Kappe pro Siedlung. Darüber Kohorten. Weltweit höchstens 2000 Individuen, inklusive Karren und Kampf.

Die Referenzmaschine steht im Kernel-JSON. Ohne diese Maschine ist ein Benchmark ein Anekdote und gilt nicht als Abnahme.

## Aggregierte Ausführung und Hashkosten

Kohorten werden je Settlement geführt. Aggregierte Produktionsbatches verwenden dieselben Rezept-, Site-, Lot-, Werkzeug- und Skill-Verträge wie individuelle Arbeit. Der Aggregatresolver führt keine versteckte Personenliste und erzeugt keine PersonIds. Praxis entsteht aus der tatsächlichen Rezeptaktivität.

COMMIT hasht nur dirty canonical sections. Vollständige Reconciliation erfolgt bei Snapshot, Save und Replay-Ende. Identitätsrecords bleiben persistiert und zählen zum Speicherbudget, werden aber nicht pro Tick vollständig neu gescannt.

## Plattformprofile

Android bleibt ohne genehmigtes Referenzgerät UNVERIFIZIERT. Maximalgeschwindigkeit ist bis Messungen 3x; 10x ist wegen des 800-ms-CPU-Aufwands pro Sekunde bei 100 Ticks/s und 8ms/Tick nicht freigegeben.

## Erste gemessene Zahlen (Zyklus 19)

Werkzeug: `cpp-core/bench/bench_tick.c`, gebaut von `make -C cpp-core` als `build/bench_tick`. Es baut die gesättigte Welt aus `cpp-core/tests/saturated_world.h` (alle `SIMCORE_MAX_CITIZENS = 192` Bürger, alle `SIMCORE_MAX_SITES = 32` Stätten, Seed 2026), tickt und misst die Wanduhrzeit außerhalb der Simulation. Jede Runde baut die Welt frisch. Aufruf: `./cpp-core/build/bench_tick 20000 4`.

Vergleich: derselbe Benchmark-Quelltext, einmal gegen den Kern von `ba13ae7` (vor der Änderung) und einmal gegen den aktuellen Kern, abwechselnd gelaufen, je drei Aufrufe mit vier Runden. Angegeben ist der Median der zwölf Runden; die VM schwankt zwischen Läufen um bis zu 20 %, darum steht das Minimum daneben.

Bedingungen: Entwicklungs-VM, x86_64, Linux, ein Thread, `-O2 -std=c11`. **Die Referenzmaschine aus `content/kernel.json` ist das nicht** — die Zahlen gelten für den Vorher/Nachher-Vergleich, nicht als Abnahme gegen `tickBudgetMsMedian`.

| Lage (192 Bürger) | vorher Median | vorher min | nachher Median | nachher min | Faktor (Median) |
|---|---|---|---|---|---|
| 32 Stätten, alle bei Arbeit | 2496 ns/Tick | 2129 | 1296 ns/Tick | 1255 | 1,93 |
| 32 Stätten, ohne Arbeitsplatz | 2656 ns/Tick | 2250 | 1280 ns/Tick | 1251 | 2,08 |
| nur Lager (1 Stätte), ohne Arbeit | 2244 ns/Tick | 2109 | 1272 ns/Tick | 1237 | 1,77 |

Befund aus der Zerlegung: die Stättensuche ist **nicht** der heiße Pfad. 32 Stätten gegen ein Lager liegen in beiden Ständen im Rauschen (Minima 2250 gegen 2109 vorher, 1251 gegen 1237 nachher); Arbeit an Stätten kostet wenige Prozent. Der heiße Pfad war der Bürger-Tick selbst: der Bedürfniszuwachs lief als `while`-Schleife, bei `hungerPerDay = 1000` und `ticksPerDay = 144` rund siebenmal je Bürger und Tick (Erholung rund dreimal). Behoben durch Quotient und Rest, einmal in `init` und `load` berechnet (`world_cache_need_steps` in `simcore/src/world_needs.c`), im Tick nur zwei Additionen und zwei Vergleiche. Deshalb bleiben `find_site` und `find_citizen` linear: bei 32 Stätten und 192 Bürgern ist der Scan messbar bedeutungslos, und eine Binärsuche ohne Messung wäre Aufwand ohne Wirkung.

Ergebnis: rund **halbe Tickzeit** bei unverändertem Zustand. Der Hash der gesättigten Welt nach 20000 Ticks ist vor und nach dem Umbau identisch (`e1fc86b9…` mit Arbeit, `bd778f01…` ohne); `cpp-core/tests/test_perf.c` hält beide Werte fest und prüft den Zuwachs zusätzlich gegen die alte Schleife sowie über Save/Load. Eine Mutationsprobe (Rest verworfen) macht drei dieser Prüfungen rot.

Offen: Messung auf der Referenzmaschine, Profile 500/10000/100000 nach dem Kohortenpfad, und die Zerlegung der verbleibenden ~6,7 ns je Bürger (Handlungswechsel, Mahlzeit, Arbeit). Bei 10 Ticks/s, wie `content/kernel.json` sie für 1x nennt, sind 192 Bürger 0,013 ms je Sekunde Rechenzeit.


## Visuelles LOD und physische Kontinuität

Render-LOD ist unabhängig von HOT, PERIODIC, EVENT, RARE und vom Modus INDIVIDUAL/AGGREGATED. LOD darf Spritegröße, Animationsfrequenz, Schatten, Partikel und Detailzeichnung reduzieren. Es darf keine Bewohneridentität, Weltposition, Route, Fracht, Objektbelegung, Formation oder Simulationswirkung entfernen.

Die sichtbare Szene wird nach Sichtbarkeit und Detailbedarf budgetiert. Bei großer Entfernung dürfen Figuren im Bild zu Clustern/Dichteformen zusammenfallen; diese Gruppierung ist keine neue Simulationskohorte und keine neue Quelle für Ressourcen oder Ereignisse. Beim Heranzoomen werden dieselben Weltentitäten aus ihren gespeicherten Zuständen wieder einzeln dargestellt.

Physische Arbeit, Transport und Kampf bleiben ortsgebunden. Ein Hintergrund-Batch darf dieselben Rezept-, Site-, Lot- und Erhaltungsregeln effizient ausführen, aber keinen sichtbaren Einzelvorgang vortäuschen oder Güter an einen entfernten Ort teleportieren. Wird ein Vorgang individuell sichtbar oder spielrelevant, muss der zugehörige Akteur mit stabiler Identität, Position und tatsächlichem Interaktionsziel verfügbar sein.

Die Art-, Wetter- und Zoomregeln stehen ausschließlich im [visuellen Stil- und Lesbarkeitsvertrag](../01-vision/visual-style-contract.md). Diese Datei definiert die Rechenbudgets, nicht die Farbgestaltung.
