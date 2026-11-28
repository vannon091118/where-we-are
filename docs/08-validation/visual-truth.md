# Visuelle Wahrheit

Die Wahrheit der Spielwelt ist der kanonische Simulationszustand. Ein Bild belegt, dass ein Renderer einen Snapshot gezeigt hat, nicht dass Wirtschaft, Identität oder Kausalität korrekt sind.

Seit Gate 0 existiert ein echter Desktop-Host; seit M1 zeigt er einen Zustand aus dem Kern nach 144 Ticks, seit M2 einen bedienbaren 480×270-Ausschnitt im Letterbox-Fenster, seit M3 eine UI-Schale aus Status, Auswahl, Arbeit und Ereignissen. Ein Fensterbild belegt Fenster, Grafik und Darstellung, ein Replay-Hash belegt die Simulation. Die vorhandenen JSON-Zeichnungen werden strukturell auf Maße, Palette und Pixelzeichen geprüft; das bleibt ein Strukturtest, kein visueller Beweis für den vollen Spielumfang.

Screenshots und Frames müssen aus dem echten laufenden Host stammen. Für den Desktop ist das der Raylib-Host; Android und Browser kommen erst nach ihrem eigenen Gate hinzu. Keine separate Web-Mock-Oberfläche und keine DOM-Struktur als Ersatz für das Spiel. Touch-Layouts, abgeschnittene UI, Pixeldichte, Zoom, Lesbarkeit und Eingabeverhalten werden auf realen Mobilgeräten geprüft, sobald es einen mobilen Build gibt.

Pixelidentität über unterschiedliche GPUs und Browser ist nicht der Simulationsbeweis. Der plattformübergreifende Nachweis ist derselbe Seed, dieselbe Command-Folge und derselbe kanonische Hash. Bildbelege prüfen Darstellung und Bedienbarkeit; Replay-Belege prüfen die Simulationswahrheit.

Ein visueller Agent muss den tatsächlich laufenden Build bedienen und Screenshots/Frames aus dem Spiel erfassen. DOM-Tests, statische Vorschauen oder einzelne Design-Mockups ersetzen diesen Beleg nicht.

## M1: erster Simulationsframe

M1 zeigt zwei echte Frames aus dem Raylib-Host: [Start](../09-planning/bilder/raylib-m1-start.png) bei Tick 0/Tag 0 und [Ende](../09-planning/bilder/raylib-m1-end.png) bei Tick 144/Tag 1. Beide sind 1280×720 und wurden visuell geprüft: feste Panels, keine Überlappung, keine abgeschnittenen Zeilen, lesbare Kernwerte für Tag/Tick, Bürger, Lager, Stätten und Handlungen. Die Umlaute der Ressourcennamen werden für Raylibs Default-Font transliteriert; der Kern behält UTF-8.

Der M1-Frame ist eine feste Sequenz, keine Bedienung. Er belegt Darstellung und Hash-Parität (`528ecc79…` → `19fdcd86…`), nicht Maus, Kamera, Touch oder Spielbarkeit. Details: [M1-Beleg](raylib-m1-evidence.md).

## M2: skalierte, bedienbare Ansicht

M2 zeigt zwei echte Frames aus dem 480×270-Puffer, 2× in 1280×720 mit 160/90-Letterbox: [Skalierung](../09-planning/bilder/raylib-m2-scaled.png) bei Tick 0 und [Interaktion](../09-planning/bilder/raylib-m2-interaction.png) bei Tick 24 mit ausgewähltem P2. Beide wurden visuell geprüft: vollständiger Viewport, keine abgeschnittenen Panels, keine Textüberlappung, Letterbox sichtbar; die Umlaute der Ressourcennamen werden für Raylibs Default-Font transliteriert.

Die Demo benutzt denselben Bildschirm-→Virtuell-Klickpfad wie die Maus; `run.json` hält Screen-/Virtuell-Koordinaten, Scale 2, Offsets und Viewport fest. M2 belegt Tick-/Auswahlbedienung und Hash-Parität (`528ecc79…` → `7c21bb56…` → `007ad46e…`), keine Kamera, Touch oder vollständige Spiel-UI. Details: [M2-Beleg](raylib-m2-evidence.md).

## M3: UI-Schale aus Kernwerten

M3 zeigt drei echte Frames aus dem 480×270-Puffer, 2× in 1280×720 mit 160/90-Letterbox: [Schale](../09-planning/bilder/raylib-m3-shell.png) bei Tick 0, [Interaktion](../09-planning/bilder/raylib-m3-interaction.png) mit P2 und Arbeitsplatz #4 sowie [Ereignisse](../09-planning/bilder/raylib-m3-events.png) bei Tick 288/Tag 2 mit einem Kernereignis. Sichtprüfung: alle Panels vollständig, keine Textüberlappung, Auswahl und Arbeitsplatz gold markiert, Ereigniszeile lesbar.

Die Demo benutzt denselben Bildschirm-→Virtuell-Klickpfad wie die Maus; `run.json` hält Klickkoordinaten, 24 Tick-Klicks und die Layoutprüfungen für 960×540, 1280×720 und 1920×1080 fest. M3 belegt Status, Auswahl, Arbeit und Ereignisse sowie Hash-Parität (`de9fce07…` → `107e3228…` → `99138aeb…`), keine Kamera, Karte, Touch oder vollständige Spiel-UI. Details: [M3-Beleg](raylib-m3-evidence.md).

## M4: Weltbild und HUD

M4 zeigt [die Region bei 20 %](../09-planning/bilder/raylib-p4-world-20.png), [die Siedlung bei 100 %](../09-planning/bilder/raylib-p4-world-100.png) und [den Zelthof bei 450 %](../09-planning/bilder/raylib-p4-world-450.png). Sichtprüfung: Chunks ohne Nähte, Stätten und Figuren nach Fußlinie, Schatten als getönte Zeichnung, Point-Filter auch bei 450 %, keine weichen Kanten. [Die Auswahl](../09-planning/bilder/raylib-p4-select.png) markiert Stätte #1 nach einem Klick auf Feld 63/39; der Kern liefert dieselbe Kennung. [Der Abendbeleg](../09-planning/bilder/raylib-p4-dusk.png) zeigt die Lichtlage als Anzeigezustand.

Das [HUD bei 2×](../09-planning/bilder/raylib-p5-hud-2x.png) und [4×](../09-planning/bilder/raylib-p5-hud-4x.png) liegt im Bildschirmraum; die Welt bleibt im 480×270-Puffer. Sichtprüfung: Umlaute lesbar, keine Überlappung der Werkzeugleiste, „Stätte: Lagerzelt“ vollständig, kein Hash/Tick in der Spiel-UI. Der Hash bleibt vor und nach Kamera, Auswahl, Licht und HUD `de9fce07…`. Details: [M4-Beleg](raylib-m4-evidence.md).

## Abhängigkeit von Gate 0, M1, M2, M3 und M4

Gate 0 ist für den Desktop-Host bestanden (Fenster, PNG, `run.json`, Kern 308/0); M1 ergänzt den ersten Simulationsframe, M2 den 480×270-Renderpfad und die erste Bedienung, M3 die Dev-Schale aus Kernwerten, M4 das Kern-Gelände, die Stätten und das HUD. Die visuelle Prüfung bleibt eine Prüfung der Darstellung, nicht der Simulation. Für Android und Browser gilt der Vorbehalt weiter: keine visuellen Behauptungen, keine Mock-Screenshots, keine DOM-Ersatzbelege, keine Darstellung als Spielwahrheit (vgl. AGENTS.md Regel 8, docs/01-vision/design-pillars.md Pfeiler 8 "Sichtbare Wahrheit").

Der kanonische Render-Zustand wird durch docs/08-validation/render-snapshot.md definiert. Für den Desktop-Host sind die M1-, M2- und M3-Ansichten vorhanden; der 480×270-Puffer ist mit M2 verbindlich. Android und Browser bleiben ohne kanonische Ansicht, bis ihr Gate bestanden ist.

Zielzustand: Screenshots und Frames stammen ausschließlich aus dem echten Host. Der kanonische Nachweis bleibt Replay-Hash über gleichen Seed und gleiche Command-Folge; das Bild prüft Darstellung und Bedienbarkeit.
