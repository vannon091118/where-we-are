# Architektur

Vier Trennungen:

1. Simulation kennt keine Fenstergröße und keine Plattform-API.
2. Jeder Zustand hat einen Owner.
3. Commands bitten, Events berichten, Queries lesen.
4. Darstellung rastert Zeichnungen und zeigt Strings. Sie führt keine Regeln ein.

## Plattformvorschlag

Defold als gemeinsames Engine-Projekt für Android und Browser, Desktop ergänzend. Die Simulationslogik liegt in einem eigenständigen C11-Kern mit C-ABI, der von einer kleinen C++-Native-Extension-Brücke aufgerufen wird. Lua übernimmt Engine-Integration, Eingabe, UI und Darstellung. Der Stack ist mit D-34 entschieden und noch nicht durch Builds bestätigt.

Lokale Speicherung ist immer verfügbar. Optionale Cloud-Synchronisierung transportiert versionierte Saves und Replay-Logs; sie ist keine Voraussetzung zum Spielen und führt divergierende Spielstände nicht automatisch zusammen.

Die Reihenfolge eines Ticks hat eine Datei: [simulation-kernel.md](simulation-kernel.md). Owner: [system-inventory.md](system-inventory.md). Plattformen: [platform-architecture.md](../07-engine/platform-architecture.md). Online-Dienste: [online-services.md](../07-engine/online-services.md).
