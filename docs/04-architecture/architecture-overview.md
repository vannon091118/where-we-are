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


## Ein Weltzustand, mehrere gleichzeitige Vorgänge

Die Engine stellt keine getrennten Spiele für Stadtbau, Alltag, Logistik, Weltkarte und Krieg bereit. Diese Systeme lesen und verändern dieselbe Welt über ihre jeweiligen Owner und dieselbe feste Tick-Reihenfolge. Während der Spieler baut, laufen Bewohner, Transporte, Marschverbände und Schlachten weiter. Die Darstellung darf einen Bereich hervorheben oder Details vereinfachen; sie darf keinen anderen Zustand erzeugen oder Vorgänge anhalten.

## Präsentation und visuelle Identität

Raylib 5.5 bleibt nativer Desktop-Host, der C11-Kern bleibt die Quelle der Simulationswahrheit. Die gewünschte Bildsprache ist eine helle naturalistische Comic-Pixelwelt in 90°-Draufsicht. Gebäude bleiben offen und eingerichtet sichtbar, ohne Dach-Overlay. Physische Arbeit, Ladung, Transport und militärische Bewegung brauchen sichtbare Weltobjekte und Akteure.

Die neue Bildsprache führt **keine neue Grafikpipeline** ein. JSON-Zeichnungen, base-Palette, Atlasindex, bestehende Chunk-Bakes, Animationsclips, Point-Filter und Raylib-Loader bleiben die Produktionskette. Verbindlich: [visueller Stil- und Lesbarkeitsvertrag](../01-vision/visual-style-contract.md).
