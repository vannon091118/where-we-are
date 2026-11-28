# Persistenz und Replay

## Schema

Binärer Snapshot, little-endian, Versionsfelder: Schema, Inhalt, Generator, Regel. Dazu ein Command-Log seit dem Snapshot. Kein rein relationales Lager für den Tick, kein Event-Sourcing jeder Fußbewegung.

## Wann

Alle `snapshotEveryTicks` aus dem Kernel, und wenn der Spieler speichert. Drei Snapshots bleiben. Ein Segment des Logs rotiert bei `eventSegmentMaxEvents`.

## Schreiben

Temporäre Datei, Flush, Prüfung, atomarer Ersatz. Segmente tragen Prüfsumme und Sequenz. Laden stoppt bei dem ersten defekten Segment und sagt das.

## Replay

Gespeichert werden Seed, Snapshot, Command-Folge, RNG-Indizes. Die Kamera wird nicht gespeichert, weil sie nichts bewirkt. Ein Replay, das nur mit demselben Blick derselbe Zustand wäre, ist kein Replay.

Der Hash ist im Kern definiert. Der erste abweichende Owner, die erste Id und die erste Event-Id werden gemeldet. Mehr behauptet dieses Dokument nicht, solange kein Lauf existiert.

## Tests, sobald Code da ist

- Speichern und Laden ohne weitere Commands hält den Hash
- Speichern während `IN_TRANSIT`, während `EXPERIMENTING` und während eines Moduswechsels behält die offene Sache
- ein zweiter Save verdoppelt keine Person und keine Münze
- ein beschädigtes Segment wird erkannt

## Migration

Unbekannte Pflichtfelder sind ein Fehler mit Satz, keine stillen Nullen.
