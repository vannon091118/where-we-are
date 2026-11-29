# Bildsprache

Reduziert, lesbar, wenige Farben. Figuren haben eine klare Silhouette. Die Palette `base` ist die einzige Quelle für Farbwerte. Zeichnungen nennen Indizes, keine Hex-Zahlen.

Zielgröße einer Person: 16 auf 24 Pixel, Fußpunkt im Anker der Zeichnung. Animation ist eine Folge von Frames mit Dauer. Kein externes Grafikpaket, keine Lizenz an einer PNG, die ein Agent nicht diffen kann.

Die Engine skaliert ganzzahlig. Sie filtert nicht weich. UI-Text ist kein Pixel-Sprite; UI-Text kommt aus der String-Matrix.

## Eine Palette

`assets/atlas/base-palette.json` ist die einzige Farbtabelle: 32 Farben, Schlüssel `1`–`9` und `a`–`v`. Gelände, Stätten, Gebäude und Figuren nennen nur diese Indizes. `assets/palettes/base-palette.json` ist eine Kompatibilitätskopie für den Preview-Prüfpfad; beide Tabellen müssen gleich sein, und der Preflight vergleicht sie. Eine dritte Palette gibt es nicht.

Figurenwerkzeug: `q` Steinblatt, `j` Holzstiel, `v` Mund und Last. Eine Zeichnung mit einem Schlüssel außerhalb der Tabelle ist ein Buildfehler, kein stilles Transparent.

## Sicht

Die Region ist 128 auf 80 Felder groß (4096 auf 2560 Weltpunkte). Die Preview-Leinwand ist 960 auf 540 Bildpunkte; der Raylib-Host rendert 480 auf 270 und skaliert ganzzahlig. Die Baufläche ist bewusst groß: Strategie entsteht aus Platz, nicht aus Enge. Die Preview ist mit D-75 eingefroren und liest Gelände und Stätten aus dem Kern.

| Stufe | Ausschnitt | Zweck |
|---|---|---|
| 20 % | 4800 × 2700 Weltpunkte | die ganze Region samt Rand: Bauflächen und Wege auf einen Blick |
| 30 % | 3200 × 1800 | Regionsteile, Flussläufe, freie Flächen |
| 45 % | 2133 × 1200 | Übersicht über Land, Wasser und Siedlung |
| 60 % | 1600 × 900 | Siedlung und Umland, Dächer als Baukörper |
| 80 % | 1200 × 675 | Höfe, Wege und Nachbarschaft |
| 100 % | 960 × 540 | arbeiten und lesen (Vorgabe) |
| 150 % | 640 × 360 | Gebäude und Wege prüfen |
| 200 % | 480 × 270 | Figuren, Kacheln, Material |
| 300 % | 320 × 180 | einzelne Kachel als Materialprobe |
| 450 % | 213 × 120 | engste Stufe: Bodenstruktur, Material und Figur von Nahem |

Gewechselt wird mit Mausrad, `+`/`−` oder den Knöpfen; `G` schaltet das Bauraster. Das Raster zeigt jede Zelle als Linie und belegte Zellen getönt, damit beim weiten Blick sichtbar bleibt, wo gebaut werden kann.

Skalierung: Point-Filter auf jeder Stufe, kein Weichzeichnen. Die frühere Regel „weiter als 100 % weich“ ist mit D-76 ersetzt. Welt und UI sind getrennt: die Welt liegt im 480×270-Puffer, Text und Bedienflächen folgen im Bildschirmraum. Beschriftungen der Weltkarte werden mit `1 / Sicht` gesetzt und bleiben dadurch auf jeder Stufe gleich groß. Die Weltpunkte je virtuellem Pixel stehen im [Darstellungsvertrag](../07-engine/presentation-contract.md).

Die Host-Kamera startet auf der Siedlung und hält Lager, Feuer und Staude im Bild. In P4 ist sie frei setzbar; ein automatisches Folgen der Bürger ist noch nicht implementiert und keine Zusage. Bei 20 % liegt die ganze Region im Bild, außen liegt offenes Land.

## Licht und Boden

Das Licht kommt aus Nordwesten. Alles, was steht — Figur, Baum, Staude, Zelt, Feuerstelle — wirft eine Silhouette nach Südosten (`preview/lib/light.js`). Der Schatten ist die Zeichnung selbst, schwarz und halbtransparent, kein zweites Bild und keine eigene Palette: so bleibt er an jedem Material gleich und verrät trotzdem die Form. Die Silhouette wird einmal je Bild gebaut und gemerkt, gezeichnet wird danach nur ein `drawImage` — kein Filter je Bild, damit 48 Figuren bezahlbar bleiben. Versatz 2,2 auf 1,6 Bildpunkte.

Ab 200 % bekommt der Boden Struktur (`preview/lib/ground-detail.js`): Grashalme, Erdschollen, Kiesel und Wegekrümel. Die Lage kommt aus Seed und Feldposition, nicht aus Zufall zur Laufzeit — dieselbe Welt zeigt dieselben Halme, und beim Neuladen flimmert nichts. Die Größen stehen in **Bildpunkten**, nicht in Feldern: sonst wüchse das Detail mit dem Zoom zum Balken. Unter Räumen liegt kein Boden; dort hat das Haus ihn gedeckt. Weiter heraus als 200 % wird nichts gezeichnet: in der weiten Sicht würde Detail nur flimmern.

Beleg: [`raylib-p4-world-450.png`](../09-planning/bilder/raylib-p4-world-450.png) (450 %, Zelthof und Figuren aus dem Host), [`raylib-p4-world-100.png`](../09-planning/bilder/raylib-p4-world-100.png) (100 %, Siedlung mit Schatten) und [`raylib-p5-hud-4x.png`](../09-planning/bilder/raylib-p5-hud-4x.png) (HUD im Bildschirmraum).

## Bauweise

Gebäude sind Räume, keine Möbelhaufen: Boden, Wände, Eingang, Einrichtung. Die Regeln, die einen Raum gültig machen, stehen mit ihren Quellen in [referenz-songs-of-syx](referenz-songs-of-syx.md). Zeichnerisch gilt: Wände und Dächer müssen von oben als solche lesbar sein — Wand mit anderer Plankenrichtung, Eingang dunkel und gerahmt.

### Räume

Der Bausatz liegt in `assets/atlas/gebaeude/`: 17 gezeichnete 16 × 16-Kacheln, dieselbe Materialsprache wie das Gelände (Lichtkante oben links, Schatten unten rechts, Struktur in der Fläche), nur Indizes der Atlas-Palette.

| Teil | Zeichnungen | Regel |
|---|---|---|
| Wand | `raum-wand-n`, `-s`, `-w`, `-e`, `raum-wand-ecke` | 7 px breites Band auf der Feldkante: außen dunkle Silhouette, dann Lichtkante, Mauerwerk, innen Schatten |
| Boden | `raum-boden` (Diele), `raum-boden-stein` (Platten) | Wohnen und Lager Diele, Werkstatt Stein |
| Tür | `raum-tuer` | in der Südwand, Rahmen aus Stein, Flügel aus Holz |
| Einrichtung | `raum-bett`, `raum-amboss`, `raum-kiste` | durchscheinend über dem Boden, ein Feld je Teil |
| Acker | `raum-zaun` plus `karte-acker-1..2` | Zaun auf dem Rand, Furchen innen |
| Weg | `raum-weg`, `raum-weg-saum` | fester Belag, Saum nur nach außen |
| Zwischenzustand | `raum-geruest` | Vorschau vor dem Klick, halbtransparent |
| Marken | `raum-auswahl`, `raum-belegt` | Auswahlfeld und belegtes Feld |

### Dächer

Im weiten Blick (unter 75 %) deckt ein Dach den Grundriss; ab 75 % verschwindet es und der Innenraum mit Möbeln tritt hervor. Die Dachschicht wird getrennt gebacken (`preview/lib/terrain.js` → `bakeRoofs`) und nur über die Siedlung gelegt.

Jede Raumart hat **Material und Form**:

| Raum | Material | Form | Aufbau |
|---|---|---|---|
| Wohnung | Stroh (`dach-stroh*`) | Satteldach | First in der Mitte, Traufe an beiden Längsseiten, Giebelkante an den Enden |
| Werkstatt | Ziegel (`dach-ziegel*`) | Satteldach | wie Wohnung, zusätzlich Schornstein auf dem First (`dach-schornstein`) |
| Lager | Schindel (`dach-schindel*`) | Pultdach | hohe Kante im Norden, Fläche mit Gefälle nach Süden, Ladeluke (`dach-luke`) |

Rollen je Material: Fläche (`dach-<material>`), First (`-first`), Traufe (`-traufe`). Das Material erkennt man an der Farbe (Stroh hell, Ziegel rot, Schindel braun), die Form am Verlauf: das Satteldach hat eine Kante in der Mitte, das Pultdach nicht.

Regeln:

- Der First läuft über die **lange** Seite des Grundrisses. Die Kachel wird dafür gedreht, nicht neu gezeichnet.
- Die Nordkante ist ein 3 px Wandband mit Lichtkante, die Südseite die Traufe; die Giebelseiten bekommen eine 2 px Kante. Ein Dach hat damit einen geschlossenen Umriss.
- Stoßen zwei Dächer aneinander, teilen sie die Kante: die Traufe weicht der Fläche, die Giebelkante entfällt. Ein Komplex liest sich als ein Bau, nicht als Fuge.
- Der Schatten liegt unter dem Dach (Süden und Osten), nicht zwischen Dächern.
- Unter dem Dach liegt eine Neigung: die Nordseite ist heller, die Südseite dunkler — beim Satteldach ab dem First, beim Pultdach von der hohen Kante.

Wände gehören dem **Komplex**, nicht dem einzelnen Raum: sie liegen nur auf den Außenkanten. Zwei Räume teilen sich deshalb eine Wandlinie, ohne dass eine Fuge, eine doppelte Wand oder ein Versatz entsteht. Wege zeichnen ihren Saum nur dort, wo sie auf Gelände treffen, damit eine Wegfläche durchläuft.

Die Siedlung trägt einen Hoheitsrand in der Kontrollfarbe der Macht, der die Region gehört — ein Rand um die Baufläche, kein Schleier über den Kacheln. Auf der Weltkarte liegt zusätzlich ein Schleier derselben Farbe über dem Siedlungsfleck jeder Region.

Ablauf und Zahlen: [Bauen und Räume](../02-gameplay/building-and-rooms.md).

## Region und Gelände

Die Region ist 128 × 80 Felder (4096 × 2560 Weltpunkte). Das Gelände kommt aus dem Look des Kerns (Seed), ist in 16 × 16-Kacheln gezeichnet und wird auf 32 Weltpunkte gebacken.

### Varianten gegen die Wiederholung

Jede Fläche hat mehrere Zeichnungen mit gleicher Grundfarbe und anderem Muster. Beim Backen wählt `preview/lib/terrain.js` je Feld **deterministisch** aus Seed und Position (`hash(col, row, seed + 903)`) eine Variante — nie zur Laufzeit zufällig, sonst springt das Bild beim Neuzeichnen.

| Gelände | Varianten |
|---|---|
| Gras | `grass`, `grass-b` (Klee), `grass-c` (heller Hof) |
| Gras mit Büscheln | `grass-tuft`, `grass-tuft-b` (Horste) |
| Trockengras | `grass-dry`, `grass-dry-b` (lange Halme) |
| Waldboden | `forest-floor`, `forest-floor-b` (Laub, Wurzeln) |
| Sand | `sand`, `sand-b` (Rippeln) |
| Wasser | `water-deep-b..d`, `water-shallow-b..d` (gestreute Wellen) |

Die Grundkacheln von tiefem und flachem Wasser führen ihre Wellen in langen Diagonalen; über einen See gesetzt ergeben sie ein Linienraster. In der Region wird deshalb nur aus den gestreuten Varianten gewählt, die Grundkachel bleibt der Weltkarte.

Über den Kacheln liegen zwei weiche Schichten: Ellipsen mit weichem Rand in zwei Größen (Abstand 11 und 5 Felder, Lage und Größe aus dem Seed) und einzelne Grasbüschel und Steinchen. Rechtecke über dem Feldraster sind verboten — sie ergeben auf weiter Sicht ein Karomuster, also genau die Wiederholung, die weg soll.

Gezeichnet in `scripts/gelaende_tiles.py`, gebaut von `scripts/build_gelaende_atlas.py`; die Dachkacheln liegen in `scripts/dach_tiles.py` und werden von `scripts/build_bau_atlas.py` mitgeschrieben.

## Weltkarte

Die Karte zeigt dieselbe Welt wie die Region, nur weiter heraus. Vorbild ist die Weltkarte der Steam-Fassung von Dwarf Fortress: Biome als gezeichnete Fläche, Grenzen als Linie, Städte als Symbol, Jahre und Mächte in einer schmalen Leiste statt in einem Menü.

### Gelände

Jede Region ist 12 × 9 Kacheln groß (384 × 288 Weltpunkte), die Kachel ist 16 × 16 Pixel und wird auf 32 Weltpunkte gezeichnet. Die Kacheln liegen auf einem Raster über die ganze Karte, damit sie an Regionsgrenzen ohne Versatz aneinanderliegen.

| Gelände | Zeichnungen |
|---|---|
| Gras | `karte-gras-1..3` (gleiche Grundfarbe, andere Halme) |
| Acker | `karte-acker-1..2` (Furchen längs und quer) |
| Wald | `karte-wald-1..3` (Kronen, dichter Kern, Lichtung) |
| Hügel | `karte-huegel-1..3` (Rücken mit Lichtkante und Schatten) |
| Berge | `karte-berg-1..2` (Grate, Kammlinie, Schneeflecken) |
| Sand | `karte-sand-1..2` (Dünen, feuchter Saum) |
| Wasser | `karte-wasser-1..2`, `karte-wasser-ufer` (Tiefe, Wellen, Schaum) |
| Sumpf | `karte-sumpf-1..2` (Wasserlöcher, Bulten, Röhricht) |
| Kanten | `karte-ufersaum`, `karte-wassersaum`, `karte-waldrand`, `karte-steinrand`, `karte-sandrand`, `karte-sumpfrand` |

Kanten sind durchscheinende Zeichnungen. Sie werden über die Nachbarkachel gelegt und für die vier Seiten gedreht: Land bekommt am Wasser Sand, Kies und Schaum, Wasser bekommt eine Schaumlinie, Wald und Fels greifen mit einzelnen Kronen und Geröll auf die Nachbarfläche über. So fügen sich Küsten und Regionsgrenzen ohne harte Kante zusammen.

Gezeichnet wird in `scripts/karte_tiles.py`, gebaut von `scripts/build_world_atlas.py`. Die ganze Karte wird einmal in eine Fläche gebacken (`preview/lib/world-terrain.js`); beim Zoomen wird nur diese Fläche skaliert.

### Lesbarkeit

- Kontrollfarben liegen als Band am Rand der Region, aber nur dort, wo der Besitzer wechselt. Regionen derselben Macht teilen sich eine Kante ohne Linie; freies Land hat kein Band. Die Fläche darunter bleibt Textur, die Farbe ersetzt sie nicht.
- Siedlungen sind kleine Häuser in der Kontrollfarbe, Wimpel und Name mit Einwohnerzahl stehen am unteren Rand der Region.
- Die Karte liegt auf einem Kartenblatt, nicht im Nichts.
- Die Vorgeschichte steht als Liste neben der Karte, höchstens fünf Zeilen, jüngste zuerst. Keine Chronik zum Aufklappen, keine Filter.
- Sichtstufen wie in der Region. 50 % zeigt alle zwölf Regionen, 100 % einzelne Regionen mit Beschriftung, 200 % Kacheln und Material.

Rechnung und Regeln: `docs/03-world/world-history-and-factions.md`.
