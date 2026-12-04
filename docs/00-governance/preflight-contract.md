# Preflight-Vertrag

## Einstieg

Kanonisch ist `python3 scripts/preflight.py`. `scripts/preflight.ps1` ist ein
optionaler Wrapper für Windows: er sucht `python3`, dann `python`, dann `py`,
und startet dasselbe Skript. Er ist keine Vorschrift und enthält keine eigene
Prüfung. Die Prüfteile sind getrennt: `scripts/preflight_files.py` sammelt
Dateien und Pfade, `scripts/preflight_syntax.py` prüft Syntax und lokale Links,
`scripts/preflight_build.py` führt Build, SSOT und C-Tests aus;
`scripts/preflight.py` orchestriert sie.

Fehlt der Interpreter, ist das Ergebnis BLOCK. Eine nicht lesbare Datei ist
BLOCK. Ein leerer Fehlerfänger, der die Datei für sauber erklärt, ist verboten.

## Vor dem Commit

Der `pre-commit`-Hook führt zuerst den Checkpoint und danach Preflight aus; ein
Commit ohne PASS ist nicht möglich. Der Hook ist nur wirksam, wenn
`core.hooksPath` auf `.agents_factory/hooks` steht. Preflight prüft das selbst
und blockt, wenn der Wert fehlt oder abweicht; `make hooks` setzt ihn (fuehrt `run.mjs --init` aus) und legt `COMMIT.OK` leer an. Ein frischer Klon ist ohne diesen Schritt absichtlich BLOCK.

Der `commit-msg`-Hook prüft Autor und Committer gegen
`VANNON091118 <vannon091118@users.noreply.github.com>`, verlangt einen
nichtleeren Changelog und lehnt `Co-Authored-By`, `Generated with`, fremde
Identitäten und das Roboter-Emoji ab; von Git erzeugte Merge- und
Revert-Nachrichten sind von der Body-Pflicht ausgenommen, nicht von der
Identitätsprüfung. Preflight prüft dieselbe Identität in der Git-Konfiguration,
damit ein fehlender Hook nicht still durchrutscht.

## Patch-Protokoll

Aenderungen kommen als `*.wpatch.json` und werden vor dem Anwenden geprueft:
`make patch-check` (Schema, Basis, Hashes, Impact, Sprachvalidatoren),
`make patch-check-vm` (zusaetzlich native Referenz) und
`make patch-check-native` (Sandkasten-Apply, C11-Build, Kerntests, Parity,
Golden). `make patch-apply` wendet nur bei PASS an, rollt bei Fehlern zurueck
und setzt den Stempel aus `scripts/preflight_run_evidence.py`.

`make gate` prueft zuerst das Buendel; Format, Reihenfolge und Grenzen:
[patch-protocol](patch-protocol.md#buendel-und-erwartungsliste). Die Buendelpruefung ist kein Teil
des Preflights: Preflight blockt fremde Dateien, das Buendel rechnet
Basis+Patch nach. Das Buendelergebnis steht nur in der Gate-Ausgabe (eine
Zeile mit Praefix `BUNDLE:`); der Preflight-Bericht unter `artifacts/` nennt
es nicht.

Ein fehlender Compiler ist `NATIVE_REQUIRED` und niemals ein C-Build-PASS.
`MIRROR_PASS` belegt nur die Uebereinstimmung mit der gespeicherten nativen
Referenz. `make gate` bleibt das vollstaendige lokale Gate. Format, Status und
Grenzen stehen in [patch-protocol](patch-protocol.md).

## Stufen

Preflight prüft zusätzlich zu Dateien, Syntax, Kanon und Hotzone:

| Stufe | Modul | Blockt bei |
|---|---|---|
| Hooks und Identität | `preflight_hooks` | fehlendem `core.hooksPath`, fehlenden Hookdateien, fremder Git-Identität |
| Werkbank | `preflight_werkbank` | unlesbarem JSON, `node --check`-Fehler, Rolle ohne Jobvorlage oder Jobvorlage ohne Rolle |
| Audit | `audit_pruefen` | Auditbericht unter `audit/` ohne die zehn Kategorien, ohne Note 0.00-10.00, mit falschem Mittel, ohne Abgleich mit dem letzten Audit oder ohne ausfuehrliche Auftraege (was, wo, wie, Beleg) |
| Verlauf | `preflight_verlauf` | fertiger lokaler Kompression oder Distill-Report ohne Zeile in `docs/00-governance/agent-verlauf.md`; Dokumentkopf oder Tabellenzeile weicht vom Artefakt ab; laufender Lauf mit Ergebnis |
| Stil | `style_check.run` | verbotenem Begriff, Dublette über beide Quellen, undokumentiertem Platzhalter |
| Pipeline | `preflight_pipeline` | fallender `Last run`-ID, Aenderung bei offenem Checkpoint, ID aelter als der lokale Archivstand |
| Beleg je Arbeitsstand | `preflight_run_evidence`, `preflight_commit_chain` | fehlendem oder veraltetem `config/run-evidence.json`, falschem `stand`, `factory` ohne abgeschlossenen Lauf, Ersatz ohne Grund, Werkzeug-Ergebnis oder Agenten |
| Belege | `preflight_evidence` | Verifier ohne Inventareintrag, geänderter Quelle ohne Pflichtbeleg |
| Owner | `preflight_owners` | Hotzone-Owner, der nicht im Systeminventar steht |
| Doc-IDs im Diff | `preflight_docids` | neuer Regelzitat-Kommentar ohne registrierte ID |

Der Beleg bindet den Stand, nicht den Tag: gestagte Pfade zählen mit ihrem
Index-Inhalt, sonst der Arbeitsbaum. Auf sauberem Baum prüft Preflight jeden
Commit seit dem ersten Stand-Beleg gegen dessen eigenen Diff, Seitenzweige
eingeschlossen; Commits, die auf `main` liegen, bleiben außen vor.
`git commit --no-verify` umgeht die Hooks, nicht diese Prüfung: der nächste
Preflight-Lauf oder `make gate` meldet den fehlenden oder falschen
Commit-Beleg, auch nach einem `--no-ff`-Merge. Bewusste Grenze: Historie vor
dem ersten Stand-Beleg wird nicht nachträglich geprüft. In einem
Shallow-Klon hat der oberste Commit keinen erreichbaren Elternteil; dort
prüft die Stufe seine Pflichtfelder, nicht den Hash, weil sein Diff nicht
rekonstruierbar ist.

Jede Stufe hat einen deterministischen Selbsttest und läuft ohne Netz. Fehlt
für eine Stufe die Umgebung (kein Git, kein Node), ist das eine benannte
Blockade oder ein benannter Hinweis — nie ein stilles Überspringen.

## Build-Toolchain

`scripts/preflight_build.py` baut nur mit einer nachgewiesenen Toolchain. Die Erkennung laeuft in fester Reihenfolge: `AGENT_BUILD_TOOLCHAIN` (Verzeichnis mit `make` oder Pfad zur Binary), dann `<repo>/tools/w64devkit/bin`, dann `PATH`. Der Bericht nennt Quelle, aufgeloesten Pfad und die erste Zeile von `make --version`.

Ein gesetzter, aber ungueltiger `AGENT_BUILD_TOOLCHAIN` faellt nicht still auf eine andere Toolchain zurueck: der Lauf blockt und nennt den gesetzten Pfad. PASS gibt es nur mit echtem Build (Exit 0), gelaufenem Testbinary und `0 failed`. Fehlt `make`, ist das Ergebnis BLOCK; die Meldung nennt alle durchsuchten Orte. Ein uebersprungener Build ist kein gruener Build. Ein vorhandenes, aber nicht lauffaehiges `make` blockt vor dem Build. Auch `scripts/golden.py` baut `host_headless` nur ueber diese Erkennung; fehlt die Toolchain, blockt der Golden-Gate, statt mit `WinError 2` abzustuerzen.

## Git

Ohne `.git` läuft die Prüfung im Bootstrap über das Dateisystem und meldet WARN für das fehlende Repository. Sie bricht nicht ab. Gelöschte Pfade aus `git status` bleiben in der Liste, auch wenn die Datei weg ist.

## Ausgeschlossene lokale Ablagen

`legacy/` ist ein lokales Archiv eines früheren Stands. Es steht wie `.git`, `build`, `tools` und `artifacts` nicht im Scan, gehört aber seit 01.12.2026 zum Repository. Die Ausnahme verkleinert die Hotzone nicht: der Scan prüft weiter den ganzen versionierten Baum.

Seit 01.12.2026 stehen auch `.venv/` und `rag_input/` außerhalb des Scans: eine lokale Python-Umgebung und RAG-Prompteingaben, beide keine Projektinhalte und über `.gitignore` vom Commit ausgeschlossen. Ohne die zwei Ausnahmen kompiliert Preflight 14.028 Fremd-Python-Dateien aus `.venv/`; der Lauf ist dann kein Gate, sondern eine Wartezeit.

## Marker

Gesucht wird mit Wortgrenze, Großschreibung egal. `Spitzhacke` ist kein Treffer. `TODOs` ist kein Treffer. Ein allein stehendes Markerwort ist einer.

Die Ausnahmeliste gilt nur für Dateien, die das Verfahren selbst beschreiben. Pfade werden vor dem Vergleich auf `/` normalisiert, genau ein Trenner, nicht zwei.

## Heiße Zone

Die harte Obergrenze steht als `hard_cap` in `config/loc-limits.json`: **500 nichtleere Zeilen je Datei**, unabhängig von der Kategorie, und ist aktiv. Sie blockiert auch dann, wenn eine Datei über `hard_cap` liegt und schrumpft. Darunter wird für jede Datei genau eine Kategorie gemessen. Die Primärmetrik ist **Code-Zeilen**; **Kommentarzeilen** werden separat gezählt. Leerzeilen zählen nicht. Markdown wird nach nichtleeren Zeilen gemessen, weil es keine Kommentare hat.

Die Kategorie-Grenzen werden aus der eingefrorenen Messung in `config/loc-limits.json` gelesen. `scripts/loc_limits.py` schreibt sie: `hart` ist der gemessene Maximalwert, bei Kategorien mit `cap` der kleinere Wert aus Messung und Cap; `hot` ist `ceil(min + (max - min) * warning_ratio)`; Kommentare rechnen analog mit `comment_warning_ratio` und `comment_cap`. Fassade (`cap` 120, `comment_cap` 20) und Zustandsmaschine (`cap` 50, `comment_cap` 10) sind absolute Caps, auch nach einer Kalibrierung. Die Datei enthält zusätzlich `files` mit den eingefrorenen Messwerten (`code`, `comments`, `nonblank`) je Pfad. Preflight vergleicht jede Datei gegen diesen Stand; nur ein Pfad ohne Eintrag gilt als neu. Für leere Kategorien gelten die Fallback-Werte aus `config/preflight.json`. Eine normale Codeänderung verschiebt keine Grenze; nur ein bewusster Kalibrierlauf ändert sie, und der Diff wird geprüft. `hard_cap` ist Teil dieser Datei; `config/preflight.json` definiert keine globale Obergrenze mehr. `loc_limits` prüft die Konfiguration vor der Kalibrierung über `preflight_config.validate_config` und übernimmt `hard_cap` aus der bestehenden Grenzdatei; nur beim ersten Anlegen setzt es 500.

`enforce_limits` muss `true` sein. Über `hart` blockiert Preflight. Eine Datei in der Hotzone darf nicht wachsen; eine neue Datei darf nicht in der Hotzone starten. Schrumpfen ist nur strikt unter dem eingefrorenen Wert erlaubt; Gleichstand gilt nicht als Schrumpfen. Eine unveränderte Hotzone-Datei wird als Hinweis genannt, nicht als Warnung; sie blockiert den Lauf nicht. Ist die Grenzdatei fehlend, leer oder in Kategorien/Messwerten ungültig, blockiert Preflight einmal und überspringt die Dateivergleiche; daraus entstehen keine Folgeblockaden „neue Datei“.

| Kategorie | Owner | Metrik | Fallback | Kommentar-Fallback |
|---|---|---|---:|---:|
| Kern | Kernel | Code | 400 | 80 |
| Host | Presentation | Code | 450 | 40 |
| Tests | Kernel | Code | 420 | 60 |
| Skripte | Kernel | Code | 450 | 60 |
| Fassade | Kernel | Code | 120 | 20 |
| Zustandsmaschine | Kernel | Code | 50 | 10 |
| Doku | Kernel | Zeilen | 500 | 0 |

Die Fallbacks gelten nur für Kategorien ohne Baseline-Dateien. Maßgeblich sind `config/loc-limits.json` und die Kategorie-Definitionen in `config/preflight.json`; die Tabelle ist die lesbare Fassung. `preview/` gehört als Darstellungs-Tooling zur Kategorie Host. Die Zeile Fassade ist der eigene LOC-Cap; ihr Vertrag steht in [system-contracts.md](../04-architecture/system-contracts.md#fassade). Die Zeile Zustandsmaschine gilt nur für Definitions- und Tabellenpfade; der gemeinsame Runner läuft unter Kern.

Der Scanner ist sprachbewusst: C/C++/Java lesen `//` und `/* */` samt Strings und Zeichenliteralen; Python nutzt `tokenize`, Docstrings zählen als Code; PowerShell liest `#` und `<# #>`; Lua liest `--` und `--[[ ]]`; Markdown zählt nichtleere Zeilen. Eine Hotzone-Datei ohne Kategorie ist BLOCK. Eine neue Endung ohne Scanner ist BLOCK.

Eine Ausnahme steht in `hot_zone.exceptions` und braucht `path`, `owner`, `reason` und `expires` (`YYYY-MM-DD`), dazu mindestens `limit` oder `comment_limit`. Eine abgelaufene Ausnahme ist BLOCK. Eine Ausnahme für eine Datei, die keine Hotzone-Datei ist, ist BLOCK. Beispiel:

```json
{
  "path": "simcore/src/world_load.c",
  "owner": "World",
  "reason": "Ladepfad wird im naechsten Paket geteilt.",
  "expires": "2027-03-31",
  "limit": 420
}
```

Schrumpfen ist innerhalb der berechneten Grenzen gegenüber der eingefrorenen Dateibaseline in `config/loc-limits.json` nur strikt unter dem eingefrorenen Wert erlaubt; Gleichstand gilt nicht als Schrumpfen. Das gilt auch für eine Ausnahme-Grenze und ohne Git; die Baseline, nicht der Git-Status, entscheidet über echtes Schrumpfen. Über `hard_cap` blockiert auch Schrumpfen. Die Baseline macht die Prüfung unabhängig von Git; ohne Repository bleibt nur die Änderungsliste ein Bootstrap-Hinweis. Ein neuer Dateipfad ohne Baseline startet nicht in der Hotzone; er muss unter `hot` bleiben. Ein aktives Budget unter seinen Grenzen ist kein Warnfall.

## Baseline

`python scripts/loc_limits.py` schreibt `config/loc-limits.json` aus der aktuellen Messung, einschließlich der Dateibaseline unter `files`. `python scripts/loc_baseline.py` schreibt `artifacts/loc-baseline.md`: je Kategorie Dateien, Primärzeilen, Kommentarzeilen, Kommentaranteil, Minimum, Maximum, harte Grenze und Hotzone; je Datei Code, Kommentar, Nichtleer, Anteil, harte Grenze, Hotzone und Abweichung. Fehlt `files`, ist es leer oder enthält es unvollständige Messwerte, blockiert Preflight; eine leere Baseline ist kein gültiger Zustand. Der Lauf blockiert bei unlesbaren Dateien, fehlender Kategorie, fehlender Grenzdatei und Überschreitung einer harten Grenze oder von `hard_cap`. `preflight.py` und `loc_baseline.py` lesen `hard_cap` aus dieser Datei; der alte `loc_threshold` in `config/preflight.json` existiert nicht mehr. Die Kalibrierung verändert die Grenzen nur, wenn sie ausdrücklich gestartet wird. `loc_limits` und `loc_baseline` nutzen denselben Datei-Scanner `collect_hotzone_files` und dieselbe Config-Prüfung `preflight_config.load_validated_config`; `preflight_budget.check_budget` liefert nur Blockaden und Hinweise, keine separate Warnliste.

## Was der Bericht nicht tun darf

Er liegt unter `artifacts/` und dieses Verzeichnis ist vom Scan ausgeschlossen. Der Bericht trennt gescannte und ausgeschlossene Änderungen: `## Git-Änderungen` nennt den Scan, `## Ausgeschlossene Änderungen` nennt versionierte Änderungen in ausgenommenen Ablagen wie `.agents_factory/`. Die Überschriften des Berichts enthalten die Markerwörter nicht. Der zweite Lauf auf einem sonst sauberen Baum bleibt frei von Treffern, die der erste Lauf selbst erzeugt hat.

## Doc-Pfade

Doku und Kommentare dürfen `host/`-Dateien nur nennen, wenn sie im Baum
existieren. Geprüft werden Markdown-Dateien sowie Kommentarzeilen in C, C++,
Headern, Python, JavaScript, Lua und PowerShell. `docs/changelog/` ist vom
Vergleich ausgenommen, weil es vergangene Stände festhält. Eine Zeile mit dem
Wort `historisch` beschreibt einen früheren Stand, eine Zeile mit `geplant`
eine ausdrücklich geplante Datei; beide blockieren nicht. Ein genannter Pfad
ohne Datei ist BLOCK.

## Kanon

Zusätzlich, jedes Mal, über den ganzen Baum:

- JSON lässt sich lesen
- Markdown-Links auf Dateien existieren
- jede Markdown-Datei unter `docs/` kommt im Index vor
- die Phasenreihenfolge als Satz kommt genau einmal vor
- Rezepte, Entdeckungen, Startzustand und die Beispielzeichnung passen zum Schema
- Entscheidungsstatus gehören zum Vokabular
- genannte `host/`-Dateien existieren in Doku und Kommentaren; Changelog, `historisch` und `geplant` sind ausgenommen
- Doc-ID-Registry: IDs, Pfade, Anker und Owner existieren; Code-Referenzen zeigen auf registrierte IDs
- die verbotenen Restwörter der alten Fassung kommen nicht vor
- SSOT-Konstanten: `scripts/verify_ssot.py` prüft eine Uhr, den Tages-Normalizer, den Zeitspiegel im Save und die Tagesration aus einem Lager

## Ergebnis

- PASS: nichts Harte, keine Warnung, alle Stufen gelaufen
- WARN_OPEN blockt (auch Bootstrap ohne Git); eine Freigabe in `config/accepted-warnings.json` mit Owner, Grund und Ablaufdatum macht daraus WARN_ACCEPTED, nach Ablauf blockt sie wieder
- BLOCK: defektes JSON, toter Link, Marker, Konfliktmarker am Zeilenanfang (`<<<<<<<`), Scratch-Datei, harte Kategorie-Grenze überschritten, Hotzone-Wachstum, neue Datei in der Hotzone, Ausnahme abgelaufen, keine Kategorie, Scannerfehler, fehlende, leere oder kaputte Dateibaseline, `hard_cap` überschritten, Kanonbruch, SSOT-Verstoß, unlesbare Datei
- BLOCK zusätzlich: fehlender oder falscher `core.hooksPath`, fehlende Hookdatei, fremde Git-Identität, kaputtes Werkbank-JSON, `node --check`-Fehler, Stilverstoß, fallende `Last run`-ID, Verifier ohne Inventar, fehlender Pflichtbeleg, unbekannter Owner, Regelzitat ohne Doc-ID, fehlender Verlaufseintrag, abgebrochener Gate-Unterprozess

Konfliktmarker werden als sieben öffnende Winkel am Zeilenanfang erkannt. Diese Vertragsdatei enthält die Zeichenfolge nicht.

Preflight führt keinen Commit aus. Steht `never_auto_commit` auf falsch, ist schon das ein BLOCK: die Konfiguration darf die Regel nicht aushebeln.
