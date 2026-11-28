# Visuelle Wahrheit

Die Wahrheit der Spielwelt ist der kanonische Simulationszustand. Ein Bild belegt, dass ein Renderer einen Snapshot gezeigt hat, nicht dass Wirtschaft, Identität oder Kausalität korrekt sind.

Seit Gate 0 existiert ein echter Desktop-Host. Sein Fensterbild belegt Fenster, Grafik und Kern-Link; es belegt keinen Tick und keine Spielbarkeit. Die vorhandenen JSON-Zeichnungen werden strukturell auf Maße, Palette und Pixelzeichen geprüft; das bleibt ein Strukturtest, kein visueller Beweis für einen spielbaren Build.

Screenshots und Frames müssen aus dem echten laufenden Host stammen. Für den Desktop ist das der Raylib-Host; Android und Browser kommen erst nach ihrem eigenen Gate hinzu. Keine separate Web-Mock-Oberfläche und keine DOM-Struktur als Ersatz für das Spiel. Touch-Layouts, abgeschnittene UI, Pixeldichte, Zoom, Lesbarkeit und Eingabeverhalten werden auf realen Mobilgeräten geprüft, sobald es einen mobilen Build gibt.

Pixelidentität über unterschiedliche GPUs und Browser ist nicht der Simulationsbeweis. Der plattformübergreifende Nachweis ist derselbe Seed, dieselbe Command-Folge und derselbe kanonische Hash. Bildbelege prüfen Darstellung und Bedienbarkeit; Replay-Belege prüfen die Simulationswahrheit.

Ein visueller Agent muss den tatsächlich laufenden Build bedienen und Screenshots/Frames aus dem Spiel erfassen. DOM-Tests, statische Vorschauen oder einzelne Design-Mockups ersetzen diesen Beleg nicht.

## Abhängigkeit von Gate-0

Gate 0 ist für den Desktop-Host bestanden (Fenster, PNG, `run.json`, Kern 304/0). Die visuelle Prüfung ist damit für den Host freigegeben; sie bleibt eine Prüfung der Darstellung, nicht der Simulation. Für Android und Browser gilt der Vorbehalt weiter: keine visuellen Behauptungen, keine Mock-Screenshots, keine DOM-Ersatzbelege, keine Darstellung als Spielwahrheit (vgl. AGENTS.md Regel 8, docs/01-vision/design-pillars.md Pfeiler 8 "Sichtbare Wahrheit").

Der kanonische Render-Zustand wird durch docs/08-validation/render-snapshot.md definiert. Für den Desktop-Host wird er ab M1/M2 verbindlich; Android und Browser bleiben ohne kanonische Ansicht, bis ihr Gate bestanden ist.

Zielzustand: Screenshots und Frames stammen ausschließlich aus dem echten Host. Der kanonische Nachweis bleibt Replay-Hash über gleichen Seed und gleiche Command-Folge; das Bild prüft Darstellung und Bedienbarkeit.
