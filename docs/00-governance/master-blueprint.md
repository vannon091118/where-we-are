# Master Blueprint

Pre-0.1. Diese Datei ist die Karte, nicht eine zweite Spezifikation. Sie wiederholt keine Mengen. Widerspricht sie einem Vertrag, gilt der Vertrag, und die Karte wird am selben Tag repariert.

Kanon-Reihenfolge der Phasen steht ausschließlich in `docs/04-architecture/simulation-kernel.md`.

## Spiel

Der Spieler lebt in und führt eine Zivilisation indirekt. Er baut Städte und Festungen selbst in einer fortlaufenden 2D-Draufsicht. Bevölkerung, Objekte, Transport, Armeen und Schlachten teilen dieselbe Welt und laufen gleichzeitig; Kämpfe halten den Stadtbetrieb nicht an. Die Welt läuft weiter, wenn niemand hinsieht, aber Hinsehen oder Zoomen verändert sie nicht.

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

Desktop ist der erste belegte Host. D-71 legt Raylib 5.5 fest: Der C11-Kern wird direkt über sein C-ABI gelinkt, Fenster, Eingabe, UI und Darstellung gehören dem Host. Gate 0 ist mit Fenster, PNG und `run.json` belegt; M1 mit der 144-Tick-Sequenz und identischem Host-/CLI-Hash; M2 mit 480×270-Renderpuffer, Letterbox und erster Bedienung; M3 mit der UI-Schale aus Status, Auswahl, Arbeit und Ereignissen. Android und Browser sind spätere, eigene Gates; Defold ist Archiv (D-79) und nicht im Build. D-34 und D-49 sind ersetzt. Verträge: [native-engine.md](../07-engine/native-engine.md), [platform-architecture.md](../07-engine/platform-architecture.md).

Die Simulation bleibt offline spielbar. Cloudflare Pages ist als statische Web-Auslieferung vorgesehen; Worker, Datenbanken und Sync kommen nur für ein konkretes Online-Feature hinzu. Vertrag: [online-services.md](../07-engine/online-services.md).

## Darstellung

Die verbindliche Art Direction ist eine helle, naturalistische Comic-Pixelwelt mit 90°-Draufsicht, offenen eingerichteten Räumen ohne Dächer, gut lesbaren Figuren und klaren physischen Handlungen. Sie passt sich Wetter und Zustand der Welt an. Agents zeichnen weiter als JSON-Pixelquellen mit der vorhandenen base-Palette; der bestehende Atlas-Build und Raylib-Renderpfad bleiben bestehen. Die zentrale Spezifikation ist der [visuelle Stil- und Lesbarkeitsvertrag](../01-vision/visual-style-contract.md). Technik: [agent-drawing-system.md](../07-engine/agent-drawing-system.md), [asset-pipeline.md](../07-engine/asset-pipeline.md).

## Wer schreibt

Die Owner und ihre Zuständigkeiten stehen im [Systeminventar](../04-architecture/system-inventory.md) (OWNER-KANON). Dieser Blueprint wiederholt sie nicht.

Abhängigkeiten: [system-dependency-map.md](../04-architecture/system-dependency-map.md). Funktionskanten: [function-graph.md](../11-interfaces/function-graph.md).
