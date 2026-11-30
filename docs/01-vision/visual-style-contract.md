# Visueller Stil- und Lesbarkeitsvertrag

Dieser Vertrag ist die einzige Quelle für die Bildsprache von **where we are**. Er gilt für Raylib, die eingefrorene Browser-Preview, Weltkarte, Region, Räume, Bewohner, Gegenstände, Transport, Armeen, Schlachten, Wetter, UI und alle von Agents gelieferten Zeichnungen.

Das Ziel ist eine **helle, comicartige, naturalistische Pixelwelt**: glaubwürdig genug, dass Materialien, Räume, Werkzeuge, Körper und Tätigkeiten sofort verständlich sind; stilisiert genug, dass kleine, agentengezeichnete Sprites bei sehr großen Welt- und Bevölkerungsgrößen lesbar bleiben. Die Welt darf eine freundliche, leicht kindliche Note haben. Sie ist weder Kawaii noch Chibi, weder Hello-Kitty-Pastellwelt noch grimdark noch fotorealistische Pixelkunst.

## 1. Bildidentität

**Stilformel:** heller Comic-Realismus + klare Draufsicht + warme natürliche Materialien + ausdrucksstarke kleine Figuren + sichtbare physische Abläufe.

- Formen und Proportionen bleiben glaubwürdig: ein Bett ist als Bett, eine Werkbank als Werkbank, ein Karren als Karren und ein Mensch als Mensch erkennbar.
- Silhouetten sind leicht vereinfacht und an wichtigen Stellen etwas überzeichnet. Köpfe, Hände, Werkzeuge, Ladung und Bewegungsrichtung sollen auch bei kleiner Darstellung lesbar bleiben.
- Figuren dürfen sympathisch, lebendig und leicht schelmisch wirken. Keine übergroßen Kulleraugen, keine Baby-Proportionen, keine niedlichen Maskottchen als Standardbevölkerung.
- Gebäude, Kleidung, Holz, Stein, Metall, Erde und Vegetation besitzen glaubwürdige Materialmerkmale. Comic bedeutet klare Auswahl und Form, nicht beliebige Vereinfachung.
- Die Grundstimmung bei gutem Wetter ist hell, warm und kontrastreich. Die Welt ist nicht permanent pastellfarben. Kriegsfolgen, Armut, Hunger und Verfall dürfen sichtbar ernst wirken.
- Humor entsteht durch Gestik, Situationen, kleine Gegenstände und Bewohnerverhalten, nicht durch eine Spielzeugwelt.

Die Darstellung muss auch ohne Text erklären, was geschieht. Der Spieler soll aus Figur, Objekt, Richtung, Ladung, Zustand und Umgebung ableiten können, warum etwas funktioniert oder scheitert.

## 2. Kamera und Weltgeometrie

- Ausschließlich orthografische **90°-Draufsicht**. Die Kamera blickt senkrecht nach unten.
- Keine Iso-Perspektive, keine 3/4-Ansicht, keine geneigte Kamera, keine schrägen Fassaden und keine perspektivische Flucht.
- Die Kamera verändert weder Weltkoordinaten noch Tile-Geometrie, Kollision, Interaktion, Wegfindung oder Simulation.
- Dieselben Weltobjekte bleiben in allen Zoomstufen dieselben Objekte. Zoom ändert nur den Darstellungsgrad.
- Die lokale Region, die Weltkarte, Siedlungen, Festungen und Schlachtfelder gehören zu derselben Welt. Ein Wechsel der Ansicht erzeugt keine getrennte Szene mit eigenem Zustand.

## 3. Gebäude sind offene Räume

**Es werden keine Dächer gezeichnet oder über Räume gelegt – in keiner Zoomstufe.** Die frühere Regel, nach der Dächer unter 75 % den Grundriss verdecken, ist aufgehoben.

Ein Gebäude ist von oben immer als eingerichteter, begehbarer Grundriss lesbar:

- Bodenmaterial und Raumgrenzen sind sichtbar.
- Außen- und Innenwände, Türen, Durchgänge und Raumverbindungen sind eindeutig.
- Möbel, Werkzeuge, Lagerplätze und Arbeitsobjekte bleiben sichtbar.
- Die Einrichtung darf nicht von einem Dach, einer geschlossenen Außenhülle oder einer separaten Gebäudeansicht verdeckt werden.
- Ein mehrteiliger Gebäudekomplex bleibt als zusammenhängende, logisch eingerichtete Struktur lesbar.
- Räume sind nicht bloß Dekoration: ihre Zugangsfelder, Möbel, Lagerplätze und Arbeitsplätze entsprechen den tatsächlichen Kern-Objekten.

Wände werden als von oben sichtbare Kanten und Wandsegmente gezeichnet. Keine Seitenflächen, keine Fassadenhöhe, keine Dachfirste, keine Dachschatten.

## 4. Pixelmaß und Zeichenregeln

Die vorhandene Zeichenpipeline bleibt maßgeblich:

- Grundkachel: **16×16 Pixel**.
- Die Spielzelle bleibt gemäß Darstellungsvertrag 32 Weltpunkte beziehungsweise 16 virtuelle Pixel bei 100 %.
- Eine Standardperson bleibt zunächst **16×24 Pixel** mit Fußpunktanker. Größere oder kleinere Spezialobjekte dürfen eigene Maße besitzen.
- Ein Asset besteht aus JSON-Zeichnung, bestehender base-Palette, explizitem Anker und optionalen Animationsframes.
- Eine Zeichnung darf bis zu 16 Frames besitzen. Die Frames bleiben Rasterbilder.
- Point-Filter und ganzzahlige Skalierung bleiben erhalten. Keine weichgezeichneten oder nachträglich gescherten Pixel.
- Wichtige Konturen sind in der vorhandenen dunklen, warmen Palettenfamilie lesbar. Keine pauschal dicke schwarze Linie um jedes Pixel und keine Gitterlinien zwischen allen Tiles.
- Lichtkante und Schatten folgen einer konsistenten Richtung: Licht von Nordwesten, Schatten nach Südosten. Das ist eine klare Darstellungsregel, keine Simulation dynamischer 3D-Beleuchtung.
- Materialien unterscheiden sich durch Tonwert und Muster: Holz durch Maserung, Stein durch Fugen und unregelmäßige Flächen, Stoff durch große ruhige Farbflächen, Metall durch klare helle Kanten, Boden durch Körnung oder Vegetation.
- Texturdetails müssen auf 16×16 funktionieren. Einzelne Pixel dürfen keine Bedeutung tragen, die beim nächsten Zoomschritt vollständig verschwindet.

Kein Asset benötigt einen professionell gezeichneten Vektor-Master, ein PSD-Projekt oder ein externes Animationspaket. Agents müssen editierbare JSON-Pixelquellen liefern.

## 5. Palette und Helligkeit

assets/atlas/base-palette.json bleibt die einzige Farbtabelle. Die bestehende 32-Farben-Palette ist die Grundlage; Zeichnungen verwenden ausschließlich ihre Schlüssel. Hex-Werte gehören in die Palette, niemals in einzelne Zeichnungen.

- Die Grundwelt nutzt die hellen, natürlichen Farben der vorhandenen Palette: Gras- und Blattgrün, warme Erdtöne, helles Holz, steinige Grau-/Beigetöne, Wasserfarben und klare Materialakzente.
- Dunkle Konturen und Schatten schaffen Tiefe; sie dürfen nicht die Grundhelligkeit der Welt dominieren.
- Farben kommunizieren Bedeutung, ersetzen aber nie Form und Silhouette. Eine Ressource oder Fraktion muss auch für farbfehlsichtige Spieler anhand ihrer Form unterscheidbar sein.
- Neue Paletten oder parallele Palettensysteme sind nicht Teil dieses Auftrags. Falls die bestehende Palette für einen konkreten Assettyp nachweislich nicht reicht, wird das als gezielte Erweiterung derselben base-Palette geprüft – nicht als neue Pipeline.

## 6. Bewohner, Objekte und sichtbare Handlungen

Ein Bewohner ist eine räumliche Figur mit Fußpunkt, Richtung, Handlung und gegebenenfalls sichtbarer Ausrüstung oder Ladung. Animation zeigt den Zustand, den der Kern liefert.

- Gehen zeigt die tatsächliche Bewegungsrichtung.
- Tragen zeigt die tatsächlich transportierte Ladung.
- Arbeit zeigt das passende Werkzeug und den Kontakt zum tatsächlichen Arbeitsplatz.
- Essen, Schlafen und Ruhen finden am passenden Objekt oder Platz statt.
- Militärische Figuren unterscheiden sich durch Ausrüstung, Haltung, Banner und Formation von Zivilisten.
- Ein Objekt wird nicht nur durch ein Icon ersetzt, wenn es für eine Handlung gebraucht wird. Die Figur muss das reale Weltobjekt erreichen und benutzen.
- Produktionsfortschritt, Transport und Lieferung müssen eine sichtbare Ursache und ein sichtbares Ergebnis haben.

Die konkrete Simulation und ihre Owner stehen in den Gameplay- und Simulationsverträgen. Dieser Vertrag legt fest, wie ihre Wahrheit erkennbar wird.

## 7. Lesbarkeit der Systeme

Die Welt ist die primäre Erklärungsebene. Ein Spieler soll physische Abläufe verstehen, ohne technische Panels lesen zu müssen.

| Vorgang | Sichtbarer Hinweis |
|---|---|
| Arbeit | Bewohner am Arbeitsplatz, passendes Werkzeug, nachvollziehbare Arbeitsanimation |
| Fehlendes Material | Objekt/Arbeitsplatz bleibt untätig; verständlicher Engpass am betroffenen Ort |
| Transport | Träger oder Karren mit Ladung, sichtbarer Weg und tatsächlicher Zielort |
| Lieferung | Ladung verschwindet beim Träger und erscheint im Zielbestand |
| Überlastung | Last, Trägerzahl oder Transportmittel machen das Problem sichtbar |
| Wegnutzung | wiederkehrende Bewegung verdichtet den Boden und lässt einen Pfad entstehen |
| Bau | Gerüst/Bauzustand, Materialanlieferung und sichtbarer Baufortschritt |
| Beschädigung/Verfall | erkennbare Risse, fehlende Teile, Bewuchs oder Schutt statt nur eines Statuswerts |
| Militärbewegung | Formation, Ausrichtung, Banner und Route |
| Schlacht | Einheiten bewegen sich, binden Gegner, verlieren Stärke, weichen aus oder ziehen sich zurück |
| Wetter | sichtbare und farbliche Veränderung der Welt, ohne die UI unlesbar zu machen |

Farbe allein ist kein ausreichender Zustandshinweis. Wichtige Zustände verwenden zusätzlich Form, Position, Animation oder ein verständliches Symbol.

## 8. Wetter, Jahreszeit und Weltzustand

Die Welt startet visuell hell und freundlich. Die Optik passt sich jedoch dem tatsächlichen Weltzustand an:

- Regen und schwere Bewölkung dunkeln die **Welt** sichtbar ab. Boden, Gebäude, Figuren und Vegetation erhalten einen kühleren, dunkleren Gesamteindruck.
- Nasse Böden bekommen mit vorhandenen Tile-Varianten und transparenten Overlays mehr Glanz beziehungsweise dunklere Flächen.
- Nebel reduziert Fernkontrast, darf aber Wege, Einheiten und wichtige Objekte nicht vollständig verschlucken.
- Schnee hellt Flächen auf und verändert die Materiallesbarkeit; er ist keine weiße Ebene, die alle Kanten verdeckt.
- Dürre lässt Vegetation und Boden austrocknen und entsättigt die betroffenen Flächen.
- Nacht reduziert Helligkeit und wärmt lokale Lichtquellen; wichtige Interaktionen und Figuren bleiben auffindbar.

Die Umsetzung nutzt zuerst bestehende Möglichkeiten: Farb-Tints, Alpha-Overlays, vorhandene Tile-Varianten, Animationsframes und Render-Pässe. Keine Wetter-Sonderengine, keine Pflicht zu einem neuen Shader-System. Die UI bleibt unabhängig vom Welt-Tint gut lesbar.

## 9. LOD: immer dieselbe Welt

LOD ist eine Darstellungsentscheidung und kein anderer Simulationsmodus.

| Sicht | Darstellung |
|---|---|
| Nah | klare Figurensilhouette, Bewegungsframes, Werkzeug, Ladung, Objektkontakt und Materialdetails |
| Siedlung | vereinfachte Figuren mit erkennbarer Handlung; Möbel, Gebäudegrenzen, Lager und Wege bleiben unterscheidbar |
| Region | sehr kleine Einzelfiguren oder kompakte Gruppenmarker, sichtbare Transportströme, Straßen, Festungen und Formationen |
| Welt | kompakte Siedlungs- und Armeedarstellung, Marschrichtungen und strategische Verbindungen; wichtige Bewegungen bleiben sichtbar |

- Zoom darf Animationen vereinfachen oder Frames auslassen, aber niemals Positionen, Identitäten, Routen, Ladung oder Interaktionen verändern.
- Wenn mehrere Figuren bei großer Entfernung unter die Pixelauflösung fallen, dürfen sie im **Bild** als Dichte-/Gruppendarstellung zusammengefasst werden. Beim Heranzoomen werden dieselben zugrunde liegenden Entitäten wieder einzeln sichtbar.
- Aktive, spielrelevante Vorgänge dürfen nicht durch einen LOD-Wechsel unsichtbar werden. Schlachten, Marschbewegungen, Transport und sichtbare Arbeit behalten eine lesbare Darstellung.
- Unbeobachtete Weltbereiche laufen nach Simulationsverträgen weiter. Kamera und Zoom sind niemals Auslöser einer Zustandsänderung.
- Das Renderbudget richtet sich nach sichtbarer Fläche und Detailstufe, nicht nach der Gesamtzahl der in der Welt existierenden Figuren.

## 10. UI und Informationshierarchie

- Die Welt bleibt die größte und wichtigste Fläche.
- Aktionen werden am Weltobjekt ausgelöst. Listen dienen nur für echte Verwaltungs- und Statistikaufgaben.
- Auswahl, Inspektor, Status und Ereignisse erklären den Grund einer Handlung oder Blockade.
- Symbole müssen auch in klein verständlich sein und dürfen keine technische Fachsprache voraussetzen.
- Spieltexte kommen aus content/strings.json. Keine Kern-, Render-, Tick-, Hash- oder Assetbegriffe im normalen Spieltext.
- Welt-Tints und Wettereffekte dürfen die UI nicht abdunkeln.
- Animationen und Effekte dürfen Interaktionspunkte nicht verdecken.

## 11. Verbindliche bestehende Produktionspipeline

Es wird **keine neue Grafikpipeline** eingeführt. Maßgeblich bleiben:

1. JSON-Pixelquellen in assets/drawings/ und assets/atlas/.
2. Die bestehende globale Palette assets/atlas/base-palette.json.
3. Die vorhandenen Generatoren für Gelände, Weltkarte und Gebäude.
4. scripts/build_asset_atlas.py mit bestehendem Manifest und Binärindex.
5. Der vorhandene Raylib-Atlasloader und die bestehenden Render-Pässe.
6. Dieselben Asset-IDs, Anker und Frame-Dauern für alle Clients.

Nicht Teil der Lösung sind: Skelett-/Knochenanimation, frei deformierbare Sprites, Materialshader pro Objekt, ein zweites Atlasformat, Laufzeit-JSON-Parsing, eine neue Engine oder ein zusätzlicher Renderer. Verbesserungen müssen in die vorhandene Pipeline passen.

## 12. Agenten-Abnahme für jedes Asset

Ein Asset ist erst fertig, wenn alle Punkte erfüllt sind:

- Es erfüllt den 90°-Draufsicht-Vertrag und hat keine Iso-/Seitenflächen.
- Seine Funktion ist ohne Beschriftung an Silhouette und Material erkennbar.
- Es verwendet ausschließlich vorhandene Palettenindizes.
- Maße, Pixelzeilen, Anker und Frame-Dauern bestehen den bestehenden Validator.
- Es ist als JSON-Quelle diffbar und lässt sich reproduzierbar in den Atlas bauen.
- Es ist im Kontaktblatt und im echten Raylib-Spielbild geprüft.
- Es bleibt in Nah-, Siedlungs- und Regionssicht unterscheidbar.
- Eine Handlung zeigt den passenden Gegenstand und den tatsächlichen Kontakt.
- Die Helligkeit und Kontur passen zur Welt bei Sonne, Regen und Nacht.
- Es wurde keine zweite Pipeline oder ein nicht vorhandenes Tool vorausgesetzt.

Ein valides JSON ist nur ein strukturell gültiges Asset. Es ist noch kein gutes oder lesbares Spielbild. Der verbindliche Darstellungsnachweis steht in [Visuelle Wahrheit](../08-validation/visual-truth.md).
