# Asset-Pipeline

## Quellen und Erzeugnisse

Die gepflegten Zeichnungsquellen bleiben JSON-Dateien plus zentrale Palette. Diese Daten sind die editierbare Quelle, nicht ein bereits fertiges Engine-Asset. Ein späterer Build-Schritt validiert sie und erzeugt daraus Defold-kompatible Texturen/Atlanten oder Tile-Quellen. Erzeugte Dateien sind reproduzierbare Build-Ausgaben und werden nicht manuell als zweite Wahrheit gepflegt.

Die konkrete Konvertierung, Atlas-Aufteilung, Kompression und Plattformgrößen sind noch nicht implementiert. Sie werden im Engine-Prototyp gemessen und festgelegt. Ein JSON-Asset darf nicht nur deshalb als visuell korrekt gelten, weil es syntaktisch gültig ist.

## Validierung

- Jede Zeile hat exakt die definierte Breite, jede Zeichnung die definierte Höhe.
- Palette und transparente Farbe müssen vorhanden sein.
- Unbekannte Zeichen, fehlende Palette oder ungültige Maße sind Buildfehler, kein stilles Magenta.
- Anker/Fußpunkt und Frame-Dauer bleiben explizite Quelldaten.
- Der Konverter muss deterministisch sein: gleiche Quelle und Toolchain erzeugen identische Asset-Ausgaben.

## Laufzeit

Die Engine lädt erzeugte Assets; sie interpretiert die Quell-JSON nicht als Simulationszustand. Simulation und Darstellung bleiben getrennt. NPC-Identität, Animation und visuelle Variation dürfen keinen Simulationszustand erzeugen oder verändern.

Audio bleibt außen vor, bis ein Vertrag es benötigt. Hier wird keines nebenbei eingeführt.

## Bestand

`assets/drawings/world/` enthält je Site-Typ eine Zeichnung: `tree`, `stone_scatter`, `bush`, `bush_empty`, `ore_node`, `coal_node`, `clear_ground`, `field`, `firepit`, `store_tent`, `forge`, `engineering_shop`. `assets/drawings/human/` enthält `human-worker-walk` und `human-worker-carry`, `examples/` die ruhende Figur.

Der Preflight prüft jede Zeichnung: Maße, Zeilenbreite, Palettenzeichen, Frame-Dauer, Anker innerhalb der Fläche und mindestens einen Frame. Er prüft außerdem, dass jede Site-Regel aus `content/sites.json` eine Zeichnung hat und dass die drei Figurenanimationen vorhanden sind. Eine fehlende Zeichnung ist eine Blockade, kein stiller Platzhalter.

## Schriften

`assets/fonts/` enthält die CC0-Pixel-Operator-Dateien `PixelOperator8.ttf`
(8 px) und `PixelOperator.ttf` (16 px) sowie `LICENSE.txt`. Der Host lädt sie
mit dem expliziten Latin-1-Bereich U+0020–U+00FF, setzt
`TEXTURE_FILTER_POINT` und zeichnet ohne Glättung. Die Binärdateien sind von
der UTF-8-/JSON-Prüfung des Preflights ausgenommen; Herkunft und SHA stehen im
[M3.1-Beleg](../08-validation/raylib-m3.1-evidence.md).

## Kartenkacheln

`assets/atlas/welt/` enthält den Kartensatz: 26 gezeichnete 16 × 16-Kacheln für Gelände und Kanten der Weltkarte, dazu Symbole (Karawane, vier Ereignisse, Banner). Quelle ist `scripts/karte_tiles.py`; `scripts/build_world_atlas.py` schreibt die JSON-Dateien, trägt sie in `assets/atlas/catalog.json` ein und zeichnet auf Wunsch ein Kontaktblatt (`--sheet artifacts/karte-tiles.png`). Alte Kartenkacheln, die das Skript nicht mehr erzeugt, fallen aus dem Katalog und aus dem Verzeichnis, damit keine tote Zeichnung bleibt.

Jede Kachel nennt nur Palettenindizes, hat einen Anker in der Mitte und genau eine Frame-Dauer. Kacheln sind so gezeichnet, dass Grundton und Struktur aneinanderpassen; die Kantenzeichnungen sind teilweise durchscheinend und werden zur Laufzeit gedreht, nicht gespiegelt.

## Gebäudekacheln

`assets/atlas/gebaeude/raum-*.json` ist der Bausatz der Siedlung: 17 gezeichnete 16 × 16-Kacheln für Wände als Kantenbänder, Dielen- und Steinboden, Tür, Einrichtung, Zaun, Weg mit Saum, Gerüst und zwei Marken. Quelle ist `scripts/gebaeude_tiles.py`; `scripts/build_bau_atlas.py` schreibt die Dateien, trägt sie in `assets/atlas/catalog.json` ein (Gruppe `gebaeude`) und zeichnet ein Kontaktblatt mit Schachbrett, damit durchscheinende Teile sichtbar sind (`--sheet artifacts/gebaeude-tiles.png`). Zeichnungen, die das Skript nicht mehr erzeugt, fallen aus Katalog und Verzeichnis; der Satz hat keine toten Einträge.

Die Kacheln werden nicht als fertige Gebäude gebacken, sondern zur Laufzeit zusammengesetzt (`preview/lib/rooms.js`): Boden je Feld, Wände nur auf den Außenkanten des Komplexes, Tür in der Südwand, Einrichtung innen. So bleibt jede Wand automatisch fugenlos, egal wie Räume aneinanderstoßen.
