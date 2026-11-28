# Bildsprache

Reduziert, lesbar, wenige Farben. Figuren haben eine klare Silhouette. Die Palette `base` ist die einzige Quelle für Farbwerte. Zeichnungen nennen Indizes, keine Hex-Zahlen.

Zielgröße einer Person: 16 auf 24 Pixel, Fußpunkt im Anker der Zeichnung. Animation ist eine Folge von Frames mit Dauer. Kein externes Grafikpaket, keine Lizenz an einer PNG, die ein Agent nicht diffen kann.

Die Engine skaliert ganzzahlig. Sie filtert nicht weich. UI-Text ist kein Pixel-Sprite; UI-Text kommt aus der String-Matrix.

## Zwei Paletten

Es gibt zwei Palettendateien, und ihre Schlüssel bedeuten nicht dasselbe:

| Datei | Wer nutzt sie | Schlüssel |
|---|---|---|
| `assets/atlas/base-palette.json` | Gelände, Stätten, Gebäude | 32 Farben, `1`–`9`, `a`–`v` |
| `assets/palettes/base-palette.json` | Figuren aus `preview/lib/figures.js` | 10 Farben, `1`–`9`, `a` |

Gleiche Schlüssel, teils andere Farben: `7` ist im Atlas Moosgrün, bei den Figuren Stein; `a` ist im Atlas dunkles Holz, bei den Figuren Rot. Eine Zeichnung darf nur Schlüssel der Palette nennen, gegen die sie gezeichnet wird. Ein Schlüssel, der dort fehlt, wird still transparent — die Figur sieht dann aus, als hätte sie das Teil nie gehabt. Werkzeug bei den Figuren: `9` Holzstiel, `7` Steinblatt.

## Sicht

Die Region ist 128 auf 80 Felder groß (4096 auf 2560 Weltpunkte). Die Leinwand ist 960 auf 540 Bildpunkte. Die Baufläche ist bewusst groß: Strategie entsteht aus Platz, nicht aus Enge.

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

Gewechselt wird mit Mausrad, `+`/`−` oder den Knöpfen; `G` schaltet das Bauraster. Das Raster zeigt jede Zelle als Linie und belegte Zellen getönt, damit beim weiten Blick sichtbar bleibt, wo gebaut werden kann.

Skalierung: weiter als 100 % wird weich gezeichnet, damit beim Schieben nichts flimmert; ab 100 % wird ohne Filter vergrößert, damit Kacheln Pixel bleiben und die Schrift nicht verwaschen wird. Beschriftungen der Weltkarte werden mit `1 / Sicht` gesetzt und bleiben dadurch auf jeder Stufe gleich groß.

Die Kamera folgt den Bürgern, hält aber Lager, Feuer und Staude im Bild, weil sie bedienbar sind. Ab 45 % und weiter heraus bleibt der Blick stehen, wo der Spieler ihn hinschiebt: Bauflächen planen braucht Ruhe. Bei 20 % liegt die ganze Region im Bild, außen liegt offenes Land.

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

Im weiten Blick (unter 75 %) deckt ein Dach den Grundriss: Schindeln in der Fläche, ein heller First in der Mitte des Raums, eine dunkle Traufe an der Südseite und ein Schatten nach Süden und Osten. Die Siedlung wirkt dadurch als gebauter Ort, nicht als Sammlung offener Böden. Ab 75 % verschwindet das Dach und der Innenraum mit Möbeln tritt hervor. Die Dachschicht wird getrennt gebacken (`preview/lib/terrain.js` → `bakeRoofs`) und nur über die Siedlung gelegt, nicht über die ganze Region.

| Teil | Zeichnungen | Regel |
|---|---|---|
| Dach | `raum-dach` | Schindelreihen mit Lichtkante oben, versetzten Stößen |
| First | `raum-dach-first` | helle Kammlinie in der mittleren Reihe des Raums |
| Traufe | `raum-dach-traufe` | unterste Reihe mit dunkler Kante und Strohspitzen |

Wände gehören dem **Komplex**, nicht dem einzelnen Raum: sie liegen nur auf den Außenkanten. Zwei Räume teilen sich deshalb eine Wandlinie, ohne dass eine Fuge, eine doppelte Wand oder ein Versatz entsteht. Wege zeichnen ihren Saum nur dort, wo sie auf Gelände treffen, damit eine Wegfläche durchläuft.

Die Siedlung trägt einen Hoheitsrand in der Kontrollfarbe der Macht, der die Region gehört — ein Rand um die Baufläche, kein Schleier über den Kacheln. Auf der Weltkarte liegt zusätzlich ein Schleier derselben Farbe über dem Siedlungsfleck jeder Region.

Ablauf und Zahlen: [Bauen und Räume](../02-gameplay/building-and-rooms.md).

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
