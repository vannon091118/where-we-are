# Zeichnungen durch Agenten

Ein Agent schreibt eine JSON-Datei. Die Engine setzt Pixel.

## Schema

- `id` eindeutig
- `schemaVersion` ganzzahlig, aktuell 1
- `width`, `height` ganze Zahlen
- `palette` ist `base`; die Tabelle steht in `assets/atlas/base-palette.json`
- `anchor` in Pixeln; Figuren/Objekte verwenden den Fußpunkt, transparente Feld-Overlays den Zellursprung `0,0`
- `frames[]` mit `durationMs` und `pixels`, höchstens 16 Frames

Jede Zeile von `pixels` hat genau `width` Zeichen. Es gibt `height` Zeilen. `.` ist transparent, sofern die Palette das sagt. Jedes andere Zeichen ist ein Schlüssel in `colors`. Hex-Werte in der Zeichnung sind verboten. Eine unbekannte Farbe, ein fehlender Frame oder eine ungültige Dauer blockiert den Build.

## Vom JSON zum Host

Für die generierten Geländekacheln ist `scripts/gelaende_tiles.py` die Zeichenquelle. Die Hilfen `grid()`, `put()`, `box()` und `dots()` zeichnen direkt in ein 16×16-Raster. Mehrbild-Assets liefern mehrere Raster aus derselben Funktion; jeder Frame erhält seine eigene `durationMs`. Die erzeugten JSON-Dateien werden durch `scripts/build_gelaende_atlas.py` und danach `scripts/build_asset_atlas.py` in den gemeinsamen Katalog und Atlas übernommen.

Die fertigen Zeichnungen lassen sich in der Browser-Preview über **Tile-Labor** oder direkt unter `/asset-lab` ansehen. Der Raylib-Beleg `--assets` zeigt denselben Atlas samt Animationszuständen; `--world-live` zeigt die laufende Weltansicht.
 
## Vom JSON zum Host

`scripts/build_asset_atlas.py` prüft alle Zeichnungen und schreibt eine Atlastextur, einen Binärindex und ein Manifest nach `build/assets/`. Der Host lädt nur diese Ausgabe. Frames einer Zeichnung liegen nebeneinander; der Anker bleibt der Fußpunkt. Der Vertrag steht in [asset-contract.md](asset-contract.md). Der Beleg ist [raylib-p1-assets.png](../09-planning/bilder/raylib-p1-assets.png); P4 benutzt denselben Loader für Stätten und Figuren im Weltbild.

## Beispiel

`assets/drawings/examples/human-worker-idle.json` auf Palette `base`. Zwei Frames, 16 auf 24. Preflight prüft die Längen.

Animationen bleiben bei diesem Raster, bis ein späterer Vertrag Knochen einführt. Der führt sie nicht nebenbei ein.
