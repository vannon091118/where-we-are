# Render-Snapshot (kanonische Render-Ansicht)

## Zweck

Dieses Dokument definiert die kanonische Render-Ansicht: was der Renderer aus dem Simulationszustand darstellen darf. Sie ist Teil der visuellen Wahrheit (docs/01-vision/design-pillars.md Pfeiler 8 "Sichtbare Wahrheit") und steht unter demselben Belegvorbehalt wie docs/08-validation/visual-truth.md.

Gate 0 und M1 sind für den Desktop-Host bestanden. M1 zeigt einen echten Start- und Endzustand aus dem Kern (Tick 0 und Tick 144), noch ohne Bedienung und ohne 480×270-Puffer. Die kanonische Render-Ansicht mit 480×270 und ganzzahliger Skalierung wird mit M2 verbindlich. Android und Browser haben weiterhin keine kanonische Ansicht.

## Quelle der Wahrheit

Der Renderer liest ausschließlich Simulations-Snapshots (siehe content/kernel.json, Felder snapshotEveryTicks / snapshotKeep) und baut daraus die Ansicht. Der Renderer darf den Simulationszustand nicht verändern. Keine Fachlogik, keine Entscheidungen und kein Simulationszustand im Renderer.

## Kanonischer Inhalt

Eine Render-Ansicht besteht aus:

- einem renderbaren Snapshot des Weltzustands (Zellen, Stätten, Bestände, Individuen-/Kohorten-Ansicht),
- dem Tick und der Simulationszeit,
- dem kanonischen Snapshot-Hash (SHA-256; Save-Checksum sind die ersten 4 Bytes, siehe content/kernel.json hashPolicy),
- der aktuellen Simulationsgeschwindigkeit (siehe content/kernel.json speeds sowie speedSemantics in content/strings.json).

## Gate-0-Abnahme

Für den Desktop gelten Screenshots und Frames aus dem echten Raylib-Host als visueller Beleg; Gate 0 liegt in `docs/09-planning/bilder/gate0-window.png`, M1 in `raylib-m1-start.png` und `raylib-m1-end.png`. Für Android und Browser gilt das erst nach ihrem eigenen Gate. Der kanonische Simulationsnachweis bleibt der Replay-Hash über gleichen Seed und gleiche Command-Folge, nicht das Bild.

## Nicht Teil dieses Dokuments

Keine UI-Entwürfe, keine DOM-Struktur, keine separate Web-Mock-Oberfläche und keine Darstellung als Ersatz für Simulationskorrektheit.
