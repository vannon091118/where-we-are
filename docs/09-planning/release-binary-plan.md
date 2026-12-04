# Auslieferbare Binary: Befund und Plan

**Stand 01.12.2026.** Dieses Dokument ist Prüfung und Plan, keine Umsetzung. Es
beantwortet zwei Fragen: Was fehlt heute, damit eine Build-Version als
installierbare Binary ausgeliefert werden kann — und in welcher Reihenfolge wird
das abgearbeitet. Leser ist der Maintainer; Spieler-Doku entsteht in R10.

## Auftrag und Vorbehalt

Der Dienstkatalog der Gravity Index wurde für die drei Fragen dieses Vorhabens
abgefragt: Code-Signatur für Windows-EXEs, Verteilung eines Download-Builds an
Playtester und (aus V-38) Fehlererfassung. Drei Suchen, drei Kategorie-Blicke —
**keine Empfehlung**. Signatur, Zeitstempel und Binärverteilung sind im Katalog
nicht vertreten; unter Commerce stehen Shopsysteme, nicht Spieldownloads. Es
gibt deshalb hier keinen Anbieter-Vorschlag und keinen Link: R7 ist ein
Build-Ziel, R8 und R9 arbeiten mit Betriebssystem und Werkzeug, nicht mit einem
Dienst.

## Was „lohnt sich" heißt

Eine auslieferbare Version ist erst dann eine, wenn ein Fremder sie
installieren, starten, fünfzehn Minuten spielen, speichern, beenden und
deinstallieren kann — und die Siedlung sich in diesen fünfzehn Minuten sichtbar
verändert. Verpackung ohne diesen Nachweis ist eine Zip-Übung. Deshalb ist ein
Playtest mit einer Person Teil der Abnahme von R8, nicht ein Nice-to-have.

## Befund am Baum (gemessen)

| Punkt | Stand | Beleg |
|---|---|---|
| **Standardstart** | Aufruf ohne Argument öffnet „Where We Are - M3.2" (Auswahl-Sandbox), nicht die Siedlung; die liegt hinter `--world-live` | `host/sim_host.c:90`, `host/world_demo.c:205` |
| Erzeugnis | eine EXE, 2.050.198 Bytes, statisch gegen Raylib | `host/build/where-we-are-host.exe` |
| Laufzeit-Abhängigkeiten | nur System-DLLs (`GDI32`, `KERNEL32`, `SHELL32`, `USER32`, `WINMM`, `msvcrt`); `opengl32` wird zur Laufzeit geladen | `objdump -p`, `strings` auf der EXE |
| Assets | relativ zum **Arbeitsverzeichnis** (`assets/fonts/…`, `build/assets/atlas.bin`) | `host/font.c:19`, `host/world_demo.c:220` |
| Start aus fremdem Verzeichnis | Exit 1 **ohne Spielermeldung**, nur Raylib-INFO auf stderr | Lauf in `host/build/` |
| Spielstände | `saves/slot-N.sav` relativ zum Arbeitsverzeichnis | `host/save_store.c:25` |
| Verzeichnisse beim Start | `main` legt `docs/09-planning/bilder` an, in jedem Modus | `host/sim_host.c:157` |
| Test- und Belegmodi | `--ux-*`, `--m5*`, `--m6-check`, `--playthrough`, `--dump-draw` sind mitkompiliert und schreiben in `docs/` | `host/sim_host.c:46` |
| Version | `VERSION` = `0.0.1`; keine Versionsressource, kein Icon | `VERSION` |
| Lizenzen | keine `LICENSE`/`NOTICE` im Wurzelverzeichnis; Raylib zlib, Pixel Operator CC0 verlangen Beilegung | `docs/07-engine/third-party.md` |
| Save-Schema | v15, keine Kompatibilitätszusage; unbekannte Version gilt als beschädigt | `docs/06-data/persistence-and-replay.md` |
| CI | kein CI im Baum (Konfigurationen am 03.12.2026 entfernt); lokales Gate `scripts/ci_lokal.sh` mit Preflight, Vektor, Goldwerten, Patch-Suiten und Red-Team; Merge nur lokal ueber `scripts/abnahme_merge.sh` | `scripts/ci_lokal.sh`, `docs/08-validation/ci-gates.md` |
| Gates | **Preflight PASS** und **UX-Suite 13 Reisen, 0 Fehler** am 01.12.2026 gemessen; ein Lauf danach meldet wieder Render-Belegdrift | `artifacts/preflight-report.md`, `build/ux-playtest/report.json` |

Drei Folgen, hart formuliert: Ein Doppelklick startet heute das falsche
Programm, ein Start aus `Program Files` scheitert an Assets und Speicherständen,
und eine unsignierte, unbekannte EXE läuft in die SmartScreen-Warnung. Jedes
davon ist Ausschlusskriterium für „installierbar", keines ist Feinschliff.

## Pakete

Jede Zeile ist Anforderung und Paket zugleich; das Ziel ist bindend, die Abnahme
prüfbar (AGENTS.md Regel 9).

| Paket | Ziel | Owner | Abhängig von | Abnahme |
|---|---|---|---|---|
| **R0** | Beide Gates grün | Kernel | — | am 01.12.2026 belegt (PASS, 13 Reisen/0 Fehler), danach erneut Drift durch parallele Arbeit |
| **R1** | Doppelklick startet die Siedlung | Presentation | — | Start ohne Argument zeigt Siedlung und HUD; `--m32` zeigt weiter die Sandbox |
| **R2** | EXE-Verzeichnis als Wurzel für Assets und Fonts | Presentation | R1 | Start aus `%TEMP%\wwe` lädt Atlas und Font; fehlendes Asset nennt den Pfad auf stderr und im Fenster |
| **R3** | SaveStore schreibt nach `%LOCALAPPDATA%\WhereWeAre\saves` | Persistence | R2 | Speichern und Laden im frischen Benutzerprofil; keine Schreibversuche im Installationsverzeichnis |
| **R4** | Release-Build ohne Testmodi und ohne `docs/` | Presentation | R2 | Release-EXE legt kein `docs/` an; `--ux-flow` meldet „unbekannter Modus"; Debug-Build unverändert |
| **R5** | Version aus `VERSION` in `.rc` und `--version` | Presentation | R4 | Dateieigenschaften zeigen `0.0.1`; `--version` gibt dieselbe Zeile |
| **R6** | `LICENSE` (eigener Code, V-41) und `NOTICE` | Kernel | — | Beide Dateien liegen vor; Preflight prüft sie; Installer zeigt sie |
| **R7** | `make dist` erzeugt ein Staging-Verzeichnis | Kernel | R2, R4, R5, R6 | Verzeichnis enthält EXE, Assets, Fonts, Lizenzen, Version; Hash im Bericht |
| **R8** | Installer (Inno Setup) plus portables ZIP | Kernel | R7 | Installation nach `Program Files`, Start, Speichern, Deinstallation; ZIP läuft ohne Installation; Playtest mit einer Person protokolliert |
| **R9** | Signatur oder dokumentierter Verzicht | Kernel | R8 | `signtool verify /pa` grün oder Verzicht mit Restrisiko im Release-Text |
| **R10** | Spieler-Doku nach Diátaxis | Kernel | R3, R5, R8 | Doku nennt Tasten aus `host/ux_keys.c` und den Save-Pfad aus R3 |
| **R11** | Reproduzierbarer Release-Beleg | Kernel | R7 | Bericht nennt Commit, Toolchain-Pin, Raylib-SHA und Dateihashes |
| **R12** | Kanal für das Paket (V-40) | Kernel | R8 | Release mit Version und angehängten Dateien existiert; Release-Text nennt Kanal, Hashes, Downloadgröße |
| **R13** | Spielstand-Politik (V-42) | Persistence | R3 | Save aus neuerer Version wird abgewiesen, Datei byte-gleich; Meldung nennt Version und Pfad |
| **R14** | Kein Netzwerk, keine Telemetrie | Kernel | R4 | Lauf mit getrenntem Netzwerk vollständig spielbar; keine ausgehende Verbindung im Mitschnitt |

Reihenfolge: **R1** und **R6** zuerst (beide ohne Vorbedingung), dann **R2**,
**R3**, **R4**, **R5**, **R7**, **R8**, **R9**, **R12**, zuletzt **R10**,
**R11**, **R13** und **R14**. R6 vor R7, weil ohne Lizenz nichts verteilt
werden darf; R13 vor dem ersten Release, weil ein Save-Format ohne Politik beim
ersten Downgrade „Slot beschädigt" meldet.

## Entscheidungen

- **V-39** Signatur der Windows-Binary: Zertifikat kaufen oder Verzicht
  dokumentieren.
- **V-40** Auslieferungsform und Kanal: Installer plus portables ZIP, Ablage als
  GitHub-Release.
- **V-41** Lizenz des eigenen Codes: welche Lizenz, und ob Quellen offen bleiben.
- **V-42** Spielstand einer neueren Version: abweisen, nie überschreiben.

Alle vier stehen in [open-decisions](open-decisions.md) und blockieren nur die
Pakete, die sie brauchen.

## Nicht Teil von 0.1

Auto-Updater, Telemetrie, Cloud-Spielstände, MSIX/Microsoft Store, ARM64,
Lokalisierung, Mehrbenutzer-Installation. Jedes davon wäre ein eigenes Paket mit
eigenem Beleg.

## Grenzen dieses Plans

- Gemessen wurde auf dieser Maschine; Windows 10, fremde GPUs und hohe
  DPI-Skalierung sind ungeprüft.
- Ein Lauf aus `Program Files` wurde nicht versucht, nur aus `host/build/`.
- Der Gate-Stand ist eine Momentaufnahme: Am 01.12.2026 meldete Preflight
  PASS, Minuten später wieder Belegdrift, weil eine parallele Sitzung Host und
  Belege ändert. Vor R7 wird neu gemessen, nicht aus diesem Dokument zitiert.
