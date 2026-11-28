# Visuelle Wahrheit

Die Wahrheit der Spielwelt ist der kanonische Simulationszustand. Ein Bild belegt, dass ein Renderer einen Snapshot gezeigt hat, nicht dass Wirtschaft, Identität oder Kausalität korrekt sind.

Solange kein Engine-Build existiert, gibt es keinen Screenshot-Beleg aus dem Spiel. Die vorhandenen JSON-Zeichnungen werden strukturell auf Maße, Palette und Pixelzeichen geprüft; das ist ausdrücklich kein visueller Beweis für einen spielbaren Build.

Sobald die Engine existiert, müssen Screenshots und Frames aus dem echten laufenden Build stammen: Android-Gerät und echter Browser, Desktop ergänzend. Keine separate Web-Mock-Oberfläche und keine DOM-Struktur als Ersatz für das Spiel. Touch-Layouts, abgeschnittene UI, Pixeldichte, Zoom, Lesbarkeit und Eingabeverhalten werden auf realen Mobilgeräten geprüft.

Pixelidentität über unterschiedliche GPUs und Browser ist nicht der Simulationsbeweis. Der plattformübergreifende Nachweis ist derselbe Seed, dieselbe Command-Folge und derselbe kanonische Hash. Bildbelege prüfen Darstellung und Bedienbarkeit; Replay-Belege prüfen die Simulationswahrheit.

Ein visueller Agent muss den tatsächlich laufenden Build bedienen und Screenshots/Frames aus dem Spiel erfassen. DOM-Tests, statische Vorschauen oder einzelne Design-Mockups ersetzen diesen Beleg nicht.

## Abhängigkeit von Gate-0

Dieser Abschnitt steht unter dem Gate-0-Vorbehalt (siehe docs/07-engine/native-engine.md, Abnahmepunkt 7) und wird erst nach bestandenem Gate-0 reaktiviert. Bis dahin gilt: keine visuellen Behauptungen, keine Mock-Screenshots, keine DOM-Ersatzbelege, keine Darstellung als Spielwahrheit (vgl. AGENTS.md Regel 8, docs/01-vision/design-pillars.md Pfeiler 8 "Sichtbare Wahrheit").

Der kanonische Render-Zustand wird durch docs/08-validation/render-snapshot.md definiert. Er ist erst nach Gate-0 verbindlich; davor existiert keine kanonische Render-Ansicht, weil es keinen echten Engine-Build gibt.

Zielzustand: Screenshots und Frames stammen ausschließlich aus dem echten Engine-Build (Android-Gerät und echter Browser). Der kanonische Nachweis bleibt Replay-Hash über gleichen Seed und gleiche Command-Folge.
