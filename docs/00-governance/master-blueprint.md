# Master Blueprint

Pre-0.1. Diese Datei ist die Karte, nicht eine zweite Spezifikation. Sie wiederholt keine Mengen. Widerspricht sie einem Vertrag, gilt der Vertrag, und die Karte wird am selben Tag repariert.

Kanon-Reihenfolge der Phasen steht ausschließlich in `docs/04-architecture/simulation-kernel.md`.

## Spiel

Der Spieler führt eine Siedlung indirekt. Menschen haben eine Id, einen Körper und eine Arbeit. Die Welt läuft weiter, wenn niemand hinsieht, aber das Hinsehen verändert sie nicht. Auswahl schon: das ist ein Befehl und steht im Log.

Pfeiler: [docs/01-vision/design-pillars.md](../01-vision/design-pillars.md). Start: [docs/02-gameplay/start-slice.md](../02-gameplay/start-slice.md).

## Takt

Ein Tick ist Simulationszeit, kein Frame. Geschwindigkeit ändert, wie viele Ticks eine reale Sekunde bekommt, nicht, was ein Tick bedeutet. Vertrag: [simulation-kernel.md](../04-architecture/simulation-kernel.md). Daten: `content/kernel.json`.

## Menschen

Jede lebende Person hat eine kompakte Identität. Entweder ist sie individuell oder in genau einer Kohorte. Die Kohorte hat Zähler und Verteilungen, keine geheime Personenkartei. Individualisieren heißt: diesen Zähler um eins senken und den vorhandenen Datensatz aufklappen. Vertrag: [population-lifecycle.md](../05-simulation/population-lifecycle.md).

## Arbeit und Güter

Produktion konsumiert nur, was am Ort liegt. Logistik bringt es hin. Die erste Axt entsteht aus Ast, Stein und Feuerstein, ohne Schmiede. Der erste Pflug entsteht nicht aus einem Balken. Vertrag: [economy-logistics-contract.md](../02-gameplay/economy-logistics-contract.md).

## Wissen und Körper

Tage auf dem Feld füllen einen Pool der Siedlung. Es gibt keine persönliche Forschungsobergrenze. Irgendwann wird ein Experiment fällig. Gelingt es, kennt die Siedlung den Pflug. Bauen kann ihn nur eine Schmiede mit Eisen. Bauern werden etwas stärker, Bergleute stärker und ein wenig stumpfer, Mechaniker ziehen den Verstand wieder hoch. Kinder erben das gemischt und zur Mitte gezogen. Der Spieler sieht die neue Erkenntnis, nicht den Baum. Vertrag: [skills-knowledge-innovation.md](../05-simulation/skills-knowledge-innovation.md).

## Plattform

Desktop ist der erste belegte Host. D-71 legt Raylib 5.5 fest: Der C11-Kern wird direkt über sein C-ABI gelinkt, Fenster, Eingabe, UI und Darstellung gehören dem Host. Gate 0 ist mit Fenster, PNG und `run.json` belegt; M1 mit der 144-Tick-Sequenz und identischem Host-/CLI-Hash; M2 mit 480×270-Renderpuffer, Letterbox und erster Bedienung; M3 mit der UI-Schale aus Status, Auswahl, Arbeit und Ereignissen. Android und Browser sind spätere, eigene Gates; Defold bleibt als Zwischenstand liegen. D-34 und D-49 sind ersetzt. Verträge: [native-engine.md](../07-engine/native-engine.md), [platform-architecture.md](../07-engine/platform-architecture.md).

Die Simulation bleibt offline spielbar. Cloudflare Pages ist als statische Web-Auslieferung vorgesehen; Worker, Datenbanken und Sync kommen nur für ein konkretes Online-Feature hinzu. Vertrag: [online-services.md](../07-engine/online-services.md).

## Darstellung

Agenten liefern Pixel als Text. Ein Build-Schritt wird daraus Engine-Texturen/Atlanten erzeugen. Gepflegt werden die JSON-Quellen und die zentrale Palette. Vertrag: [agent-drawing-system.md](../07-engine/agent-drawing-system.md) und [asset-pipeline.md](../07-engine/asset-pipeline.md).

## Wer schreibt

| Owner | Wahrheit |
|---|---|
| Kernel | Takt, Command-Warteschlange, Owner-Reihenfolge in INTAKE |
| World | Karte, Klima, Kalender, Zellen, Verderb der Welt |
| Population | PersonId, Haushalte, Modi, Kohorten, Bedürfnisse, Traits |
| Labor | Arbeitsaufträge und Schichtwahl |
| Logistics | Lots, Transporte, Lagerort |
| Production | Rezeptausführung, Output-Lots an Logistics übergeben via Command |
| Economy | Konten, Münzen, Preise, Löhne, Steuern |
| Knowledge | Praxispools, Experimente, Entdeckungen |
| Society | Gruppen, Forderungen, Kultur |
| Law | Gesetze und Fälle |
| Relations | Vertrauenskanten |
| Security | Bedrohungen, Verbände, Kämpfe |
| Persistence | Snapshots, Log, Zustandshash |
| Presentation | liest nur Snapshots, schreibt keine Simulationswahrheit |
| Input | legt Spielercommands in die Warteschlange, schreibt keinen Weltzustand |

Abhängigkeiten: [system-dependency-map.md](../04-architecture/system-dependency-map.md). Funktionskanten: [function-graph.md](../11-interfaces/function-graph.md).
