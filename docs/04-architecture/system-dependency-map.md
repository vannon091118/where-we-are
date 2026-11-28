# Abhängigkeiten

Pfeile sind Lesen oder Commands, nie fremdes Schreiben.

```text
World
  → Population, Logistics, Security
Population
  → Labor, Society, Knowledge, Relations
Labor
  → Production, Logistics
Logistics
  → Production
Production
  → Logistics
Production
  → Knowledge
Knowledge
  → Production
Economy
  → Labor, Logistics
Society
  → Law, Relations
Law
  → Security, Society
Security
  → Population, Logistics
Persistence
  liest alle Owner am Ende des Ticks
Presentation
  liest Snapshots, Ende der Liste
```

Die Kante Logistics nach Production ist die Eingabe der Arbeit. Die Kante Production nach Logistics ist das neue Lot. Beide müssen existieren. Eine Kette, die nur aus dem Lager in den Transport zeigt und nie zurück zur Werkbank, ist die alte, falsche Karte.
