# Persistenz und Replay

## Schema

Versionierter, plattformneutraler Snapshot in kanonischer Byteordnung plus Command-Log seit dem Snapshot.

Aktuell ist **Save-Version 16**. Sie führt je Person den Arbeitsplatz und das Rezept (Personenrekord 44 Byte seit Version 8), den Wissensblock (126 Byte seit Version 10), die Feldkarte (Version 13, 10.264 Byte), den Wasserblock (Version 15), die Trockenheit je Region im Regionenblock (RGN4, 52 statt 48 Byte je Region) und optionale Blöcke für Geschosse, Bevölkerungsbilanz und Wehr/Frieden. Version 15 (Regionenblock RGN3, 48 Byte je Region; die Trockenheit kommt dort aus dem Seed) und Version 14 (ohne Wasserlevel), Version 13 (ohne physikalische Arbeitskraft), Version 11 (Wehrblock 12 Byte), Version 10 (ohne Wehrblock), Version 9 (Wissen ohne Können), Version 8 (Personenrekord 44, Rezept), Version 7 (40 Byte, mit Arbeitsplatz) und Version 6 (36 Byte, ohne Arbeitsplatz) werden weiter gelesen: der Loader erkennt sie an der Formatversion, liest entsprechend kürzere Rekorde und setzt fehlende Felder auf 0. Eine unbekannte Version und ein unbekannter Arbeitsplatz (Kennung ohne Stätte) gelten als beschädigt; geprüft wird vollständig vor dem Zustandswechsel. Gepinnt sind die alten Formate: `cpp-core/tests/test_work.c` baut einen v6-Stand aus einem v7-Stand, `cpp-core/tests/test_world_save_legacy.c` baut aus einem echten v16-Stand einen v15-Stand ohne Trockenheit (RGN3, Version 15) und prüft, dass er lädt und die Trockenheit aus dem Seed kommt. Das Format ist unabhängig von Host, Implementierungssprache, Lua, Android, Browser und Desktop. Kein rein relationales Lager für den Tick, kein Event-Sourcing jeder Fußbewegung.

Das Format darf keine plattformspezifischen Pfade, Objektserialisierung, native Pointer oder UI-Zustände enthalten. Alle Plattformen müssen dasselbe Format lesen und schreiben.

## Lokale Speicherung

Lokale Spielstände sind die primäre und jederzeit verfügbare Speicherform. Der Core kennt nur den SaveStore-Vertrag.

- Desktop: lokales Datenverzeichnis mit transaktionalem Schreiben; der erste Adapter (D-71).
- Android: app-interner Speicher; transaktionales/temporäres Schreiben, Validierung und Ersatz. Erst mit dem Android-Gate.
- Browser: IndexedDB, nicht nur flüchtiger Arbeitsspeicher oder localStorage. Snapshot und Command-Log werden konsistent gespeichert. Erst mit dem Browser-Gate.

Der Desktop-Adapter ist umgesetzt: `host/save_store.c` schreibt den kanonischen Kern-Save in eine Temp-Datei, spült sie auf den Datenträger und ersetzt erst dann atomar `slot-1.sav` bis `slot-3.sav`. Ein Abbruch vor dem Ersatz lässt den vorherigen Slot unverändert; eine liegengelassene Temp-Datei wird ignoriert, und ein beschädigter Slot wird vom Kern abgewiesen, ohne den laufenden Zustand zu ändern. Das Live-Menü öffnet mit F5, wählt Slot 1–3 und speichert/lädt mit S/L. `--save-check` und `scripts/verify_save_store.py` belegen Roundtrip, zweiten Save ohne Verdopplung, Korruptionsabweisung, Abbruch und Menübild; der Beleg liegt in `docs/09-planning/bilder/save-store-check.json`. Android-Dateispeicher, Browser-IndexedDB und Cloud-Sync bleiben offen. Defold ist Archiv (D-79) und kein Host; ein Defold-Adapter wäre kein Beleg.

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

- Save/Load ohne Commands erhält Hash (Kern und Desktop belegt).
- Desktop-Save laden und fortsetzen erhält Hash (belegt).
- Android-Save im Browser und umgekehrt: Zieltest, erst nach den Plattformgates.
- Save mitten in Zustandswechseln behält offene Vorgänge.
- Zweiter Save verdoppelt keine Person und keine Münze (Desktop belegt).
- beschädigtes Segment wird erkannt (Desktop belegt).
- Abbruch während Schreibens erhält letzten vollständigen Stand (Desktop belegt).
- zwei offline divergierte Geräte überschreiben einander nicht.
- Browser-Storage-Quota und verweigerter Speicherzugriff erzeugen sichtbare Fehler und Export-/Recovery-Weg.
- Cloud-Sync ist ohne Netz nicht nötig.

## Migration

Unbekannte Pflichtfelder sind ein Fehler mit Satz, keine stillen Nullen. Migration läuft auf einer Kopie und ersetzt den Originalstand erst nach erfolgreicher Validierung.
