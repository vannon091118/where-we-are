# Asset-Pipeline

## Quellen und Erzeugnisse

Die gepflegten Zeichnungsquellen sind JSON-Dateien plus eine globale Palette. Diese Daten sind die editierbare Quelle, nicht das Laufzeit-Asset. `scripts/build_asset_atlas.py` validiert sie und erzeugt daraus `build/assets/atlas.png`, `build/assets/atlas.bin` und `build/assets/manifest.json`. Erzeugte Dateien sind reproduzierbare Build-Ausgaben und werden nicht manuell als zweite Wahrheit gepflegt. Der vollständige Vertrag steht im [Assetvertrag](asset-contract.md).

Die Konvertierung, Atlas-Aufteilung und Frame-Packung sind implementiert: Farben werden beim Build aufgelöst, Frames liegen nebeneinander, der Anker bleibt Quelldatum. Ein JSON-Asset gilt nicht deshalb als visuell korrekt, weil es syntaktisch gültig ist; der Host muss es zeichnen.

## Validierung

- Jede Zeile hat exakt die definierte Breite, jede Zeichnung die definierte Höhe.
- Palette und transparente Farbe müssen vorhanden sein.
- Unbekannte Zeichen, fehlende Palette oder ungültige Maße sind Buildfehler, kein stilles Magenta.
- Anker/Fußpunkt und Frame-Dauer bleiben explizite Quelldaten.
- Der Konverter muss deterministisch sein: gleiche Quelle und Toolchain erzeugen identische Asset-Ausgaben.

## Laufzeit

Der Host lädt `atlas.png` und `atlas.bin` einmal beim Start und setzt den Point-Filter. Alle Bodentexturen teilen sich denselben Atlas. Statische Felder landen als 16×16-Texel-Quads in einer 256×256-Chunk-Textur; bewegtes Wasser und transparente Effekte bleiben ein eigener Pass über den sichtbaren Feldern. Das vermeidet einen Re-Bake pro Animationsframe und hält die Texturquelle gemeinsam. Er interpretiert die Quell-JSON nicht als Simulationszustand und parst zur Laufzeit kein JSON. Simulation und Darstellung bleiben getrennt. NPC-Identität, Animation und visuelle Variation dürfen keinen Simulationszustand erzeugen oder verändern.

Seit P1 ist der Pfad belegt: `host/assets.c` liest den festen Index, `host/assets_demo.c` zeichnet Baum, Menschenlauf, Raumkachel, Zelt, Feuerstelle und Feld bei 2×; `host/world_view.c` und `host/world_chunks.c` nutzen denselben Loader für Stätten, Streuung, Figuren und Chunks. Der Lauf schreibt [raylib-p1-assets.png](../09-planning/bilder/raylib-p1-assets.png) und [raylib-p1-assets.json](../09-planning/bilder/raylib-p1-assets.json); Details im [M4-Beleg](../08-validation/raylib-m4-evidence.md).

Der Agenten-Bodensatz umfasst 17 Generatorzeichnungen: drei zusätzliche Materialmuster (Wildblumen, Wurzelboden, Kieselsand) plus die bestehenden Varianten. `grass-wind` und `water-glint` sind transparente 16×16-Overlays mit je vier Frames. Browser und Raylib nutzen dieselben Asset-IDs, Frame-Dauern und den gleichen 32-Bit-Koordinatenhash für Auswahl und Phasenversatz. Die Browser-Galerie ist unter `/asset-lab` erreichbar; sie rendert den echten `/api/atlas`-Katalog und spielt die Frames ab. Die regionale Browser-Szene legt die bewegten Felder nach dem statischen Bake darüber; Raylib macht dasselbe nach dem Chunk-Pass mit `host_world_chunks_draw_animated`. Native Live-Ansicht: `--world-live`.

Audio bleibt außen vor, bis ein Vertrag es benötigt. Hier wird keines nebenbei eingeführt.

## Bestand

`assets/drawings/world/` enthält je Site-Typ eine Zeichnung: `tree`, `stone_scatter`, `bush`, `bush_empty`, `ore_node`, `coal_node`, `clear_ground`, `field`, `firepit`, `store_tent`, `forge`, `engineering_shop`. `assets/drawings/human/` enthält `human-worker-walk` und `human-worker-carry`, `examples/` die ruhende Figur. Der Atlas fasst jetzt 130 Zeichnungen zusammen; die Figuren `human-worker-idle`, `-walk`, `-carry`, `-eat` und `-rest` sind im P4-Weltbild verdrahtet.

Der Preflight prüft jede Zeichnung: Maße, Zeilenbreite, Palettenzeichen, Frame-Dauer, Anker innerhalb der Fläche und mindestens einen Frame. Er prüft außerdem, dass jede Site-Regel aus `content/sites.json` eine Zeichnung hat und dass die drei Figurenanimationen vorhanden sind. Eine fehlende Zeichnung ist eine Blockade, kein stiller Platzhalter.

## Animationen

`content/animations/manifest.json` listet sechs Einzelclips (`idle`, `walk`
Süd/Nord, `carry`, `eat`, `rest`), je mit `frame_indices`, `durations_ms`,
Anker und Ausrüstung. `scripts/gen_host_clips.py` bäckt sie über
`scripts/gen_host_content.py` als `HOST_CLIPS[]` in `host/generated_content.h`;
`host/animation_clips.h` beschreibt die Laufzeitform, `host/assets.c` füllt die
Registry, `host/world_view.c` wählt Sprite und Frame je Bürgeraktion. Ein
eigener JSON-Parser im Host entfällt. `human-worker-eat` nutzt alle vier
Atlas-Frames (240 ms), der Atlas ist dafür maßgeblich.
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


## Art Direction ohne Pipeline-Wechsel

Die gewünschte helle Comic-Pixeloptik ist ein Qualitätsvertrag für die Inhalte, kein Anlass für einen neuen Build- oder Renderpfad. Die gepflegten JSON-Zeichnungen, zentrale base-Palette, vorhandenen Generatoren, Atlastextur, Binärindex, Manifest, Chunk-Bakes und Animationsclips bleiben die einzige Quelle und Ausführungskette.

Für die Darstellung werden zuerst bestehende Mittel verwendet: bessere Pixelzeichnungen, zusätzliche Frames im vorhandenen Schema, deterministische Terrainvarianten, vorhandene transparente Overlays und einfache Tints auf vorhandenen Render-Pässen. Keine Bones, kein per-Objekt-Materialsystem, kein Runtime-JSON, keine zusätzliche Engine und keine zweite Atlaspipeline.

Die gestalterischen Anforderungen – 90°-Draufsicht, offene Räume ohne Dächer, helle natürliche Comic-Farben, physisch lesbare Tätigkeiten und LOD – stehen ausschließlich im [visuellen Stil- und Lesbarkeitsvertrag](../01-vision/visual-style-contract.md).
