# Tests

Pre-0.1 prüft Dokumente und JSON. Das ist ehrlich wenig und besser als ein erfundener Grüntest.

Sobald Java existiert, in dieser Reihenfolge:

1. Hash zweimal ohne Commands, gleich
2. dieselbe Command-Folge zweimal, gleich, auch wenn dazwischen ein `SelectCohortMember` liegt
3. Kamera-Input, der kein Command ist, ändert den Hash nicht; dafür braucht der Test gar keinen Kamera-Input, weil die API keinen annimmt
4. Zählgleichheit nach Aufklappen und Zurücklegen
5. Axt aus den Startgütern, ohne dass ein Lot negativ wird
6. Pflug-Rezept ohne Erkenntnis `plow` produziert nichts
7. Pflug mit Erkenntnis, ohne Schmiedekunst 40, produziert nichts
8. Pool einer einzelnen Person hat keine Obergrenze; zwei Bauern addieren sich
9. Speichern mitten in `IN_TRANSIT`

Profile aus dem Skalierungsvertrag sind eigene Läufe mit Protokoll: Maschine, Median, p95, Speicher. Ohne Protokoll kein „besteht“.

DOM-Tests gehören nicht dazu. Es gibt kein Dokument-Objekt, das die Welt wäre.
