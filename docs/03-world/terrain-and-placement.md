# Gelände und Stättenposition

Grundlage: D-72 (Geländequelle), D-74 (Stättenposition) und D-76
(Darstellung). Der Kern besitzt das Gelände; der Inhalt besitzt die Orte.

## Gelände

Die Region ist 128 × 80 Felder groß. Der Kern erzeugt beim Weltstart eine Karte
mit einem Byte je Feld. Sie ist materialisierter Weltzustand: sie steht im Save,
im Hash und in der Bauregel. Die Darstellung liest sie über eine View und
erzeugt kein zweites Gelände.

Die Erzeugung ist Festkomma und versioniert. Version 2 arbeitet mit Höhe und
Feuchte (0..1000), drei Rauschoktaven, einem Flusslauf zum niedrigsten Nachbarn,
Uferkanten, Klippen am Rand von Massiven, two Passes Glättung und einer
deterministischen Streuung von Grasbüscheln. Neu in Version 2: Das Rauschen
läuft in `x` um, Blur, Fluss, Ufer und Klippen rechnen über die Kante. `x` ist
damit ein Umlauf, `y` nicht; über den Pol hinaus klemmt der Sampler auf die
Randzeile. Wer über den Rand sampelt, bekommt die Gegenseite samt Höhe und
Material (`simcore/include/simcore_field.h`, `simcore/src/world_field.c`). Die Zahlen stehen im Kern, nicht in
der Anzeige. Eine Änderung der Erzeugung braucht eine neue Version; alte
Spielstände behalten ihre Karte.

Feldarten:

| Wert | Art | Baubar |
|---|---|---|
| 0 | Gras | ja |
| 1 | Gras mit Büscheln | ja |
| 2 | Trockengras | ja |
| 3 | Waldboden | nein |
| 4 | Sand | ja |
| 5 | flaches Wasser | nein |
| 6 | tiefes Wasser | nein |
| 7 | Berg | nein |
| 8–11 | Klippe nach Norden/Osten/Süden/Westen | nein |
| 12–15 | Ufer nach Norden/Osten/Süden/Westen | ja |
| 16 | freier Boden | ja |
| 17 | fruchtbarer Boden | ja |
| 18–20 | Weg waagerecht/senkrecht/Kreuz | ja |
| 21 | Furt | ja |
| 22 | Schlamm | ja |

Die View liefert Breite, Höhe, Version, den SHA-256-Digest über die Karte und
die Felder. Der Digest ist der schnelle Vergleich zwischen Host und CLI.

## Siedlungsanker und Stätten

`content/site-instances.json` trägt einen Anker `settlement` und je Stätte
absolute Feldkoordinaten. Der Anker ist der Bezug für Hof, Weg und Wasserlage;
die Stätten stehen auf eigenen Feldern, nicht als Offsets einer im Browser
gesuchten Lichtung.

Der Kern prüft jede Stätte vor dem Anlegen: innerhalb der Region, keine
Überlappung mit einer anderen Stätte, Footprint nicht auf tiefem Wasser, Berg
oder Klippe. Danach stanzt er den Footprint plus einen Rand als freien Boden und
verbindet den Hof mit dem nächsten Wasser durch einen Weg. So ist jede Stätte
auf begehbarem Land, ohne dass die Darstellung eine zweite Bauregel führt.

Footprints: Lagerzelt 2 × 2, Feld 2 × 2, Schmiede 3 × 3, Werkstatt 4 × 3, alle
anderen 1 × 1.

`preview/lib/state.js` führt kein `LAYOUT` mehr. Die Preview liest die
Kernkoordinaten aus dem Snapshot. Streuung (Bäume, Büsche, Steine, Ried) ist
Zierde und darf keine Baubarkeit erzeugen; sie blockiert höchstens den
dekorativen Fußweg.

## Save und Hash

Der Save trägt seit Version 13 einen Geländeblock (aktuell Version 16):
Kennung, Version, Maße, Anker und 10.240 Felder; der Block ist unverändert. Der Block steht im festen Teil des Saves und damit in der
Prüfsumme. Der Hash läuft über dieselbe kanonische Bytefolge. Ältere Saves
(Version 12 und davor) erhalten beim Laden Version 2 mit dem Standardanker;
ein Save mit Feldversion 1 wird abgewiesen, weil sich die Kartenform geändert hat.

Ein Wechsel der Generatorversion ist ein eigener Beschluss. Er ändert die
Baubarkeit und damit den Hash; alte Belege werden ersetzt, nicht weiterzitiert.
