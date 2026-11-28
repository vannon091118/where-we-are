# Zeichnungen durch Agenten

Ein Agent schreibt eine JSON-Datei. Die Engine setzt Pixel.

## Schema

- `id` eindeutig
- `width`, `height` ganze Zahlen
- `palette` verweist auf `assets/palettes/<id>.json`
- `anchor` in Pixeln, Fußpunkt
- `frames[]` mit `durationMs` und `pixels`

Jede Zeile von `pixels` hat genau `width` Zeichen. Es gibt `height` Zeilen. `.` ist transparent, sofern die Palette das sagt. Jedes andere Zeichen ist ein Schlüssel in `colors`. Hex-Werte in der Zeichnung sind verboten.

## Beispiel

`assets/drawings/examples/human-worker-idle.json` auf Palette `base`. Zwei Frames, 16 auf 24. Preflight prüft die Längen.

Animationen bleiben bei diesem Raster, bis ein späterer Vertrag Knochen einführt. Der führt sie nicht nebenbei ein.
