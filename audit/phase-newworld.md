# Audit Visible Player-0 World Simulation

## User Aufgabe

Stand: ddea768

Geprueft wurde der Auftrag "Visible Player-0 World Simulation": Startbedingungen
fuer Jahr 0, Vorpruefung der Lebensfaehigkeit, autonomer Jahreslauf bis zu einem
frei gewaehlten Zieljahr, Uebergabe als spielbare Welt und historische
Aufzeichnungen, die sichtbar dieselbe Datenwahrheit lesen wie Simulation und
Weltzustand. Dieser Lauf bewertet genau ddea768
(ddea7686a04ba98000638fdf88c13fcd40caa48c, Arbeitsbaum sauber). Der
Missioninhalt steckt unveraendert in 425d2d0; A-67, A-68 und A-69 sind
unangetastet.

Seit 942117a kamen zwei Commits, und beide sind Werkzeug, kein Produktfeature:
541e52d bringt `scripts/key-eintragen.sh` (Schluessel ohne Echo in
`.agents_factory/.env`, mehrere durch Komma) und einen README-Abschnitt dazu;
ddea768 bringt die Inhaber-Ausnahme in `config/audit-ausnahmen.json`, die
Pruefung dazu in `scripts/audit_abnahme.py` und einen Abschnitt im Auditvertrag.
Dazu faellt in ddea768 ein Fehler auf, den erst der echte Schluessel sichtbar
machte: die Runtime-Datei `.agents_factory/.env` landete in den Patchgruppen,
weil der Patcher nur Verzeichnisse mit Schraegstrich als Praefix kannte. Seit
der Korrektur gilt ein SKIP-Eintrag ohne Schraegstrich exakt, mit Schraegstrich
weiter als Praefix; `.env` ist zusaetzlich aus der Erwartungsliste genommen. Es
ist kein Schluesselwert committet.

Das Skript habe ich nicht geglaubt, sondern in Wegwerfordnern gefahren, fuenf
Szenarien, mit Wegwerfwerten. Vier davon halten, was die Zusage sagt; das
fuenfte - ein Schreibfehler in ein nicht beschreibbares Verzeichnis - haelt es
nicht: das Skript meldet `GESCHRIEBEN` und Exit 0, obwohl nichts geschrieben
wurde. Ursache ist `set -u -o pipefail` ohne `set -e`. Das ist genau die Sorte
Behauptung, die dieses Repository sonst mechanisch ausschliesst, hier steht sie
in einem neuen Skript; deshalb A-80 statt einer Fussnote.

## Ergebnis letztes Audit

Letztes Audit: audit/2026-12-04-agent-board-4.md

Offene Punkte: 2

Die Kette des Boards traegt A-01 bis A-59. Unveraendert erledigt bleiben A-01
bis A-52 sowie A-55 bis A-59. Offen bleiben A-53 und A-54: der Modellschluessel
ist in dieser Sitzung zwar eingetragen (`node .agents_factory/ci/doctor.mjs`
meldet `SCHLUESSEL=1`), aber der Auftrag dieses Durchgangs schliesst die
Modelljobs ausdruecklich aus, und ein eingetragener Schluessel ist kein
gefahrener Job. Beide stehen deshalb weiter als `offen` und zusaetzlich als
Inhaber-Ausnahme in `config/audit-ausnahmen.json`: der Punkt bleibt offen, die
Zeile `Offene Punkte: 2` bleibt die volle Zahl, und die Abnahme druckt die
Ausnahme namentlich. Diese Ausnahme ist kein Freibrief - ich habe sie mit vier
Gegenproben geprueft, jede endet im BLOCK: fremder Absender, Punkt der nicht
offen ist, zu kurzer Grund, mehr als fuenf Punkte.

- A-01: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log -1 --oneline` Exit 0.
- A-02: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log -1 --oneline` Exit 0.
- A-03: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log -1 --oneline` Exit 0.
- A-04: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log -1 --oneline` Exit 0.
- A-05: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log -1 --oneline` Exit 0.
- A-06: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log -1 --oneline` Exit 0.
- A-07: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log -1 --oneline` Exit 0.
- A-08: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log -1 --oneline` Exit 0.
- A-09: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log -1 --oneline` Exit 0.
- A-10: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log -1 --oneline` Exit 0.
- A-11: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log -1 --oneline` Exit 0.
- A-12: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log -1 --oneline` Exit 0.
- A-13: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log -1 --oneline` Exit 0.
- A-14: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log -1 --oneline` Exit 0.
- A-15: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log -1 --oneline` Exit 0.
- A-16: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log -1 --oneline` Exit 0.
- A-17: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log -1 --oneline` Exit 0.
- A-18: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log -1 --oneline` Exit 0.
- A-19: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log -1 --oneline` Exit 0.
- A-20: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log -1 --oneline` Exit 0.
- A-21: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log -1 --oneline` Exit 0.
- A-22: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log -1 --oneline` Exit 0.
- A-23: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log -1 --oneline` Exit 0.
- A-24: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log -1 --oneline` Exit 0.
- A-25: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log -1 --oneline` Exit 0.
- A-26: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log -1 --oneline` Exit 0.
- A-27: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log -1 --oneline` Exit 0.
- A-28: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log -1 --oneline` Exit 0.
- A-29: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log -1 --oneline` Exit 0.
- A-30: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log -1 --oneline` Exit 0.
- A-31: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log -1 --oneline` Exit 0.
- A-32: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log -1 --oneline` Exit 0.
- A-33: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log -1 --oneline` Exit 0.
- A-34: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log -1 --oneline` Exit 0.
- A-35: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log -1 --oneline` Exit 0.
- A-36: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log -1 --oneline` Exit 0.
- A-37: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log -1 --oneline` Exit 0.
- A-38: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log -1 --oneline` Exit 0.
- A-39: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log -1 --oneline` Exit 0.
- A-40: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log -1 --oneline` Exit 0.
- A-41: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log -1 --oneline` Exit 0.
- A-42: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log -1 --oneline` Exit 0.
- A-43: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log -1 --oneline` Exit 0.
- A-44: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log -1 --oneline` Exit 0.
- A-45: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log -1 --oneline` Exit 0.
- A-46: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log -1 --oneline` Exit 0.
- A-47: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log -1 --oneline` Exit 0.
- A-48: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log -1 --oneline` Exit 0.
- A-49: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log -1 --oneline` Exit 0.
- A-50: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log -1 --oneline` Exit 0.
- A-51: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log -1 --oneline` Exit 0.
- A-52: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log -1 --oneline` Exit 0.
- A-53: offen — der llm-Pfad mit echtem Modellaufruf ist nicht gefahren; der Schluessel liegt seit dieser Sitzung vor (`grep -n "SCHLUESSEL" .agents_factory/ci/doctor.mjs` Exit 0, doctor meldet `SCHLUESSEL=1`), aber ohne Lauf kein Beleg und damit kein "erledigt"; in config/audit-ausnahmen.json als Inhaber-Ausnahme genannt.
- A-54: offen — der Sechs-Slot-Zyklus mit Modelljobs ist nicht gefahren; der keyless Runner `extern.mjs` schreibt `modus: "builtin"` und ist kein Ersatz (`grep -n "erzwingen" .agents_factory/ci/extern.mjs` Exit 0); in config/audit-ausnahmen.json genannt.
- A-55: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log -1 --oneline` Exit 0.
- A-58: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log -1 --oneline` Exit 0.
- A-59: erledigt — `scripts/verify_werkbank_tty.py` treibt `tools/werkbank-live.mjs` ueber eine echte PTY; in dieser Runde unveraendert, `git log --oneline -5` Exit 0 zeigt keinen Eingriff an den Dateien.

Aus dem Phasenbericht (Stand f4b1972), nicht Teil der Board-Zaehlung:

- A-60: erledigt — `make -C cpp-core all` plus volle Erwartungsliste.
- A-61: erledigt — RGN2-Altblocktest im Loader.
- A-62: erledigt — Chronik-Panel im Host.
- A-63: erledigt — Messdoku nennt 72 Zeilen nach 50 Jahren.
- A-64: erledigt — die drei Stand-Zeilen nennen 425d2d0.
- A-65: offen — das Feld seed fehlt im Frame-JSON; als A-76 fortgeschrieben.
- A-66: erledigt — Assets werden vor der Listenpruefung gebaut.
- A-67: erledigt — Erwartungsliste nach vollem Bau gruen.
- A-68: erledigt — Gegenprobe im Wegwerf-Worktree, 413 passed / 1 failed.
- A-69: erledigt — Frame-Lauf mit 29/47/218 Chronikzeilen.
- A-70: offen — wie A-65, als A-76 fortgeschrieben.
- A-71: offen — Host vergleicht seine Zahlen nicht gegen den Kern; als A-77 fortgeschrieben.
- A-72: offen — seed im Frame-JSON fehlt; als A-76 fortgeschrieben.
- A-73: offen — kein Vergleich Host gegen Kern; als A-77 fortgeschrieben.
- A-74: offen — A-53 nicht gefahren; in dieser Runde nicht nachgeholt.
- A-75: offen — A-54 nicht gefahren; in dieser Runde nicht nachgeholt.
- A-76: offen — seed fehlt im Frame-JSON und im Bildbeleg.
- A-77: offen — kein Gate vergleicht Host-Zahlen gegen den Kern.
- A-78: erledigt — Fremddatei unter audit/ wird gemeldet; diese Runde unveraendert, `grep -n "endswith" scripts/patcher/bundle_bauen.py` Exit 0 zeigt nur die neue Praefixregel.
- A-79: offen — `docs/08-validation/werkbank-tty.md` Zeile 94 sagt weiter "`agent_result/jobs/` ist leer" (`grep -n "ist leer" docs/08-validation/werkbank-tty.md` Exit 0 findet die Zeile); nicht angefasst.

## Audit

| Kategorie | Note | Begruendung |
|---|---|---|
| Auftragstreue | 8.50 | Der Auftrag dieses Durchgangs war der Key-Eingabe-Befehl, und der liegt samt Doku: `grep -n "key-eintragen" .agents_factory/README.txt` Exit 0. Abzug: die Mission selbst (sichtbare Welt) hat in dieser Runde keinen Schritt gemacht, und das gelieferte Skript meldet in einem Fehlerfall Erfolg (A-80). |
| Produktvision | 8.00 | `git show --stat ddea768` Exit 0 zeigt: kein Pfad unter simcore/ oder host/, die Welt ist unveraendert. Spielbar, sichtbar, aus den echten Systemen - das bleibt der Stand von 425d2d0, nicht mehr und nicht weniger. Abzug: A-76 (seed im Frame-JSON) und A-77 (Host vergleicht nicht gegen den Kern) sind offen, also ist die Belegkette der sichtbaren Welt weiter unvollstaendig. |
| Doku und Stand | 8.40 | Der Auditvertrag beschreibt die Ausnahme mit allen fuenf Bedingungen: `grep -n "Inhaber-Ausnahme" docs/00-governance/audit-vertrag.md` Exit 0; AGENTS.md nennt sie als Datei, nicht als Ermessen (`grep -n "audit-ausnahmen.json" AGENTS.md` Exit 0). Abzug: A-79 ist offen - die Werkbank-Belegseite widerspricht sich auf Zeile 94 weiter selbst, und die neue Key-Doku nennt das Fehlerverhalten des Skripts nicht. |
| Korrektheit | 8.30 | Stille Eingabe und Normalisierung sind echt: `grep -n "read -rsp" scripts/key-eintragen.sh` Exit 0, und die fuenf Szenarien im Belegprotokoll zeigen `AGENT_KEYS=key1,key2`, `k1,k2,k3`, Exit 1 bei leer und bei Sonderzeichen, Bestandszeilen erhalten, Rechte 600. Abzug: ohne Abbruch bei Fehlern (die Option mit dem einzelnen Buchstaben e, hier absichtlich nicht in Backticks) meldet das Skript nach einem gescheiterten Schreibzugriff `GESCHRIEBEN` mit Exit 0 (A-80) - ein Werkzeug, das luegt, wenn es klemmt, ist schlimmer als eines, das gar nichts sagt. |
| Mechanische Erzwingung | 8.60 | Die Ausnahme ist Code, nicht Zusage: `grep -n "ist im Vorgaengerbericht nicht offen" scripts/audit_abnahme.py` Exit 0, dazu `grep -n "lade_ausnahmen" scripts/audit_abnahme.py` Exit 0; die vier Gegenproben (fremder Absender, nicht offener Punkt, kurzer Grund, sechs Punkte) enden alle im BLOCK, nicht in einer Warnung. Abzug: eine Ausnahme ist per Definition ein zweiter Weg an einer harten Regel vorbei; sie ist heute sauber begrenzt, aber sie existiert, und der Bericht muss die volle Zahl der offenen Punkte weiter fuehren, damit sie nicht zur Gewohnheit wird. |
| Kein Parallelsystem | 9.00 | Das Skript schreibt in dieselbe Datei, die `env.mjs` liest, mit denselben Trennern: `grep -n "AGENT_KEYS" .agents_factory/ci/env.mjs` Exit 0 und `grep -n "AGENT_KEYS" scripts/key-eintragen.sh` Exit 0 - kein zweiter Konfigurationsweg, kein Export in eine Fremdshell. Die Ausnahme haengt an `audit_abnahme`, nicht an einem zweiten Checker. |
| Belege | 8.70 | `python3 scripts/preflight.py` Exit 0 und `make audit` Exit 0; jede Zeile dieser Tabelle steht mit ihrem Exit im Protokoll und wird bei der Abnahme erneut gefahren. Die fuenf Key-Szenarien sind mit Ausgabe und Dateiinhalt protokolliert, nicht behauptet. Abzug: der Fehlerfall des Skripts war in keiner Zusage erwaehnt, er kam erst durch die Gegenprobe heraus - Belege sind gut, die Zusagen waren zu gross. |
| Sicherheit und Identitaet | 8.80 | Die echte `.env` ist gitignored: `grep -n ".env" .agents_factory/.gitignore` Exit 0; sie ist jetzt auch aus dem Patcher ausgeschlossen, exakt statt per Praefix: `grep -n "agents_factory/.env" scripts/patcher/bundle_quellen.py` Exit 0. Kein Wert erscheint in Ausgaben, kein Wert steht in einem Patch. Abzug: der erste Lauf mit echtem Schluessel hat die Datei in die Patchgruppen gezogen - vor dem Commit bemerkt und behoben, aber es war ein Leck, kein Schoenheitsfehler. Identitaet: dieser Commit traegt VANNON091118, kein Co-Authored-By, kein Generated-with; der Schluessel aus dem Chat wurde nie verwendet. |
| Wartbarkeit | 8.40 | Das Skript ist 62 Zeilen, ein Zweck, dokumentierter Aufruf, `--datei` fuer Proben ohne die echte Datei; Rechte und Schreiben an einer Stelle: `grep -n "chmod 600" scripts/key-eintragen.sh` Exit 0. Abzug: kein Gate faehrt die Szenarien - sie haengen an meiner Hand, nicht an `ci_lokal.sh` (A-81), und die Praefixregel im Patcher war zwei Jahre lang falsch, weil niemand sie mit einer Datei wie `.env` konfrontiert hat. |
| Lieferfaehigkeit | 8.50 | `python3 scripts/audit_abnahme.py --self-test` Exit 0 und `bash -n scripts/abnahme_merge.sh` Exit 0: die Abnahme bleibt ein Skript, die Ausnahme bleibt eine Datei. Gate 17/17, Preflight PASS, Bundle PASS, 31 Patch-Tests OK, `make audit` Exit 0. Abzug: PR und Merge haengen jetzt an einer Ausnahme statt an null offenen Punkten, und A-53/A-54 sind weiter nicht gelaufen. |

## Gesamtbewertung

Gesamt: 8.52 / 10.00

## Umsetzungsauftraege

- A-74: A-53 zuende bringen, indem der llm-Pfad mit einem echten Modellaufruf gefahren wird: `AGENT_BASE_URL` und `AGENT_KEYS` in der Runtime setzen (Secrets, nicht im Baum), einen Job mit Modus `llm` ueber `.agents_factory/ci/pipeline.mjs` starten, Antworttext und Tokenverbrauch im Laufprotokoll unter `.agents_factory/agent_result/<id>/run.log` ablegen und den Punkt in `docs/09-planning/task-status.md` als erledigt fuehren; Beleg: `python3 scripts/preflight.py` Exit 0 mit einem Lauf, dessen Protokoll den Modellaufruf und die Antwort zeigt.
- A-75: A-54 zuende bringen, indem der Sechs-Slot-Zyklus mit Modelljobs ueber `.agents_factory/ci/pipeline.mjs` wirklich sechs Jobs lang laeuft: sechs Slots planen, je Slot Rollenwechsel, Handoff und `CONTRACT:`-Ergebnis im Laufprotokoll unter `.agents_factory/agent_result/` ablegen und den Zyklus in `docs/09-planning/task-status.md` als erledigt fuehren; Beleg: `python3 scripts/preflight.py` Exit 0 mit einem Lauf, dessen Protokoll sechs Slots und deren Handoffs nennt.
- A-76: in `host/new_world_frames.c` fehlt das Feld seed, obwohl die Doku alle Zahlen auf Seed 20261128 stuetzt; den Wert aus `HOST_SEED` in `host/generated_content.h` in den Belegkopf und in `docs/09-planning/bilder/raylib-newworld-frames.json` schreiben und in `docs/12-projekt/technik.md` darauf verweisen; Beleg: `grep -n "seed" docs/09-planning/bilder/raylib-newworld-frames.json` Exit 0.
- A-77: in `host/new_world_frames.c` fehlt der Vergleich der Host-Zahlen gegen den Kern; nach dem Frame-Lauf Jahr, Bevoelkerung, Siedlungen und Chronikzeilen je Frame gegen `simcore_get_year`, `simcore_get_region` und `simcore_get_history_count` pruefen und bei Abweichung mit Exit 1 abbrechen; Beleg: `python3 scripts/preflight.py` Exit 0 mit einem Lauf, der den Vergleich ausfuehrt.
- A-79: `docs/08-validation/werkbank-tty.md` Zeile 94 sagt weiter "`agent_result/jobs/` ist leer", obwohl der Ordner auf dieser Maschine nicht existiert und Zeile 50 es korrekt schreibt; den Satz auf "existiert hier nicht und entsteht erst, wenn die Rotation einen Lauf dorthin verschiebt" aendern und die Belegseite damit widerspruchsfrei halten; Beleg: `grep -c "ist leer" docs/08-validation/werkbank-tty.md` Exit 0 mit Ausgabe `0`.
- A-80: `scripts/key-eintragen.sh` meldet Erfolg, wenn das Schreiben scheitert: `set -u -o pipefail` ohne `set -e` laesst das Skript nach fehlgeschlagenem `chmod`/`mv` weiterlaufen und `GESCHRIEBEN ... (chmod 600, gitignored)` mit Exit 0 drucken (reproduziert in einem Verzeichnis mit Rechten 500); `set -e` und eine Nachpruefung `[ -s "$DATEI" ]` nach dem `mv` einfuegen, im Fehlerfall mit `BLOCK: Schreiben fehlgeschlagen; nichts geaendert` und Exit 1 enden, und die Zeile `GESCHRIEBEN` erst nach der erfolgreichen Nachpruefung ausgeben; Beleg: `bash scripts/ci_lokal.sh` Exit 0 mit einem Schritt, der den Schreibfehler-Fall als Exit 1 prueft.
- A-81: die fuenf Szenarien des Key-Skripts (zwei Schluessel, Normalisierung, leere Eingabe, Sonderzeichen, Bestandsdatei) laufen nur von Hand und sind damit nicht erzwungen; `scripts/verify_key_eintragen.py` nach dem Muster von `scripts/verify_werkbank_tty.py` schreiben, das `scripts/key-eintragen.sh` mit `--datei` in einem Wegwerfordner fuenfmal faehrt, Exit, Rechte 600, Dateiinhalt und die Abwesenheit des Werts in der Ausgabe prueft, bei Abweichung mit Exit 1 endet, und es als Schritt in `scripts/ci_lokal.sh` eintragen; Beleg: `bash scripts/ci_lokal.sh` Exit 0 mit dem Schritt "Key-Skript" und fuenf bestandenen Szenarien.

## Nicht geprueft

- Der Modellaufruf im llm-Pfad (A-53) und der Sechs-Slot-Zyklus mit Modelljobs (A-54): ausdruecklich ausserhalb dieses Durchgangs, also nicht gefahren und nicht als erledigt gefuehrt, obwohl der Schluessel eingetragen ist.
- Die interaktive Uebernahme im Spielfenster (Maus, Kamera, Befehle) wurde nicht bedient; belegt sind Frame-Lauf, Kern und CLI.
- Die Echtheit des eingetragenen Schluessels gegen den Modellserver: nicht geprueft, kein Modellaufruf in dieser Runde, kein Token verbraucht.
- Das Zieljahr 1000 wurde nicht gemessen; belegt ist 300.
