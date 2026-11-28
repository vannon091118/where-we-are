# Visuelle Wahrheit

Die Wahrheit der Spielwelt ist der kanonische Simulationszustand. Ein Bild belegt, dass ein Renderer einen Snapshot gezeigt hat, nicht dass Wirtschaft, Identität oder Kausalität korrekt sind.

Seit Gate 0 existiert ein echter Desktop-Host; seit M1 zeigt er einen Zustand aus dem Kern nach 144 Ticks. Ein Fensterbild belegt Fenster, Grafik und Darstellung, ein Replay-Hash belegt die Simulation. Die vorhandenen JSON-Zeichnungen werden strukturell auf Maße, Palette und Pixelzeichen geprüft; das bleibt ein Strukturtest, kein visueller Beweis für einen bedienbaren Build.

Screenshots und Frames müssen aus dem echten laufenden Host stammen. Für den Desktop ist das der Raylib-Host; Android und Browser kommen erst nach ihrem eigenen Gate hinzu. Keine separate Web-Mock-Oberfläche und keine DOM-Struktur als Ersatz für das Spiel. Touch-Layouts, abgeschnittene UI, Pixeldichte, Zoom, Lesbarkeit und Eingabeverhalten werden auf realen Mobilgeräten geprüft, sobald es einen mobilen Build gibt.

Pixelidentität über unterschiedliche GPUs und Browser ist nicht der Simulationsbeweis. Der plattformübergreifende Nachweis ist derselbe Seed, dieselbe Command-Folge und derselbe kanonische Hash. Bildbelege prüfen Darstellung und Bedienbarkeit; Replay-Belege prüfen die Simulationswahrheit.

Ein visueller Agent muss den tatsächlich laufenden Build bedienen und Screenshots/Frames aus dem Spiel erfassen. DOM-Tests, statische Vorschauen oder einzelne Design-Mockups ersetzen diesen Beleg nicht.

## M1: erster Simulationsframe

M1 zeigt zwei echte Frames aus dem Raylib-Host: [Start](../09-planning/bilder/raylib-m1-start.png) bei Tick 0/Tag 0 und [Ende](../09-planning/bilder/raylib-m1-end.png) bei Tick 144/Tag 1. Beide sind 1280×720 und wurden visuell geprüft: feste Panels, keine Überlappung, keine abgeschnittenen Zeilen, lesbare Kernwerte für Tag/Tick, Bürger, Lager, Stätten und Handlungen. Die Umlaute der Ressourcennamen werden für Raylibs Default-Font transliteriert; der Kern behält UTF-8.

Der M1-Frame ist eine feste Sequenz, keine Bedienung. Er belegt Darstellung und Hash-Parität (`528ecc79…` → `19fdcd86…`), nicht Maus, Kamera, Touch oder Spielbarkeit. Details: [M1-Beleg](raylib-m1-evidence.md).

## Abhängigkeit von Gate 0 und M1

Gate 0 ist für den Desktop-Host bestanden (Fenster, PNG, `run.json`, Kern 304/0); M1 ergänzt den ersten Simulationsframe. Die visuelle Prüfung bleibt eine Prüfung der Darstellung, nicht der Simulation. Für Android und Browser gilt der Vorbehalt weiter: keine visuellen Behauptungen, keine Mock-Screenshots, keine DOM-Ersatzbelege, keine Darstellung als Spielwahrheit (vgl. AGENTS.md Regel 8, docs/01-vision/design-pillars.md Pfeiler 8 "Sichtbare Wahrheit").

Der kanonische Render-Zustand wird durch docs/08-validation/render-snapshot.md definiert. Für den Desktop-Host ist die M1-Ansicht vorhanden; der 480×270-Puffer wird mit M2 verbindlich. Android und Browser bleiben ohne kanonische Ansicht, bis ihr Gate bestanden ist.

Zielzustand: Screenshots und Frames stammen ausschließlich aus dem echten Host. Der kanonische Nachweis bleibt Replay-Hash über gleichen Seed und gleiche Command-Folge; das Bild prüft Darstellung und Bedienbarkeit.
