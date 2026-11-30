# Persistenz und Replay

## Schema

Versionierter, plattformneutraler Snapshot in kanonischer Byteordnung plus Command-Log seit dem Snapshot.

Aktuell ist **Save-Version 15**. Sie führt je Person den Arbeitsplatz und das Rezept (Personenrekord 44 Byte seit Version 8), den Wissensblock (126 Byte seit Version 10), die Feldkarte (Version 13, 10.264 Byte), den Wasserblock (Version 15) und optionale Blöcke für Geschosse, Bevölkerungsbilanz und Wehr/Frieden. Version 14 (ohne Wasserlevel), Version 13 (ohne physikalische Arbeitskraft), Version 11 (Wehrblock 12 Byte), Version 10 (ohne Wehrblock), Version 9 (Wissen ohne Können), Version 8 (Personenrekord 44, Rezept), Version 7 (40 Byte, mit Arbeitsplatz) und Version 6 (36 Byte, ohne Arbeitsplatz) werden weiter gelesen: der Loader erkennt sie an der Formatversion, liest entsprechend kürzere Rekorde und setzt fehlende Felder auf 0. Eine unbekannte Version und ein unbekannter Arbeitsplatz (Kennung ohne Stätte) gelten als beschädigt; geprüft wird vollständig vor dem Zustandswechsel. Gepinnt ist das alte Format in `cpp-core/tests/test_work.c`, das einen v6-Stand aus einem v7-Stand baut und lädt. Das Format ist unabhängig von Host, Implementierungssprache, Lua, Android, Browser und Desktop. Kein rein relationales Lager für den Tick, kein Event-Sourcing jeder Fußbewegung.

Das Format darf keine plattformspezifischen Pfade, Objektserialisierung, native Pointer oder UI-Zustände enthalten. Alle Plattformen müssen dasselbe Format lesen und schreiben.

## Lokale Speicherung

Lokale Spielstände sind die primäre und jederzeit verfügbare Speicherform. Der Core kennt nur den SaveStore-Vertrag.

- Desktop: lokales Datenverzeichnis mit transaktionalem Schreiben; der erste Adapter (D-71).
- Android: app-interner Speicher; transaktionales/temporäres Schreiben, Validierung und Ersatz. Erst mit dem Android-Gate.
- Browser: IndexedDB, nicht nur flüchtiger Arbeitsspeicher oder localStorage. Snapshot und Command-Log werden konsistent gespeichert. Erst mit dem Browser-Gate.

Die atomare Schreibgarantie ist noch nicht implementiert und muss praktisch getestet werden. Ein Speichervorgang muss bei Abbruch den vorherigen gültigen Stand oder den neuen vollständigen Stand hinterlassen, niemals einen halb geschriebenen Save. Defold ist Archiv (D-79) und kein Host; ein Defold-Adapter wäre kein Beleg.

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
- Desktop-Save laden und fortsetzen erhält Hash.
- Android-Save im Browser und umgekehrt: Zieltest, erst nach den Plattformgates.
- Save mitten in Zustandswechseln behält offene Vorgänge.
- Zweiter Save verdoppelt keine Person und keine Münze.
- beschädigtes Segment wird erkannt.
- Abbruch während Schreibens erhält letzten vollständigen Stand.
- zwei offline divergierte Geräte überschreiben einander nicht.
- Browser-Storage-Quota und verweigerter Speicherzugriff erzeugen sichtbare Fehler und Export-/Recovery-Weg.
- Cloud-Sync ist ohne Netz nicht nötig.

## Migration

Unbekannte Pflichtfelder sind ein Fehler mit Satz, keine stillen Nullen. Migration läuft auf einer Kopie und ersetzt den Originalstand erst nach erfolgreicher Validierung.
