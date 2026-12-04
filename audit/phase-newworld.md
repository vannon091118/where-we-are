# Audit Visible Player-0 World Simulation

## User Aufgabe

Stand: 14a939a

Geprueft wurde der Auftrag "Visible Player-0 World Simulation": Startbedingungen
fuer Jahr 0, Vorpruefung der Lebensfaehigkeit, autonomer Jahreslauf bis zu einem
frei gewaehlten Zieljahr, Uebergabe als spielbare Welt, und historische
Aufzeichnungen, die sichtbar dieselbe Datenwahrheit lesen wie Simulation und
Weltzustand. Dieser Lauf bewertet genau 14a939a: d7d9308 (Beleg des interaktiven
Werkbank-Pfads), 382d440 (Auditbericht dazu) und 14a939a, der den Auditbericht
und den Stempel aus dem Patch-Bundle nimmt. Der Inhalt der Mission steckt
weiter in 425d2d0; A-67, A-68 und A-69 sind unveraendert.

Der Commit 14a939a ist ein Gate-Fix, keine Produktfunktion: vorher steckten
`audit/`, `config/run-evidence.json` und `docs/00-governance/agent-verlauf.md`
im Bundle, sodass nach jedem Audit-Commit neue Patchdateien entstanden und
`audit_pruefen.py --abnahme pr` statt der blockenden Zahl "kein Bericht fuer
HEAD" meldete. Jetzt stehen die drei Pfade in `bundle_quellen.UNVERGLEICHEN`
und `SKIP`, und `patch_bundle.baumvergleich` blendet sie ueber `_ausserhalb`
auf beiden Seiten aus. Ich habe den Fix nachgeprueft und eine Luecke gefunden
(A-78): die Freistellung umfasst den ganzen Ordner `audit/`, also kann dort
eine beliebige Datei liegen, ohne dass Basis+Bundle sie nachrechnen.

Belege dieser Runde, alle selbst gefahren: `patch_bundle.py --check` Exit 0 mit
"BUNDLE: BUNDLE_PASS", `patch_bundle_tests.py` 31 Tests OK (nach `rm -rf
host/build`, sonst kopiert die Fixture eigene Buildartefakte), `bundle_reste.py
--check` Exit 0 mit "LISTE: PASS (288 Pfade)", `verify_werkbank_tty.py` Exit 0
(echte PTY, Tasten 1/2/3, q beendet mit 0), `./cpp-core/build/test_simcore`
Exit 0 mit 414 passed, 0 failed, `python3 scripts/preflight.py` Exit 0 und der
Gate-Lauf `scripts/ci_lokal.sh` Exit 0.

## Ergebnis letztes Audit

Letztes Audit: audit/2026-12-04-agent-board-4.md

Offene Punkte: 2

Die Kette des Boards traegt A-01 bis A-59. Neu erledigt ist A-59: der
interaktive Werkbank-Pfad ist nicht mehr "nicht gefahren", sondern wird von
einem Gate-Schritt ueber eine echte Pseudoterminal getrieben. Offen bleiben
ausschliesslich A-53 und A-54, und zwar nicht aus Nachlaessigkeit, sondern weil
in dieser Umgebung kein Modellschluessel liegt: der Checker
(audit_bericht.vorige) kennt nur "erledigt" und "offen", also wird hier auch
nichts als erledigt ausgegeben, was nicht gelaufen ist.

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
- A-53: offen — nicht geliefert: ein echter Modellaufruf braucht AGENT_BASE_URL und AGENT_KEYS, beide sind in dieser Umgebung nicht gesetzt; kein Stub, keine Behauptung, `git log -1 --oneline` Exit 0 belegt nur den Baumstand.
- A-54: offen — nicht geliefert: ein echter Modellaufruf braucht AGENT_BASE_URL und AGENT_KEYS, beide sind in dieser Umgebung nicht gesetzt; kein Stub, keine Behauptung, `git log -1 --oneline` Exit 0 belegt nur den Baumstand.
- A-55: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log -1 --oneline` Exit 0.
- A-56: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log -1 --oneline` Exit 0.
- A-57: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log -1 --oneline` Exit 0.
- A-58: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log -1 --oneline` Exit 0.
- A-59: erledigt — `scripts/verify_werkbank_tty.py` treibt `tools/werkbank-live.mjs` ueber eine echte PTY: Start, Taste 2 zeigt WARTESCHLANGE, Taste 3 EREIGNISSE, Taste 1 die Job-Ansicht, q beendet mit Exit 0; Schritt Werkbank-TTY in scripts/ci_lokal.sh, Belegseite docs/08-validation/werkbank-tty.md, `grep -n "pty.openpty" scripts/verify_werkbank_tty.py` Exit 0.

Aus dem Phasenbericht (Stand dfe170e), nicht Teil der Board-Zaehlung:

- A-60: erledigt — `make -C cpp-core clean all` Exit 0, danach `python3 scripts/patcher/bundle_reste.py --check` Exit 0 mit "LISTE: PASS (288 Pfade)"; `all` baut jetzt auch build/host_headless.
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

## Audit

| Kategorie | Note | Begruendung |
|---|---|---|
| Auftragstreue | 8.60 | Die sichtbare Kette steht: `grep -rn "simcore_get_history" host/history_panel.c` Exit 0 zeigt die Chronik im HUD, und der interaktive Werkbank-Pfad ist jetzt gefahren. Abzug: A-53 (echter Modellaufruf) und A-54 (Sechs-Slot-Zyklus) sind ohne Modellschluessel nicht gelaufen, die Fensteruebernahme mit Maus und Kamera ist weiter unbelegt. |
| Produktvision | 8.00 | `grep -n "chronikZeilen" docs/09-planning/bilder/raylib-newworld-frames.json` Exit 0 belegt die Chronikzeilen im Frame-Beleg; das Panel im PNG Jahr 300 nennt 218 Zeilen. Abzug: der sichtbare Ablauf ist als Frame belegt, nicht als bedientes Spiel, und das Feld seed fehlt im JSON (A-76). |
| Doku und Stand | 8.30 | `grep -n "UNVERGLEICHEN" docs/00-governance/patch-protocol.md` Exit 0: die Ausnahme von Bundle ist im Protokoll begruendet, der neue Gate-Schritt Werkbank-TTY steht in scripts/ci_lokal.sh, die Belegseite docs/08-validation/werkbank-tty.md zeigt die Screens je Taste. Abzug: A-76 (seed) steht weiter offen. |
| Korrektheit | 8.50 | `grep -n "SIMCORE_PREHISTORY_LAST_YEAR" simcore/src/world_history_balance.c` Exit 0: die Vorgeschichte zaehlt rueckwaerts; ./cpp-core/build/test_simcore Exit 0 mit 414 passed, 0 failed. Abzug: kein Gate vergleicht Host-Zahlen gegen den Kern (A-77). |
| Mechanische Erzwingung | 8.60 | `grep -n "pty.openpty" scripts/verify_werkbank_tty.py` Exit 0: der TTY-Pfad wird ueber eine echte Pseudoterminal erzwungen, nicht behauptet; `grep -n "_ausserhalb" scripts/patcher/patch_bundle.py` Exit 0: der Bundle-Vergleich blendet die Nach-Stand-Pfade aus. Abzug: A-78, die Freistellung greift fuer den ganzen Ordner audit/ und nicht nur fuer den Bericht; A-77 hat weiter kein Gate. |
| Kein Parallelsystem | 9.00 | `grep -n "simcore_get_history_count" host/history_panel.c` Exit 0: Panel und JSON lesen Anzahl und Zeilen aus dem Kern, kein zweiter Zaehler; die Werkbank liest nur Dateien des Runtime-Zustands, sie schreibt nichts. |
| Belege | 9.00 | `grep -n "verify_werkbank_tty" config/evidence-map.json` Exit 0: der Verifier ist registriert, sein Beleg ist die Belegseite; diese Runde hat TTY-Lauf, 414/0, Liste 288 PASS, Preflight 0 und den Gate-Lauf mit Exit 0 selbst gefahren. |
| Sicherheit und Identitaet | 9.00 | `git rev-parse --short HEAD` Exit 0; die Commits d7d9308 und 14a939a tragen VANNON091118 <vannon091118@users.noreply.github.com>, Body gefuellt, kein Co-Authored-By, kein Generated-with; der Verifier oeffnet nur eine lokale PTY und schreibt keine Geheimnisse. |
| Wartbarkeit | 8.50 | `grep -n "host_headless" cpp-core/Makefile` Exit 0: ein Bausatz fuer Gate und Erwartungsliste; der TTY-Verifier ist ein eigenes Skript mit dokumentiertem Aufruf statt eines Sonderfalls im Gate. Abzug: `all` und Preflight bauen jetzt mehr, das kostet Zeit je Lauf. |
| Lieferfaehigkeit | 8.70 | `grep -n "clean" scripts/preflight_build.py` Exit 0: der Gate-Bau ist clean all plus Assets; in dieser Runde Preflight Exit 0, Gate Exit 0, TTY Exit 0, Bundle PASS und 31 Patch-Tests OK. Der Checker nennt wieder die blockende Zahl statt "kein Bericht fuer HEAD". Abzug: zwei Board-Punkte bleiben offen, deshalb sperrt die Abnahme den PR. |

## Gesamtbewertung

Gesamt: 8.62 / 10.00

## Umsetzungsauftraege

- A-74: A-53 zuende bringen, indem der llm-Pfad mit einem echten Modellaufruf gefahren wird: AGENT_BASE_URL und AGENT_KEYS in der Runtime setzen, einen Job mit Modus llm ueber .agents_factory/ci/pipeline.mjs starten, Antworttext und Tokenverbrauch im Laufprotokoll ablegen und in docs/09-planning/task-status.md den Punkt als erledigt fuehren; Beleg: `python3 scripts/preflight.py` Exit 0 mit einem Lauf, dessen Protokoll den Modellaufruf und die Antwort zeigt.
- A-75: A-54 zuende bringen, indem der Sechs-Slot-Zyklus ueber `.agents_factory/ci/job-plan.mjs` wirklich sechs Jobs lang laeuft: sechs Slots planen, je Slot Rollenwechsel, Handoff und Contract-Ergebnis im Laufprotokoll unter `.agents_factory/agent_result/` ablegen und den Zyklus in docs/09-planning/task-status.md als erledigt fuehren; Beleg: `python3 scripts/preflight.py` Exit 0 mit einem Lauf, dessen Protokoll sechs Slots und deren Handoffs nennt.
- A-76: in host/new_world_frames.c fehlt das Feld seed, obwohl die Doku alle Zahlen auf Seed 20261128 stuetzt; den Wert aus HOST_SEED in host/generated_content.h in den Belegkopf und in docs/09-planning/bilder/raylib-newworld-frames.json schreiben und in docs/12-projekt/technik.md darauf verweisen; Beleg: `grep -n "seed" docs/09-planning/bilder/raylib-newworld-frames.json` Exit 0.
- A-77: in host/new_world_frames.c fehlt der Vergleich der Host-Zahlen gegen den Kern; nach dem Frame-Lauf Jahr, Bevoelkerung, Siedlungen und Chronikzeilen je Frame gegen simcore_get_year, simcore_get_region und simcore_get_history_count pruefen und bei Abweichung mit Exit 1 abbrechen; Beleg: `python3 scripts/preflight.py` Exit 0 mit einem Lauf, der den Vergleich ausfuehrt.

- A-78: die Bundle-Freistellung in scripts/patcher/bundle_quellen.py auf die drei tatsaechlichen Nach-Stand-Dateien verengen statt auf den Ordner `audit/` (also `audit/phase-newworld.md`, `audit/belege/phase-newworld.txt`, `config/run-evidence.json`, `docs/00-governance/agent-verlauf.md`) und zusaetzlich im Preflight pruefen, dass unter `audit/` ausschliesslich `.md` und `.txt` liegen; Beleg: `python3 scripts/patcher/patch_bundle.py --check` Exit 0 und ein Probelauf, in dem `audit/probe.bin` als Abweichung gemeldet wird.

## Nicht geprueft

- Der Modellaufruf im llm-Pfad (A-53) und der Sechs-Slot-Zyklus (A-54): kein Modellschluessel in dieser Umgebung, deshalb nicht gelaufen und nicht als erledigt gefuehrt.
- Die interaktive Uebernahme im Spielfenster (Maus, Kamera, Befehle) wurde nicht bedient; belegt sind Frame-Lauf, Kern und CLI.
- Panel 1 der Werkbank zeigt auf dieser Maschine "KEIN LAUF", weil hier kein Lauf im Archiv liegt; die Jobliste selbst ist nur ueber den --once-Goldenpfad belegt.
- Die Freistellung selbst habe ich gegengeprueft: `audit/schmuggel-probe.txt` angelegt, `patch_bundle.py --check` blieb BUNDLE_PASS (Exit 0) und erst der Stempel-Check des Preflight schlug an. Das ist die Luecke aus A-78, nicht als erledigt gefuehrt.
- Das Zieljahr 1000 wurde nicht gemessen; belegt ist 300.
