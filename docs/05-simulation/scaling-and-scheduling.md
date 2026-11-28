# Skalierung

100.000 ist ein Architekturziel, kein Pre-0.1-Leistungsversprechen. Benchmarks sind nur mit dem in content/kernel.json genannten Referenzprofil abnehmbar.

## Aggregierte Ausführung

Kohorten werden je Settlement geführt. Aggregierte Produktionsbatches verwenden dieselben Rezept-, Site-, Lot-, Werkzeug- und Skill-Verträge wie individuelle Arbeit. Der Aggregatresolver führt keine versteckte Personenliste und erzeugt keine PersonIds. Praxis entsteht aus der tatsächlichen Rezeptaktivität.

## Hashkosten und Plattformprofile

COMMIT hasht nur dirty canonical sections. Vollständige Reconciliation erfolgt bei Snapshot, Save und Replay-Ende. Identitätsrecords bleiben persistiert und zählen zum Speicherbudget, werden aber nicht pro Tick vollständig neu gescannt. Android bleibt ohne genehmigtes Referenzgerät UNVERIFIZIERT. Maximalgeschwindigkeit ist bis Messungen 3x; 10x ist wegen des 800-ms-CPU-Aufwands pro Sekunde bei 100 Ticks/s und 8ms/Tick nicht freigegeben.
