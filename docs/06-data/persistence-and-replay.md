# Persistenz und Replay

## Schema

Versionierter, plattformneutraler Snapshot in kanonischer Byteordnung plus Command-Log seit dem Snapshot.

Aktuell ist **Save-Version 8**. Sie führt je Person den Arbeitsplatz und das Rezept (Personenrekord 44 statt 40 Byte). Version 7 (40 Byte, mit Arbeitsplatz) und Version 6 (36 Byte, ohne Arbeitsplatz) werden weiter gelesen: der Loader erkennt sie an der Formatversion, liest entsprechend kürzere Personenrekorde und setzt die fehlenden Felder auf 0. Eine unbekannte Version und ein unbekannter Arbeitsplatz (Kennung ohne Stätte) gelten als beschädigt; geprüft wird vollständig vor dem Zustandswechsel. Gepinnt ist das alte Format in `cpp-core/tests/test_work.c`, das einen v6-Stand aus einem v7-Stand baut und lädt. Das Format ist unabhängig von Engine, Implementierungssprache, Lua, Android, Browser und Desktop. Kein rein relationales Lager für den Tick, kein Event-Sourcing jeder Fußbewegung.

Das Format darf keine plattformspezifischen Pfade, Objektserialisierung, native Pointer oder UI-Zustände enthalten. Alle Plattformen müssen dasselbe Format lesen und schreiben.

## Lokale Speicherung

Lokale Spielstände sind die primäre und jederzeit verfügbare Speicherform. Der Core kennt nur den SaveStore-Vertrag.

- Android: app-interner Speicher; transaktionales/temporäres Schreiben, Validierung und Ersatz.
- Desktop: lokales Datenverzeichnis mit demselben Transaktionsablauf.
- Browser: IndexedDB, nicht nur flüchtiger Arbeitsspeicher oder localStorage. Snapshot und Command-Log werden konsistent gespeichert.

Die atomare Schreibgarantie und Defold-Adapter sind noch nicht implementiert und müssen praktisch getestet werden. Ein Speichervorgang muss bei Abbruch den vorherigen gültigen Stand oder den neuen vollständigen Stand hinterlassen, niemals einen halb geschriebenen Save.

## Cloud-Synchronisierung

Cloud ist optionaler Transport und Backup, keine Autorität über die Simulation:
- Synchronisiert werden versionierte Snapshots und Command-Log-Segmente mit Prüfsummen, Save-ID und Revision.
- Upload/Download ist wiederholbar und idempotent.
- Eine unveränderte Save-Kopie kann auf ein anderes Gerät übertragen werden.
- Zwei unabhängig weiterentwickelte Kopien erzeugen Zweige. Sie werden nicht still zusammengeführt.
- Offline-Änderungen bleiben lokal; Cloud-Ausfall oder Anmeldung dürfen lokale Saves nicht sperren oder löschen.
- Server prüft Version, Größenlimit, Integrität und Rechte. Er simuliert die Welt nicht.

## Replay

Seed, Snapshot, Command-Folge und RNG-Indizes werden gespeichert. Kamera und UI sind nicht Teil des Zustands. Hash wird kanonisch im Simulationskern definiert. Bei Abweichung werden Owner, erste Id und Event-Id gemeldet.

## Tests

- Save/Load ohne Commands erhält Hash.
- Android-Save laden im Browser und umgekehrt erhält Hash.
- Desktop-Save laden auf Android und umgekehrt.
- Save mitten in Zustandswechseln behält offene Vorgänge.
- Zweiter Save verdoppelt keine Person und keine Münze.
- beschädigtes Segment wird erkannt.
- Abbruch während Schreibens erhält letzten vollständigen Stand.
- zwei offline divergierte Geräte überschreiben einander nicht.
- Browser-Storage-Quota und verweigerter Speicherzugriff erzeugen sichtbare Fehler und Export-/Recovery-Weg.
- Cloud-Sync ist ohne Netz nicht nötig.

## Migration

Unbekannte Pflichtfelder sind ein Fehler mit Satz, keine stillen Nullen. Migration läuft auf einer Kopie und ersetzt den Originalstand erst nach erfolgreicher Validierung.
