# Architektur

Vier Trennungen:

1. Simulation kennt keine Fenstergröße und keine Plattform-API.
2. Jeder Zustand hat einen Owner.
3. Commands bitten, Events berichten, Queries lesen.
4. Darstellung rastert Zeichnungen und zeigt Strings. Sie führt keine Regeln ein.

Eine gemeinsame Java-Core-Codebasis wird über libGDX auf Android, Browser und Desktop ausgegeben. Plattformmodule besitzen nur Launcher, Eingabe-, Lebenszyklus-, Speicher- und optionale Cloudadapter. Die Simulation kennt weder Android noch Browser noch Desktop.

Lokale Speicherung ist immer verfügbar. Optionale Cloud-Synchronisierung transportiert versionierte Saves und Replay-Logs; sie ist keine Voraussetzung zum Spielen und führt divergierende Spielstände nicht automatisch zusammen.

Die Reihenfolge eines Ticks hat eine Datei: [simulation-kernel.md](simulation-kernel.md). Owner: [system-inventory.md](system-inventory.md). Plattformen: [platform-architecture.md](../07-engine/platform-architecture.md).
