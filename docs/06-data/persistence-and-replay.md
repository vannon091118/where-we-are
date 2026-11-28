# Persistenz und Replay

## Schema

Versionierter, plattformneutraler Binärsnapshot in kanonischer Byteordnung, little-endian. Versionsfelder: Schema, Inhalt, Generator, Regel. Dazu ein Command-Log seit dem Snapshot. Kein rein relationales Lager für den Tick, kein Event-Sourcing jeder Fußbewegung.

Das Format darf keine plattformspezifischen Pfade, Java-Objektserialisierung, native Pointer oder UI-Zustände enthalten. Android, Browser und Desktop müssen dasselbe Format lesen und schreiben.

## Lokale Speicherung

Lokale Spielstände sind die primäre und jederzeit verfügbare Speicherform. Der Core kennt nur `SaveStore`.

- Android: app-interner Speicher. Schreiben in temporäre Datei, Flush/Prüfung und atomarer Ersatz, soweit das Dateisystem dies unterstützt.
- Desktop: lokales Benutzer-/Anwendungsdatenverzeichnis mit demselben Transaktionsablauf.
- Browser: IndexedDB, nicht nur flüchtiger Arbeitsspeicher oder ein einfacher localStorage-Eintrag. Snapshot und Command-Log werden konsistent in einer Transaktion gespeichert.

Ein Speichervorgang muss bei Prozessabbruch entweder den vorherigen gültigen Stand oder den neuen vollständigen Stand hinterlassen, niemals einen halb geschriebenen Spielstand.

## Wann

Alle `snapshotEveryTicks` aus dem Kernel und wenn der Spieler speichert. Drei Snapshots bleiben. Ein Segment des Logs rotiert bei `eventSegmentMaxEvents`.

## Hybrid-Synchronisierung

Cloud-Synchronisierung ist optional. Das Spiel muss vollständig lokal spielbar und speicherbar sein. Kein Konto und keine Netzwerkverbindung sind Voraussetzung für Neues Leben, Spielen, Speichern oder Laden.

Die Cloud ist zunächst Transport und Sicherung, nicht Autorität über die Simulation:
- Synchronisiert werden versionierte Snapshots und zugehörige Command-Log-Segmente samt Prüfsummen und Welt-/Save-ID.
- Upload und Download sind wiederholbar und idempotent.
- Eine unveränderte Save-Kopie kann auf ein anderes Gerät übertragen werden.
- Wenn zwei Geräte denselben Spielstand unabhängig weiterentwickeln, entstehen zwei Zweige. Sie werden nicht still zusammengeführt. Der Spieler wählt einen Zweig oder erstellt eine Kopie.
- Automatische Zusammenführung divergierender Simulationen ist ausgeschlossen, bis ein eigener, getesteter Konfliktvertrag existiert.
- Offline-Änderungen bleiben lokal in einer Warteschlange und werden später übertragen.
- Cloud-Ausfall oder abgelaufene Anmeldung darf lokale Saves nicht sperren oder löschen.

## Schreiben

Plattformadapter schreiben zunächst in einen temporären/Transaktionsbereich, prüfen Länge und Prüfsumme und veröffentlichen erst danach den neuen gültigen Stand. Segmente tragen Prüfsumme und Sequenz. Laden stoppt beim ersten defekten Segment und meldet den letzten wiederherstellbaren Stand.

## Replay

Gespeichert werden Seed, Snapshot, Command-Folge, RNG-Indizes. Die Kamera wird nicht gespeichert, weil sie nichts bewirkt. Ein Replay, das nur mit demselben Blick derselbe Zustand wäre, ist kein Replay.

Der Hash ist im Kern definiert. Der erste abweichende Owner, die erste Id und die erste Event-Id werden gemeldet.

## Tests

- Speichern und Laden ohne weitere Commands hält den Hash.
- Save auf Android laden im Browser und umgekehrt hält den Hash.
- Save auf Desktop laden auf Android und umgekehrt hält den Hash.
- Speichern während `IN_TRANSIT`, `EXPERIMENTING` und eines Moduswechsels behält die offene Sache.
- Ein zweiter Save verdoppelt keine Person und keine Münze.
- Ein beschädigtes Segment wird erkannt.
- Abbruch während eines Schreibvorgangs erhält den letzten vollständigen Stand.
- Zwei offline divergierte Geräte überschreiben einander nicht; beide Zweige bleiben erkennbar.
- Cloud-Synchronisierung ist ohne Netz nicht erforderlich, um lokal weiterzuspielen.
- Browser-Storage-Quota und verweigerter Speicherzugriff erzeugen eine sichtbare Fehlermeldung und keinen stillen Datenverlust.

## Migration

Unbekannte Pflichtfelder sind ein Fehler mit Satz, keine stillen Nullen. Migrationen laufen auf einer Kopie und ersetzen den Originalstand erst nach erfolgreicher Validierung.
