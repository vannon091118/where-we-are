# Architektur

Vier Trennungen:

1. Simulation kennt keine Fenstergröße und keine Plattform-API.
2. Jeder Zustand hat einen Owner.
3. Commands bitten, Events berichten, Queries lesen.
4. Darstellung rastert Zeichnungen und zeigt Strings. Sie führt keine Regeln ein.

## Plattform

Raylib 5.5 ist der Desktop-Host (D-71). Die Simulationslogik liegt in einem eigenständigen C11-Kern mit C-ABI; der Host linkt ihn direkt und liest Views. Fenster, Eingabe, UI und Darstellung gehören dem Host, nicht dem Kern. Gate 0 ist mit Fenster, PNG und `run.json` belegt; M1 mit der 144-Tick-Sequenz, Start-/End-PNG und identischem Host-/CLI-Hash; M2 mit 480×270-Renderpuffer, ganzzahliger Letterbox und erster Bedienung; M3 mit der UI-Schale aus Status, Auswahl, Arbeit und Ereignissen. Android und Browser sind spätere, eigene Gates; Defold ist Archiv (D-79) und nicht im Build. D-34 und D-49 sind ersetzt.

Lokale Speicherung ist immer verfügbar. Optionale Cloud-Synchronisierung transportiert versionierte Saves und Replay-Logs; sie ist keine Voraussetzung zum Spielen und führt divergierende Spielstände nicht automatisch zusammen.

Die Reihenfolge eines Ticks hat eine Datei: [simulation-kernel.md](simulation-kernel.md). Owner: [system-inventory.md](system-inventory.md). Plattformen: [platform-architecture.md](../07-engine/platform-architecture.md). Online-Dienste: [online-services.md](../07-engine/online-services.md).
