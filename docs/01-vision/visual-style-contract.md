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

Die Region ist 64 auf 40 Felder groß (2048 auf 1280 Weltpunkte). Die Leinwand ist 960 auf 540 Bildpunkte.

| Stufe | Ausschnitt | Zweck |
|---|---|---|
| 50 % | 1920 × 1080 Weltpunkte | ganze Region, Planung, Bauflächen |
| 75 % | 1280 × 720 | Übersicht über die Siedlung |
| 100 % | 960 × 540 | arbeiten und lesen (Vorgabe) |
| 150 % | 640 × 360 | Gebäude und Wege prüfen |
| 200 % | 480 × 270 | Figuren und Animationen |

Gewechselt wird mit Mausrad, `+`/`−` oder den Knöpfen; `G` schaltet das Bauraster. Das Raster zeigt jede Zelle als Linie und belegte Zellen getönt, damit beim weiten Blick sichtbar bleibt, wo gebaut werden kann.

Weiter als die Region zoomt die Ansicht nicht sinnvoll: dann steht die Region mittig, außen liegt offenes Land. Die Kamera folgt den Bürgern, hält aber Lager, Feuer und Staude im Bild, weil sie bedienbar sind.

## Bauweise

Gebäude sind Räume, keine Möbelhaufen: Boden, Wände, Eingang, Einrichtung. Die Regeln, die einen Raum gültig machen, stehen mit ihren Quellen in [referenz-songs-of-syx](referenz-songs-of-syx.md). Zeichnerisch gilt: Wände und Dächer müssen von oben als solche lesbar sein — Dach mit First und Schattierung, Wand mit anderer Plankenrichtung, Eingang dunkel und gerahmt.

## Weltkarte

Die Karte zeigt dieselbe Welt wie die Region, nur weiter heraus: eine Fläche je Region mit Geländekachel, eine farbige Linie je Macht, kleine Häuser für Siedlungen, Wimpel und Name mit Einwohnerzahl, Karawanen und Ereignisse darüber. Vorbild ist die Weltkarte der Steam-Fassung von Dwarf Fortress: Biome als Fläche, Grenzen als Linie, Städte als Symbol, Jahre und Mächte in einer schmalen Leiste statt in einem Menü.

- Farben: eigene Siedlung Orange, Krone Rot, Hafen Grün, Mark Violett, freies Land ohne Rahmen. Die Legende zählt die Regionen je Macht.
- Kein Raster über die ganze Karte: jede Region setzt ihr Kachelmuster anders an, darüber weiche Flecken aus dem Seed.
- Die Vorgeschichte steht als Liste neben der Karte, höchstens fünf Zeilen, jüngste zuerst. Keine Chronik zum Aufklappen, keine Filter.
- Die Sichtstufen gelten auch hier: 100 % zeigt alle zwölf Regionen, 200 % Details und Beschriftung.

Rechnung und Regeln: `docs/03-world/world-history-and-factions.md`.
