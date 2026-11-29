# Zeichnungen durch Agenten

Ein Agent schreibt eine JSON-Datei. Die Engine setzt Pixel.

## Schema

- `id` eindeutig
- `schemaVersion` ganzzahlig, aktuell 1
- `width`, `height` ganze Zahlen
- `palette` ist `base`; die Tabelle steht in `assets/atlas/base-palette.json`
- `anchor` in Pixeln, Fußpunkt
- `frames[]` mit `durationMs` und `pixels`, höchstens 16 Frames

Jede Zeile von `pixels` hat genau `width` Zeichen. Es gibt `height` Zeilen. `.` ist transparent, sofern die Palette das sagt. Jedes andere Zeichen ist ein Schlüssel in `colors`. Hex-Werte in der Zeichnung sind verboten. Eine unbekannte Farbe, ein fehlender Frame oder eine ungültige Dauer blockiert den Build.

## Vom JSON zum Host

`scripts/build_asset_atlas.py` prüft alle Zeichnungen und schreibt eine Atlastextur, einen Binärindex und ein Manifest nach `build/assets/`. Der Host lädt nur diese Ausgabe. Frames einer Zeichnung liegen nebeneinander; der Anker bleibt der Fußpunkt. Der Vertrag steht in [asset-contract.md](asset-contract.md). Der Beleg ist [raylib-p1-assets.png](../09-planning/bilder/raylib-p1-assets.png); P4 benutzt denselben Loader für Stätten und Figuren im Weltbild.

## Beispiel

`assets/drawings/examples/human-worker-idle.json` auf Palette `base`. Zwei Frames, 16 auf 24. Preflight prüft die Längen.

Animationen bleiben bei diesem Raster, bis ein späterer Vertrag Knochen einführt. Der führt sie nicht nebenbei ein.
