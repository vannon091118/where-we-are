# Render-Snapshot (kanonische Render-Ansicht)

## Zweck

Dieses Dokument definiert die kanonische Render-Ansicht: was der Renderer aus dem Simulationszustand darstellen darf. Sie ist Teil der visuellen Wahrheit (docs/01-vision/design-pillars.md Pfeiler 8 "Sichtbare Wahrheit") und steht unter demselben Belegvorbehalt wie docs/08-validation/visual-truth.md.

Gate 0, M1, M2, M3, M3.1, M3.2, M3.3, M3.4, M4, M5.0–M5.5 und M6 sind für den Desktop-Host bestanden. M2 zeichnet in einen 480×270-Renderpuffer und präsentiert ihn mit Nearest-Neighbor und ganzzahliger Skalierung zentriert im Fenster; bei 1280×720 ist das 2× mit 160/90-Letterbox. M3 ergänzt die historische Auswahl-/Arbeits-Schale, M3.1 die commandfreie Grund-UI aus Status, Welt, Inspektor und Werkzeugleiste mit Pixel Operator 8/16 px. M3.2 macht Figur, Site und Raum klickbar und zeigt die Ursache direkt am Weltobjekt; M3.3 aktiviert Arbeit und Bauen am festen Bauplatz 7,0. M3.4 zeigt Bedürfnisse und Wissen in S4. S1/S2/S3/S4 sind die zugehörigen Sequenzen. Kamera, Karte und Chunks sind mit M4 belegt ([M4-Beleg](raylib-m4-evidence.md)). Android und Browser haben weiterhin keine kanonische Ansicht.

## Quelle der Wahrheit

Der Renderer liest ausschließlich Simulations-Snapshots (siehe content/kernel.json, Felder snapshotEveryTicks / snapshotKeep) und baut daraus die Ansicht. Der Renderer darf den Simulationszustand nicht verändern. Keine Fachlogik, keine Entscheidungen und kein Simulationszustand im Renderer.

## Kanonischer Inhalt

Eine Render-Ansicht besteht aus:

- einem renderbaren Snapshot des Weltzustands (Zellen, Stätten, Bestände, Individuen-/Kohorten-Ansicht),
- dem Tick und der Simulationszeit,
- dem kanonischen Snapshot-Hash (SHA-256; Save-Checksum sind die ersten 4 Bytes, siehe content/kernel.json hashPolicy),
- der aktuellen Simulationsgeschwindigkeit (siehe content/kernel.json speeds sowie speedSemantics in content/strings.json).

## Gate-0-Abnahme

Für den Desktop gelten Screenshots und Frames aus dem echten Raylib-Host als visueller Beleg; Gate 0 liegt in `docs/09-planning/bilder/gate0-window.png`, M1 in `raylib-m1-start.png`/`raylib-m1-end.png`, M2 in `raylib-m2-scaled.png`/`raylib-m2-interaction.png`, M3 in `raylib-m3-shell.png`/`raylib-m3-interaction.png`/`raylib-m3-events.png`, M3.1 in `raylib-m3.1-s0-960x540.png`, `raylib-m3.1-s0-1280x720.png` und `raylib-m3.1-s0-1920x1080.png` samt `-ui.json`, M3.2 mit `raylib-m3.2-s1-*` und `raylib-m3.2-s2-*` je Figur, Site und Raum in 960×540, 1280×720 und 1920×1080 die Auswahl/Lage samt Ursache am Objekt. M3.3 belegt mit `raylib-m3.3-s3-arbeit-*`, `-bau-*` und `-raum-*` in 960×540, 1280×720 und 1920×1080 (je Ansicht ein PNG und UI-Dump) Arbeit, Bauplatz und Raum 2 samt Werkzeugfokus. M3.4 belegt mit `raylib-m3.4-s4-bedarf-*`, `-mahlzeit-*` und `-wissen-*` in denselben Auflösungen die Bedürfnis- und Wissensfläche samt echter Erkenntnis/Freischaltung. M5 belegt die Bildmatrix Arbeit/Bau/Dach und die First-/Traufenkonstruktion in `m5-live-roof-50-{480x270,960x540,1920x1080}.png`; die markierte Fassung `m5-live-roof-construction-marked-960x540.png` kennzeichnet First und Traufe. Für Android und Browser gilt das erst nach ihrem eigenen Gate. Der kanonische Simulationsnachweis bleibt der Replay-Hash über gleichen Seed und gleiche Command-Folge, nicht das Bild.

## Nicht Teil dieses Dokuments

Keine UI-Entwürfe, keine DOM-Struktur, keine separate Web-Mock-Oberfläche und keine Darstellung als Ersatz für Simulationskorrektheit.
