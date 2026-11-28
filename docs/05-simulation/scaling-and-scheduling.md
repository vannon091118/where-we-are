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
