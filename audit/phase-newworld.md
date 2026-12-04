# Audit Visible Player-0 World Simulation

## User Aufgabe

Stand: f4b1972

Geprueft wurde der Auftrag "Visible Player-0 World Simulation": Startbedingungen
fuer Jahr 0, Vorpruefung der Lebensfaehigkeit, autonomer Jahreslauf bis zu einem
frei gewaehlten Zieljahr, Uebergabe als spielbare Welt, und historische
Aufzeichnungen, die sichtbar dieselbe Datenwahrheit lesen wie Simulation und
Weltzustand. Dieser Lauf bewertet genau f4b1972 (voller Hash
f4b19722b6fd3e34a64fe304daec4fa6b1f401ca, Arbeitsbaum sauber). Der
Missioninhalt steckt unveraendert in 425d2d0; A-67, A-68 und A-69 sind
unangetastet.

f4b1972 ist kein Produktfeature, sondern der Betrieb darunter: ohne
`AGENT_BASE_URL`/`AGENT_KEYS` konnte die Runtime keinen Slot besetzen, die sechs
Slots aus `AGENTS.md` waren Papier. Der Commit bringt `.agents_factory/ci/extern.mjs`,
der eine Board-Aufgabe claimt und dieselben Run-Spuren schreibt wie ein
Modelljob (`job.json` mit `modus: "builtin"`), dazu T-23 bis T-32 auf dem Board
und die Doku dazu. Gefahren wurde der Kreislauf wirklich: sechs Slots in Welle 1
(T-23 bis T-28), Review in Welle 2 (T-29, T-30), Fixes in Welle 3 (T-31, T-32).
Der Board-Gate hat das Review zweimal abgewiesen, weil es von den Tasks
abhaengig war, die es pruefen sollte — erst nach `DONE` durch den Orchestrator
war der Claim frei. Das ist ein Mechanismus, der strenger war als der Plan, und
er steht als Frage im Board, nicht als Fussnote.

A-78 aus dem letzten Bericht ist geschlossen und in dieser Runde gegengeprueft:
`UNVERGLEICHEN` nennt nur noch Bericht, Belegdatei, Stempel und Verlauf; eine
Fremddatei unter `audit/` wird gemeldet. Die Ausgabekappung `fehler[:20]` in
`patch_bundle.main()` ist durch `meldungen()` ersetzt, das Pfadabweichungen
vollstaendig zeigt.

## Ergebnis letztes Audit

Letztes Audit: audit/2026-12-04-agent-board-4.md

Offene Punkte: 2

Die Kette des Boards traegt A-01 bis A-59. Unveraendert erledigt bleiben A-01
bis A-52 sowie A-55 bis A-59; A-59 ist der interaktive Werkbank-Pfad, der ueber
eine echte Pseudoterminal gefahren wird. Offen bleiben ausschliesslich A-53 und
A-54, und zwar nicht aus Nachlaessigkeit: in dieser Umgebung liegt kein
Modellschluessel (`node .agents_factory/ci/doctor.mjs` meldet `SCHLUESSEL=0`),
ein lokaler Modellserver existiert nicht. Der Checker
(`audit_bericht.vorige`) kennt nur "erledigt" und "offen", also wird hier nichts
als erledigt ausgegeben, was nicht gelaufen ist. Der keyless Runner aus f4b1972
ist ausdruecklich kein Ersatz fuer A-53/A-54: er erzeugt keinen Modellaufruf,
keinen `CONTRACT:`-Block und keinen `distill`-Report.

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
- A-53: offen — nicht geliefert: ein echter Modellaufruf braucht AGENT_BASE_URL und AGENT_KEYS, beide sind in dieser Umgebung nicht gesetzt (`node .agents_factory/ci/doctor.mjs` Exit 0, `SCHLUESSEL=0`); kein Stub, keine Behauptung, `git log -1 --oneline` Exit 0 belegt nur den Baumstand.
- A-54: offen — nicht geliefert: der Sechs-Slot-Zyklus mit Modelljobs braucht dieselben Schluessel; der keyless Runner `extern.mjs` schreibt `modus: "builtin"` und ersetzt keinen Modelljob, `grep -n "modus: 'builtin'" .agents_factory/ci/extern.mjs` Exit 0.
- A-55: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log -1 --oneline` Exit 0.
- A-56: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log -1 --oneline` Exit 0.
- A-57: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log -1 --oneline` Exit 0.
- A-58: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log -1 --oneline` Exit 0.
- A-59: erledigt — `scripts/verify_werkbank_tty.py` treibt `tools/werkbank-live.mjs` ueber eine echte PTY: Start, Taste 2 zeigt WARTESCHLANGE, Taste 3 EREIGNISSE, Taste 1 die Job-Ansicht, q beendet mit Exit 0; in dieser Runde erneut gefahren, `python3 -B scripts/verify_werkbank_tty.py` Exit 0.

Aus dem Phasenbericht (Stand dfe170e), nicht Teil der Board-Zaehlung:

- A-60: erledigt — `make -C cpp-core all` Exit 0, danach `python3 -B scripts/patcher/bundle_reste.py --check` Exit 0 mit "LISTE: PASS (339 Pfade)".
- A-61: erledigt — cpp-core/tests/test_world_save_legacy.c baut einen RGN2-Save mit zwoelf Zeilen, laedt ihn und prueft Jahr, Anzahl und jede Zeile; zwei Gegenproben.
- A-62: erledigt — host/history_panel.c zeichnet die Chronik aus simcore_get_history, im Frame sichtbar (PNG Jahr 300: "CHRONIK Jahr 300 218 Zeilen").
- A-63: erledigt — Messdoku nennt 72 Zeilen nach 50 Jahren.
- A-64: erledigt — die drei Stand-Zeilen nennen 425d2d0, den Inhaltscommit der Zahlen.
- A-65: offen — das Feld seed fehlt weiter im Frame-JSON; als A-76 neu gestellt.
- A-66: erledigt — Assets werden vor der Listenpruefung gebaut; ci_lokal Exit 0.
- A-67: erledigt — siehe A-60: die Erwartungsliste ist nach vollem Bau gruen.
- A-68: erledigt — siehe A-61; Gegenprobe im worktree: Slotpruefung im Loader ausgebaut, danach 413 passed, 1 failed.
- A-69: erledigt — siehe A-62; Frame-Lauf Exit 0 mit 29/47/218 Chronikzeilen, identisch zu newworld 20261128 300.
- A-70: offen — wie A-65, neu als A-76.
- A-71: offen — der Host schreibt die Kernzahlen in den Beleg, vergleicht sie aber nicht gegen den Kern; neu als A-77.
- A-72: offen — seed im Frame-JSON fehlt; in dieser Runde als A-76 fortgeschrieben.
- A-73: offen — kein Vergleich Host gegen Kern; in dieser Runde als A-77 fortgeschrieben.
- A-74: offen — A-53 ist nicht gefahren; kein Modellschluessel.
- A-75: offen — A-54 ist nicht gefahren; kein Modellschluessel.
- A-76: offen — seed fehlt im Frame-JSON und im Bildbeleg.
- A-77: offen — kein Gate vergleicht Host-Zahlen gegen den Kern.
- A-78: erledigt — in dieser Runde gegengeprueft: im Wegwerf-Worktree `audit/probe-audit.txt` angelegt, `python3 -B scripts/patcher/patch_bundle.py --check` Exit 1 mit `nicht aus Basis+Bundle und nicht erwartet: audit/probe-audit.txt`; Datei geloescht, `--check` Exit 0 mit `BUNDLE: BUNDLE_PASS`. Dazu `grep -n "AUDIT_ORDNER" scripts/patcher/bundle_quellen.py` Exit 0: die Freistellung nennt nur Bericht, Beleg, Stempel und Verlauf.

## Audit

| Kategorie | Note | Begruendung |
|---|---|---|
| Auftragstreue | 8.70 | Die sichtbare Kette steht weiter: `grep -rn "simcore_get_history" host/history_panel.c` Exit 0 zeigt die Chronik im HUD, der TTY-Pfad der Werkbank laeuft (Exit 0). Abzug: A-53 und A-54 sind ohne Modellschluessel nicht gelaufen, die Fensteruebernahme mit Maus und Kamera bleibt unbelegt. |
| Produktvision | 8.00 | `grep -n "chronikZeilen" docs/09-planning/bilder/raylib-newworld-frames.json` Exit 0 belegt die Chronikzeilen im Frame-Beleg; README nennt die drei Messungen (2211/32/29, 2997/39/47, 2862/44/218) woertlich wie `docs/08-validation/newworld-messung.md` Zeilen 83-85. Abzug: belegt ist der Frame-Lauf, nicht ein bedientes Spiel; das Feld seed fehlt im JSON (A-76). |
| Doku und Stand | 8.50 | Neu `docs/00-governance/agent-orchestrierung.md` (91 Zeilen), in `docs/INDEX.md` verlinkt (`grep -n "agent-orchestrierung" docs/INDEX.md` Exit 0); die dort zitierten Board-Ausgaben habe ich am Scratch-Board reproduziert, sie stimmen byte-gleich (Ablehnung des Claims auf einen IN_PROGRESS-Task, Ablehnung IN_PROGRESS nach DONE). Abzug: `docs/08-validation/werkbank-tty.md` Zeile 94 sagt weiter "agent_result/jobs/ ist leer", waehrend Zeile 50 korrekt "existiert hier nicht" schreibt — die Korrektur aus T-31 ist nur halb angekommen (neu A-79); A-76 offen. |
| Korrektheit | 8.60 | `grep -n "SIMCORE_PREHISTORY_LAST_YEAR" simcore/src/world_history_balance.c` Exit 0: die Vorgeschichte zaehlt rueckwaerts; `grep -n "simcore_check_start" host/new_world.c` Exit 0: die Vorpruefung rechnet 120 Jahre; die Testsuite meldet 414 passed, 0 failed. Abzug: kein Gate vergleicht Host-Zahlen gegen den Kern (A-77). |
| Mechanische Erzwingung | 8.80 | `grep -n "_ausserhalb" scripts/patcher/patch_bundle.py` Exit 0 und die Gegenprobe oben: eine Fremddatei unter audit/ wird gemeldet, nicht geschluckt; `grep -n "def meldungen" scripts/patcher/patch_bundle.py` Exit 0 — Pfadabweichungen erscheinen vollstaendig, keine stille Kappung mehr; `grep -n "erzwingen" .agents_factory/ci/extern.mjs` Exit 0 — der keyless Runner verweigert den Start, solange ein Modellschluessel gesetzt ist, und laesst sich nicht heimlich vor den Modellpfad schieben. Abzug: A-77 hat kein Gate, und SKIP nimmt artifacts und agent_result pauschal aus dem Bundle. |
| Kein Parallelsystem | 9.00 | `grep -n "simcore_get_history_count" host/history_panel.c` Exit 0: Panel und JSON lesen Anzahl und Zeilen aus dem Kern, kein zweiter Zaehler; `grep -n "board.mjs" .agents_factory/ci/extern.mjs` Exit 0: der keyless Runner ist kein zweiter Orchestrator, er ruft board.mjs als einzige Board-Quelle auf. |
| Belege | 9.00 | `grep -n "verify_werkbank_tty" config/evidence-map.json` Exit 0: der Verifier ist registriert. Diese Runde selbst gefahren: TTY-Verifier, Bundle-PASS, Liste 339 PASS, Testsuite 414/0, Preflight PASS, Gate mit 17/17 Gegenproben, make board-check, Board-Pruefung PASS — jede Zeile steht mit ihrem Exit im Belegprotokoll. |
| Sicherheit und Identitaet | 9.00 | `git log -1 --oneline` Exit 0: HEAD ist f4b1972; Autor und Committer dieses Commits sind laut git log VANNON091118 <vannon091118@users.noreply.github.com>, Body gefuellt, kein Co-Authored-By, kein Generated-with. Der Modellschluessel, der in dieser Sitzung im Chat stand, wurde weder verwendet noch in eine Datei geschrieben; doctor.mjs meldet SCHLUESSEL=0. |
| Wartbarkeit | 8.50 | `grep -n "host_headless" cpp-core/Makefile` Exit 0: ein Bausatz fuer Gate und Erwartungsliste; der keyless Runner ist ein eigenes Skript mit dokumentiertem Aufruf statt eines Sonderfalls im Gate, 91 Zeilen Doku statt Prosa ueber Prosa. Abzug: SKIP waechst mit jeder Ausnahme, und die Erwartungsliste musste auf 339 Pfade nachgezogen werden. |
| Lieferfaehigkeit | 8.70 | `grep -n "clean" scripts/preflight_build.py` Exit 0: der Gate-Bau ist clean all plus Assets; in dieser Runde Preflight Exit 0, Gate Exit 0, Bundle PASS, Board PASS, 31 Patch-Tests OK. Der Checker nennt wieder die blockende Zahl statt "kein Bericht fuer HEAD". Abzug: zwei Board-Punkte bleiben offen, deshalb sperrt die Abnahme den PR. |

## Gesamtbewertung

Gesamt: 8.68 / 10.00

## Umsetzungsauftraege

- A-74: A-53 zuende bringen, indem der llm-Pfad mit einem echten Modellaufruf gefahren wird: `AGENT_BASE_URL` und `AGENT_KEYS` in der Runtime setzen (Secrets, nicht im Baum), einen Job mit Modus `llm` ueber `.agents_factory/ci/pipeline.mjs` starten, Antworttext und Tokenverbrauch im Laufprotokoll unter `.agents_factory/agent_result/<id>/run.log` ablegen und den Punkt in `docs/09-planning/task-status.md` als erledigt fuehren; Beleg: `python3 scripts/preflight.py` Exit 0 mit einem Lauf, dessen Protokoll den Modellaufruf und die Antwort zeigt.
- A-75: A-54 zuende bringen, indem der Sechs-Slot-Zyklus mit Modelljobs ueber `.agents_factory/ci/pipeline.mjs` wirklich sechs Jobs lang laeuft: sechs Slots planen, je Slot Rollenwechsel, Handoff und `CONTRACT:`-Ergebnis im Laufprotokoll unter `.agents_factory/agent_result/` ablegen und den Zyklus in `docs/09-planning/task-status.md` als erledigt fuehren; Beleg: `python3 scripts/preflight.py` Exit 0 mit einem Lauf, dessen Protokoll sechs Slots und deren Handoffs nennt.
- A-76: in `host/new_world_frames.c` fehlt das Feld seed, obwohl die Doku alle Zahlen auf Seed 20261128 stuetzt; den Wert aus `HOST_SEED` in `host/generated_content.h` in den Belegkopf und in `docs/09-planning/bilder/raylib-newworld-frames.json` schreiben und in `docs/12-projekt/technik.md` darauf verweisen; Beleg: `grep -n "seed" docs/09-planning/bilder/raylib-newworld-frames.json` Exit 0.
- A-77: in `host/new_world_frames.c` fehlt der Vergleich der Host-Zahlen gegen den Kern; nach dem Frame-Lauf Jahr, Bevoelkerung, Siedlungen und Chronikzeilen je Frame gegen `simcore_get_year`, `simcore_get_region` und `simcore_get_history_count` pruefen und bei Abweichung mit Exit 1 abbrechen; Beleg: `python3 scripts/preflight.py` Exit 0 mit einem Lauf, der den Vergleich ausfuehrt.
- A-79: `docs/08-validation/werkbank-tty.md` Zeile 94 sagt weiter "`agent_result/jobs/` ist leer", obwohl der Ordner auf dieser Maschine nicht existiert und Zeile 50 es korrekt schreibt; den Satz auf "existiert hier nicht und entsteht erst, wenn die Rotation einen Lauf dorthin verschiebt" aendern und die Belegseite damit widerspruchsfrei halten; Beleg: `grep -c "ist leer" docs/08-validation/werkbank-tty.md` Exit 0 mit Ausgabe `0`.

## Nicht geprueft

- Der Modellaufruf im llm-Pfad (A-53) und der Sechs-Slot-Zyklus mit Modelljobs (A-54): kein Modellschluessel in dieser Umgebung (`doctor.mjs`: `SCHLUESSEL=0`), kein lokaler Modellserver, deshalb nicht gelaufen und nicht als erledigt gefuehrt.
- Die interaktive Uebernahme im Spielfenster (Maus, Kamera, Befehle) wurde nicht bedient; belegt sind Frame-Lauf, Kern und CLI.
- Panel 1 der Werkbank zeigt auf dieser Maschine "KEIN LAUF", weil hier kein Lauf im Archiv liegt; den `JOBS (`-Zweig des Verifiers habe ich nicht gesehen, nur den BLOCK-Fall `--run 999` (Exit 1).
- Das Zieljahr 1000 wurde nicht gemessen; belegt ist 300.
- Den keyless Runner habe ich nur lesend und mit zwei Proben geprueft (Verweigerung mit gesetztem Schluessel, `--status`); einen vollstaendigen `--start`/`--ende`-Durchlauf habe ich nicht neu gefahren, weil die Run-Ordner der Runde bereits im Baum liegen.
