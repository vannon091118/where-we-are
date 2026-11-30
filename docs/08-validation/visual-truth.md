# Visuelle Wahrheit

Die Wahrheit der Spielwelt ist der kanonische Simulationszustand. Ein Bild belegt, dass ein Renderer einen Snapshot gezeigt hat, nicht dass Wirtschaft, Identität oder Kausalität korrekt sind.

Seit Gate 0 existiert ein echter Desktop-Host; seit M1 zeigt er einen Zustand aus dem Kern nach 144 Ticks, seit M2 einen bedienbaren 480×270-Ausschnitt im Letterbox-Fenster, seit M3 eine historische UI-Schale aus Status, Auswahl, Arbeit und Ereignissen, seit M3.1 die commandfreie Grund-UI (Status, Welt, Inspektor, Werkzeugleiste) mit Pixel Operator und Umlauten, seit M3.2 die klickbare Auswahl/Lage mit Ursache am Objekt und den Sequenzen S1/S2, seit M3.3 Arbeit und Bauen über echte Commands mit S3, seit M3.4 die sichtbare Bedürfnis-/Wissensfläche mit S4, seit M4 das Weltbild mit Kern-Gelände, Kartenstätten, Kamera, Chunks und HUD. Das Gelände ist materialisierter Kernzustand; Kamera, Zoom und Licht sind Anzeigezustand. Ein Fensterbild belegt Fenster, Grafik und Darstellung, ein Replay-Hash belegt die Simulation. Die vorhandenen JSON-Zeichnungen werden strukturell auf Maße, Palette und Pixelzeichen geprüft; das bleibt ein Strukturtest, kein visueller Beweis für den vollen Spielumfang.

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

Die Demo benutzt denselben Bildschirm-→Virtuell-Klickpfad wie die Maus; `run.json` hält Klickkoordinaten, 24 Tick-Klicks und die Layoutprüfungen für 960×540, 1280×720 und 1920×1080 fest. M3 belegt Status, Auswahl, Arbeit und Ereignisse sowie Hash-Parität (`528ecc79…` → `aa34c30e…` → `e7cf2fa4…`), keine Kamera, Karte, Touch oder vollständige Spiel-UI. Details: [M3-Beleg](raylib-m3-evidence.md).

## M3.1: Grund-UI in S0

M3.1 zeigt drei Frames aus dem 480×270-Puffer in den Zielauflösungen
960×540, 1280×720 und 1920×1080: [960×540](../09-planning/bilder/raylib-m3.1-s0-960x540.png),
[1280×720](../09-planning/bilder/raylib-m3.1-s0-1280x720.png),
[1920×1080](../09-planning/bilder/raylib-m3.1-s0-1920x1080.png). Sichtprüfung:
Status, Welt mit neun Karten, Inspektor und Werkzeugleiste vollständig; keine
überlappenden Panels oder Karten, alle Texte innerhalb ihrer Rechtecke,
Umlaute (BÜRGER, STÄTTEN, GRUNDZUSTAND) lesbar. 1280×720 trägt die
160/90-Letterbox, 960×540 und 1920×1080 sind randlos; die Pixel sind nicht
geglättet. `ui.json` hält dieselben Rechtecke, Textbounds und Trefferflächen
fest. M3.1 sendet keinen Command; es ist eine Darstellung des S0-Zustands,
keine Bedienung. Details: [M3.1-Beleg](raylib-m3.1-evidence.md).

## M3.2: Auswahl/Lage in S1 und S2

M3.2 zeigt je Sequenz drei echte Auswahlansichten (Figur, Site, Raum) in
drei Auflösungen. Beispiel: [S2 Site 1280×720](../09-planning/bilder/raylib-m3.2-s2-site-1280x720.png),
[S1 Figur 960×540](../09-planning/bilder/raylib-m3.2-s1-figur-960x540.png),
[S1 Raum 1920×1080](../09-planning/bilder/raylib-m3.2-s1-raum-1920x1080.png).
Sichtprüfung aller 18 Bilder: gewählte Karte gold markiert, Inspektor mit
Kernwerten (Person 1: Hunger 320/667, Site #4: Beeren 50,0/49,0, Raum 1:
Weg 1×1), Ursache direkt am Objekt; 1280×720 trägt die 160/90-Letterbox,
960×540 und 1920×1080 sind randlos; keine Textüberlappung, kein
abgeschnittener Text, Pixel nicht geglättet. Die UI-Dumps halten Rects,
Textbounds, Trefferflächen, Screen-/Virtuell-Punkt und Auswahl fest.
M3.2 ist Auswahl/Lage, keine freie Kamera und keine Arbeits-/Baufläche.
Details: [M3.2-Beleg](raylib-m3.2-evidence.md).

## M3.3: Arbeit und Bauen in S3

M3.3 zeigt neun echte Frames aus demselben Puffer, je Arbeit, Bau und Raum
in 960×540, 1280×720 und 1920×1080. Beispiele: [Arbeit 960](../09-planning/bilder/raylib-m3.3-s3-arbeit-960x540.png),
[Arbeit 1280](../09-planning/bilder/raylib-m3.3-s3-arbeit-1280x720.png),
[Arbeit 1920](../09-planning/bilder/raylib-m3.3-s3-arbeit-1920x1080.png);
Bau und Raum liegen unter demselben Muster `raylib-m3.3-s3-{bau,raum}-*`.
Skala 2/2/4, Letterbox 0/0, 160/90, 0/0. Sichtprüfung: Werkzeug „Arbeit“
bzw. „Bauen“ fokussiert, Person 1 bzw. Bauplatz 7,0 gold markiert,
Toolbar-Meldung lesbar; nach dem Bau ist der Bauplatz weg, Raum 2 (Weg,
Feld 7,0) markiert, kein Werkzeug fokussiert. Keine Textüberlappung, kein
abgeschnittener Text, Pixel nicht geglättet; 960×540 und 1920×1080 füllen
den Viewport, 1280×720 behält die Letterbox. Die UI-Dumps halten Rects,
Trefferflächen, Screen-/Virtuell-Punkt, Fokus, Disabled/Grund und die letzte
Aktion fest.
M3.3 ist Arbeit/Bauen an einem festen Bauplatz, keine Kamera und keine
freie Karte. Details: [M3.3-Beleg](raylib-m3.3-evidence.md).

## M3.4: Bedürfnisse und Wissen in S4

M3.4 zeigt neun echte Frames aus demselben Puffer, je Bedarf, Mahlzeit und
Wissen in 960×540, 1280×720 und 1920×1080. Beispiele:
[Bedarf 1280](../09-planning/bilder/raylib-m3.4-s4-bedarf-1280x720.png),
[Mahlzeit 1280](../09-planning/bilder/raylib-m3.4-s4-mahlzeit-1280x720.png),
[Wissen 1280](../09-planning/bilder/raylib-m3.4-s4-wissen-1280x720.png).
Skala 2/2/4, Letterbox 0/0, 160/90, 0/0. Sichtprüfung: Status mit Tag und
Lager, fünf Bedürfniszeilen mit Hunger/Ruhe/Aktion, Wissenspanel mit
Sammel-/Extraktionspool, Erkenntnis und Rezept 14; die gewählte Person ist
gold markiert, die passende Ansicht fokussiert, Karte/Hilfe sind gesperrt
mit Grund. Keine Textüberlappung, kein abgeschnittener Text, Pixel nicht
geglättet; 960×540 und 1920×1080 füllen den Viewport, 1280×720 behält die
Letterbox. Die UI-Dumps halten Rects, Textbounds, Trefferflächen,
Screen-/Virtuell-Punkt, Auswahl und Fokus fest. Die sichtbaren Werte
stammen aus S4: Erkenntnis id 4 und Rezept 14 werden erst nach echter
Arbeit und Tageswurf frei.
M3.4 ist Bedürfnis-/Wissensfläche, keine Kamera und keine freie Karte.
Details: [M3.4-Beleg sichtbar](m34-visible-evidence.md).

## Abhängigkeit von Gate 0, M1, M2, M3, M3.1, M3.2, M3.3 und M3.4

Gate 0 ist für den Desktop-Host bestanden (Fenster, PNG, `run.json`, Kern 308/0 historisch); M1 ergänzt den ersten Simulationsframe, M2 den 480×270-Renderpfad und die erste Bedienung, M3 die historische UI-Schale, M3.1 die commandfreie Grund-UI aus Kernwerten, M3.2 die klickbare Auswahl/Lage mit S1/S2, M3.3 Arbeit/Bauen mit S3, M3.4 die sichtbare Bedürfnis-/Wissensfläche mit S4. Die visuelle Prüfung bleibt eine Prüfung der Darstellung, nicht der Simulation. Für Android und Browser gilt der Vorbehalt weiter: keine visuellen Behauptungen, keine Mock-Screenshots, keine DOM-Ersatzbelege, keine Darstellung als Spielwahrheit (vgl. AGENTS.md Regel 8, docs/01-vision/design-pillars.md Pfeiler 8 "Sichtbare Wahrheit").

Der kanonische Render-Zustand wird durch docs/08-validation/render-snapshot.md definiert. Für den Desktop-Host sind die M1-, M2-, M3-, M3.1-, M3.2-, M3.3- und M3.4-Ansichten vorhanden; der 480×270-Puffer ist mit M2 verbindlich. Android und Browser bleiben ohne kanonische Ansicht, bis ihr Gate bestanden ist.

Zielzustand: Screenshots und Frames stammen ausschließlich aus dem echten Host. Der kanonische Nachweis bleibt Replay-Hash über gleichen Seed und gleiche Command-Folge; das Bild prüft Darstellung und Bedienbarkeit.


## Visuelle Abnahme der Comic-Bildsprache

Ein visuelles Artefakt muss nicht nur syntaktisch korrekt sein. Es muss die festgelegte helle, naturalistische Comic-Pixeloptik im echten Raylib-Host unterstützen. Verbindlich ist der [visuelle Stil- und Lesbarkeitsvertrag](../01-vision/visual-style-contract.md).

Für jeden neuen Welt-/Asset-Slice sind mindestens diese Ansichten zu prüfen:

- Nahsicht: Figuren, Werkzeuge, Ladung, Möbel und Interaktionspunkte sind klar unterscheidbar.
- Siedlungssicht: Räume sind offen, ohne Dächer, und ihre Einrichtung bleibt lesbar; Arbeit und Transport haben erkennbare physische Träger.
- Regionssicht: Wege, Stadtstruktur, Trägerströme und militärische Formationen bleiben anhand von Form, Position und Bewegung unterscheidbar.
- Wetterzustand: Regen/Bewölkung dunkeln die Welt sichtbar ab, ohne Figuren, Routen, Objekte oder UI unlesbar zu machen.
- Gleichzeitigkeit: Eine sichtbare Arbeits-/Transportaktion und ein militärischer Vorgang können im selben Weltzustand dargestellt werden. Ein Mockup mit pausierter Stadt ersetzt diesen Nachweis nicht.

Der Nachweis muss aus dem echten Raylib-Build stammen. Ein Kontaktblatt beweist die Form eines Assets; ein Laufbild beweist seine Einbindung. Beides ersetzt keinen Simulations- oder Replay-Beleg.
