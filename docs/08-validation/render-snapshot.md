# Render-Snapshot (kanonische Render-Ansicht)

## Zweck

Dieses Dokument definiert die kanonische Render-Ansicht: was der Renderer aus dem Simulationszustand darstellen darf. Sie ist Teil der visuellen Wahrheit (docs/01-vision/design-pillars.md Pfeiler 8 "Sichtbare Wahrheit") und steht unter demselben Belegvorbehalt wie docs/08-validation/visual-truth.md.

Gate 0, M1, M2 und M3 sind für den Desktop-Host bestanden. M2 zeichnet in einen 480×270-Renderpuffer und präsentiert ihn mit Nearest-Neighbor und ganzzahliger Skalierung zentriert im Fenster; bei 1280×720 ist das 2× mit 160/90-Letterbox. M3 ergänzt Status, Auswahl, Arbeit und Ereignisse aus Kern-Views, bleibt aber eine UI-Schale ohne Kamera und Karte. Android und Browser haben weiterhin keine kanonische Ansicht.

## Quelle der Wahrheit

Der Renderer liest ausschließlich Simulations-Snapshots (siehe content/kernel.json, Felder snapshotEveryTicks / snapshotKeep) und baut daraus die Ansicht. Der Renderer darf den Simulationszustand nicht verändern. Keine Fachlogik, keine Entscheidungen und kein Simulationszustand im Renderer.

## Kanonischer Inhalt

Eine Render-Ansicht besteht aus:

- einem renderbaren Snapshot des Weltzustands (Zellen, Stätten, Bestände, Individuen-/Kohorten-Ansicht),
- dem Tick und der Simulationszeit,
- dem kanonischen Snapshot-Hash (SHA-256; Save-Checksum sind die ersten 4 Bytes, siehe content/kernel.json hashPolicy),
- der aktuellen Simulationsgeschwindigkeit (siehe content/kernel.json speeds sowie speedSemantics in content/strings.json).

## Gate-0-Abnahme

Für den Desktop gelten Screenshots und Frames aus dem echten Raylib-Host als visueller Beleg; Gate 0 liegt in `docs/09-planning/bilder/gate0-window.png`, M1 in `raylib-m1-start.png`/`raylib-m1-end.png`, M2 in `raylib-m2-scaled.png`/`raylib-m2-interaction.png`, M3 in `raylib-m3-shell.png`/`raylib-m3-interaction.png`/`raylib-m3-events.png`. Für Android und Browser gilt das erst nach ihrem eigenen Gate. Der kanonische Simulationsnachweis bleibt der Replay-Hash über gleichen Seed und gleiche Command-Folge, nicht das Bild.

## Nicht Teil dieses Dokuments

Keine UI-Entwürfe, keine DOM-Struktur, keine separate Web-Mock-Oberfläche und keine Darstellung als Ersatz für Simulationskorrektheit.
