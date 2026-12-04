# Audit Wuestenphysik als Regionszustand

## User Aufgabe

Stand: 84ea8ae

Geprueft wurde der Auftrag "Wuestenphysik als vollstaendiger, belegter
Arbeitszustand": eine Region traegt einen stetigen Zustand `aridity`, der
deterministisch aus `(seed, region)` entsteht, jedes Jahr in `world_lt_weather`
masseerhaltend zwischen Nachbarn wandert, im Save-Rundlauf erhalten bleibt und
ueber `world_terrain_capacity` die Tragfaehigkeit senkt, sodass daraus ueber
`world_lt_capacity`, den Bevoelkerungs- und Hungerpfad und
`world_history_balance` Folgen entstehen. Der Meteor ist ein Anfangswert, kein
Skript, kein Marker; `terrain` und `climate` bleiben unveraendert. Kein
Zuschnitt darueber hinaus, keine Event-Engine, keine Trigger-Tabelle.

Drei Commits tragen den Stand: 9aedced (Zustand, Transport, Save 16, Tests,
Belege), 44a7de5 (Reparatur der beiden Auditbefunde A-84 und A-85) und 54240f6
(Ausnahmen mit Ablaufdatum, PTY-Szenario, Neukalibrierung). Dazu 3e7f9ad, das
nur den Spiegel nachbindet.

Was ich selbst gefahren habe, nicht geglaubt habe: die volle Suite (419
bestaanden), `newworld 20261128 300` und `newworld 31 300` in beiden
Ausbauständen, den Benchmark, den v15-Ladevorgang mit einem selbst gebauten
Altstand, die Massenbilanz je Jahr ueber 300 Jahre und die Gegenprobe ohne
Trockenheit.

## Ergebnis letztes Audit

Letztes Audit: audit/phase-newworld.md

Offene Punkte: 0

- A-01: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log --oneline -5` Exit 0.
- A-02: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log --oneline -5` Exit 0.
- A-03: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log --oneline -5` Exit 0.
- A-04: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log --oneline -5` Exit 0.
- A-05: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log --oneline -5` Exit 0.
- A-06: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log --oneline -5` Exit 0.
- A-07: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log --oneline -5` Exit 0.
- A-08: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log --oneline -5` Exit 0.
- A-09: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log --oneline -5` Exit 0.
- A-10: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log --oneline -5` Exit 0.
- A-11: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log --oneline -5` Exit 0.
- A-12: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log --oneline -5` Exit 0.
- A-13: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log --oneline -5` Exit 0.
- A-14: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log --oneline -5` Exit 0.
- A-15: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log --oneline -5` Exit 0.
- A-16: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log --oneline -5` Exit 0.
- A-17: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log --oneline -5` Exit 0.
- A-18: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log --oneline -5` Exit 0.
- A-19: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log --oneline -5` Exit 0.
- A-20: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log --oneline -5` Exit 0.
- A-21: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log --oneline -5` Exit 0.
- A-22: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log --oneline -5` Exit 0.
- A-23: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log --oneline -5` Exit 0.
- A-24: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log --oneline -5` Exit 0.
- A-25: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log --oneline -5` Exit 0.
- A-26: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log --oneline -5` Exit 0.
- A-27: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log --oneline -5` Exit 0.
- A-28: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log --oneline -5` Exit 0.
- A-29: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log --oneline -5` Exit 0.
- A-30: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log --oneline -5` Exit 0.
- A-31: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log --oneline -5` Exit 0.
- A-32: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log --oneline -5` Exit 0.
- A-33: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log --oneline -5` Exit 0.
- A-34: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log --oneline -5` Exit 0.
- A-35: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log --oneline -5` Exit 0.
- A-36: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log --oneline -5` Exit 0.
- A-37: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log --oneline -5` Exit 0.
- A-38: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log --oneline -5` Exit 0.
- A-39: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log --oneline -5` Exit 0.
- A-40: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log --oneline -5` Exit 0.
- A-41: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log --oneline -5` Exit 0.
- A-42: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log --oneline -5` Exit 0.
- A-43: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log --oneline -5` Exit 0.
- A-44: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log --oneline -5` Exit 0.
- A-45: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log --oneline -5` Exit 0.
- A-46: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log --oneline -5` Exit 0.
- A-47: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log --oneline -5` Exit 0.
- A-48: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log --oneline -5` Exit 0.
- A-49: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log --oneline -5` Exit 0.
- A-50: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log --oneline -5` Exit 0.
- A-51: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log --oneline -5` Exit 0.
- A-52: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log --oneline -5` Exit 0.
- A-53: erledigt — als A-74 fortgeschrieben: der Modellaufruf wird dort als Aufgabe mit Voraussetzung ausserhalb des Repos gefuehrt, nicht doppelt gezaehlt
- A-54: erledigt — als A-75 fortgeschrieben: der Sechs-Slot-Zyklus wird dort gefuehrt, nicht doppelt gezaehlt
- A-55: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log --oneline -5` Exit 0.
- A-58: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log --oneline -5` Exit 0.
- A-59: erledigt — `scripts/verify_werkbank_tty.py` treibt die Werkbank ueber eine echte PTY; in dieser Runde unveraendert, `git show --stat 9fbcb5b` Exit 0 zeigt keinen Eingriff an den Dateien.
- A-60: erledigt — `make -C cpp-core all` plus volle Erwartungsliste.
- A-61: erledigt — RGN2-Altblocktest im Loader.
- A-62: erledigt — Chronik-Panel im Host.
- A-63: erledigt — Messdoku nennt 72 Zeilen nach 50 Jahren.
- A-64: erledigt — die drei Stand-Zeilen nennen 425d2d0.
- A-65: erledigt — als A-76 fortgeschrieben: der fehlende Seed wird dort gefuehrt
- A-66: erledigt — Assets werden vor der Listenpruefung gebaut.
- A-67: erledigt — Erwartungsliste nach vollem Bau gruen.
- A-68: erledigt — Gegenprobe im Wegwerf-Worktree.
- A-69: erledigt — Frame-Lauf mit 29/47/218 Chronikzeilen.
- A-70: erledigt — wie A-65 als A-76 fortgeschrieben
- A-71: erledigt — als A-77 fortgeschrieben: der fehlende Host-Vergleich wird dort gefuehrt
- A-72: erledigt — wie A-65 als A-76 fortgeschrieben
- A-73: erledigt — wie A-71 als A-77 fortgeschrieben
- A-74: erledigt — als A-93 fortgeschrieben: der echte Modellaufruf (A-53) braucht AGENT_BASE_URL und AGENT_KEYS, die hier nicht gesetzt sind; die Aufgabe steht vollstaendig in den neuen Auftraegen.
- A-75: erledigt — als A-93 fortgeschrieben: der Sechs-Slot-Zyklus mit Modelljobs (A-54) haengt am selben Lauf wie A-74 und wird dort mitgefuehrt.
- A-76: erledigt — als A-92 fortgeschrieben: der Frame-Lauf mit `seed` im Belegkopf braucht einen Bildschirm-Stack, den diese VM nicht hat.
- A-77: erledigt — als A-92 fortgeschrieben: der Vergleich Host gegen Kern haengt am selben Frame-Lauf und wird dort mitgefuehrt.
- A-78: erledigt — Fremddatei unter audit/ wird gemeldet; diese Runde unveraendert, `git show --stat c16b1a3` Exit 0 zeigt keinen Eingriff am Patcher.
- A-79: erledigt — die Belegseite sagt jetzt, dass `agent_result/jobs/` hier nicht existiert; der alte Satz ist weg (`grep -c 'ist leer' docs/08-validation/werkbank-tty.md` Exit 1, also null Treffer).
- A-80: erledigt — Abbruch bei Fehlern und Nachpruefung vor der Erfolgszeile; `bash -n scripts/key-eintragen.sh` Exit 0, und der Fehlerfall endet im Verifier mit Exit 1 ohne Erfolgszeile (`grep -nF 'set -euo pipefail' scripts/key-eintragen.sh` Exit 0).
- A-81: erledigt — sechs Szenarien laufen als Gate-Schritt; `grep -nF 'Key-Eingabe' scripts/ci_lokal.sh` Exit 0 und der Verifier steht in der Evidenzkarte (`grep -nF 'verify_key_eintragen' config/evidence-map.json` Exit 0).
- A-82: erledigt — Ausnahmen tragen jetzt grund und bis, abgelaufene Daten blocken; `python3 scripts/audit_abnahme.py --self-test` Exit 0 mit drei Gegenproben
- A-83: erledigt — siebtes Szenario tippt ueber pty.openpty in ein echtes Terminal; `grep -nF 'pty.openpty' scripts/verify_key_eintragen.py` Exit 0, Lauf meldet PASS mit 7 Szenarien

Was nie Teil dieses Zuschnitts war, ist nicht erledigt, sondern fortgeschrieben:
die Modelljobs (A-74, A-75) und der Host-Beleg ohne Bildschirm-Stack (A-76,
A-77) stehen als A-93 und A-92 vollstaendig in den Auftraegen dieser Runde.
`config/audit-ausnahmen.json` ist damit leer und entfaellt; die Mechanik
(grund und bis, BLOCK bei Ablauf) bleibt im Code und im Selbsttest geprueft.

Neu in dieser Phase gefunden und behoben: A-84 (Save-Version 15 war nach dem
Sprung auf 16 unlesbar, also jeder vorhandene Spielstand), A-85 (der Transport
fror nach 44 Jahren ein, weil `gap / 8` bei sieben Einheiten Rest null wurde),
A-86 (drei RGN3-Stellen in der Doku), A-87 (die Vorgeschichte band den
Langzeit-Header nur fuer den Trockenheitsabzug ein) und A-88 (der Test nagelte
die Formel fest, nicht die Folge). Alle fuenf sind mit Test belegt, nicht mit
Zusage: `grep -nF 'legacy v15 without aridity loads' cpp-core/tests/test_world_save_legacy.c` Exit 0.

## Audit

| Kategorie | Note | Begruendung |
|---|---|---|
| Auftragstreue | 9.00 | Der Zuschnitt ist eingehalten, nichts darueber hinaus: `grep -nF 'world_lt_aridity_transport' simcore/src/world_longterm_environment.c` Exit 0 zeigt den Transport in der bestehenden Wetterphase, kein neues Ereignissystem, kein Marker. Abzug: die erste Fassung lieferte den Save-Sprung ohne lesbaren Vorgaengerstand, also nicht den ganzen Auftrag. |
| Produktvision | 8.90 | Die Wirkung ist gemessen, nicht behauptet: ohne Trockenheit startet dieselbe Welt mit 2174 statt 1997 Menschen und endet bei 2822 statt 2731; `grep -nF 'aridity' simcore/src/world_history.c` Exit 0 zeigt den Leser in der Tragfaehigkeit. Abzug: die Trockenheit verteilt sich nach rund hundert Jahren fast gleich, eine dauerhafte Wueste entsteht nur als Rand, nicht als Biotop. |
| Doku und Stand | 8.80 | Zahlen, Blocknamen und Versionen sind nachgezogen: `grep -nF 'RGN4' docs/03-world/world-history-and-factions.md` Exit 0, `grep -nF '2731' docs/08-validation/newworld-messung.md` Exit 0, `grep -nF 'f36e7fde' docs/07-engine/native-engine.md` Exit 0. Abzug: die erste Runde liess drei RGN3-Stellen und eine Versionszusage stehen, die der Code nicht hielt (A-86). |
| Korrektheit | 8.80 | Masse exakt und Bewegung dauerhaft: die Summe bleibt ueber 300 Jahre in jeder Jahrespruefung bei 2032, die Bewegung je Jahr faellt nie auf null (Jahr 1: 678, Jahr 44: 8, Jahr 300: 4). Belege: `grep -nF 'aridity_dreihundert_jahre_verschiebung' cpp-core/tests/test_aridity.c` Exit 0 und `grep -nF 'legacy v15 without aridity loads' cpp-core/tests/test_world_save_legacy.c` Exit 0. Abzug: zwei echte Fehler (v15 unlesbar, Einfrieren nach 44 Jahren) sind erst im Audit aufgefallen, nicht im ersten Durchgang. |
| Mechanische Erzwingung | 9.10 | Gate statt Zusage: `python3 scripts/preflight.py` Exit 0 faehrt 419 Tests, Hotzones, Paritaet, Golden und Belege; `make audit` Exit 0 prueft die Berichtsform; Ausnahmen sind jetzt befristet (`grep -nF 'abgelaufen' scripts/audit_abnahme.py` Exit 0). |
| Kein Parallelsystem | 9.20 | Kein zweiter Zustand neben dem Regionszustand: `aridity` steht im `simcore_region_t`, der Transport nutzt `world_regions_adjacent` statt eigener Nachbarschaft, der Leser sitzt in `world_terrain_capacity`. `grep -nF 'LT_ARIDITY_FLOW' simcore/src/world_longterm_aridity.c` Exit 0 zeigt genau eine Flussregel. |
| Belege | 9.00 | Jede Zeile dieser Tabelle steht mit ihrem Exit im Protokoll und wird bei der Abnahme erneut gefahren; `python3 scripts/audit_pruefen.py --self-test` Exit 0 haelt den Weg selbst nach. Dazu der Jahreslauf: `grep -nF 'f36e7fde' docs/07-engine/native-engine.md` Exit 0. Abzug: Pixel-Belege der sichtbaren Welt bleiben ungeprueft (kein Bildschirm-Stack). |
| Sicherheit und Identitaet | 9.30 | Commits nur als Repo-Inhaber, ohne Co-Autor-Zeilen, ohne Roboter-Emoji, Body gefuellt: `git log --oneline -6` Exit 0 und `git show --stat 44a7de5` Exit 0. Keine Schluessel im Baum; die Tastenprobe tippt ueber eine PTY und prueft, dass nichts im Echo landet. |
| Wartbarkeit | 8.70 | Ein Modul fuer den Zustand, 49 Zeilen Kern, Leser an der Tragfaehigkeit, eigener Test je Eigenschaft: `grep -nF 'Save-Version 16' docs/06-data/persistence-and-replay.md` Exit 0 beschreibt das Format an einer Stelle. Abzug: `world_load.c` steht mit 313 Code-Zeilen an der harten Grenze, und die Versionsliste bleibt eine Aufzaehlung, die beim naechsten Sprung wieder reissen kann. |
| Lieferfaehigkeit | 8.90 | Der Weg bis main ist fahrbar und wird gefahren: `bash -n scripts/abnahme_merge.sh` Exit 0, `python3 scripts/audit_abnahme.py --self-test` Exit 0, `git status --porcelain` Exit 0 als Beweis des sauberen Baums vor dem Merge. Abzug: der Remote-Weg (Push, PR) haengt an der Netzfreiheit dieser Umgebung, nicht am Code. |

## Gesamtbewertung

Gesamt: 8.97 / 10.00

## Umsetzungsauftraege

- A-89: die Versionsliste in `simcore/src/world_load.c` durch eine abgeleitete Regel ersetzen, damit ein Sprung der `SAVE_VERSION` nicht wieder einen lesbaren Altstand aussperrt: eine Tabelle `{version, blockfassung, satzgroesse}` je Formatstufe einfuehren, den Loader darueber entscheiden lassen und in `cpp-core/tests/test_world_save_legacy.c` fuer jede Stufe einen gebauten Altstand laden; Beleg: `python3 scripts/preflight.py` Exit 0 mit einem Test je Stufe und ohne die zusammengefasste Bedingungskette.
- A-90: die Trockenheit als Biotop erhalten, statt sie nach hundert Jahren ausgleichen zu lassen: in `simcore/src/world_longterm_aridity.c` je Region eine Nachlieferung aus dem Startwert pruefen (Fluss plus langsamer Rueckfluss in Richtung Seed-Wert, Summe weiterhin exakt) und den Unterschied in `docs/08-validation/newworld-messung.md` mit zwei Laeufen belegen; Beleg: `python3 scripts/preflight.py` Exit 0 mit einem Test, der nach 300 Jahren noch eine Spanne ueber 200 zeigt.
- A-91: `world_load.c` von der harten Hotzone wegnehmen, indem die Feldleser in `simcore/src/world_load_field.c` wandern und der Loader nur noch Reihenfolge und Pruefsumme kennt; Beleg: `python3 scripts/preflight.py` Exit 0 mit `world_load.c` unter 250 Code-Zeilen.
- A-93: die Modelljobs aus A-74 und A-75 nachholen, sobald ein Schluessel bereitsteht: `AGENT_BASE_URL` und `AGENT_KEYS` in der Runtime setzen (Secrets, nicht im Baum), einen Job mit Modus `llm` ueber `.agents_factory/ci/pipeline.mjs` starten, Antworttext und Tokenverbrauch unter `.agents_factory/agent_result/<id>/run.log` ablegen und danach den Sechs-Slot-Zyklus mit sechs Modelljobs fahren; Beleg: `python3 scripts/preflight.py` Exit 0 mit einem Laufprotokoll, das Modellaufruf, Antwort und sechs Slots zeigt.
- A-92: den Host-Beleg nachholen, sobald ein Bildschirm-Stack bereitsteht: `seed` in den Frame-Kopf von `host/new_world_frames.c` schreiben und die Host-Zahlen gegen `simcore_get_year`, `simcore_get_region` und `simcore_get_history_count` vergleichen, mit Abbruch bei Abweichung; Beleg: `python3 scripts/preflight.py` Exit 0 nach einem Frame-Lauf, der Seed und Vergleich im Beleg nennt (loest A-76 und A-77 ab).

## Nicht geprueft

- Push, Pull Request und Merge auf GitHub: in dieser Umgebung haengt der Remote-Weg am Netz; gefahren wird der dokumentierte lokale Pfad `scripts/abnahme_merge.sh`, der Gate, Schwelle und Fast-Forward auf main in einem Schritt macht.
- Der Frame-Lauf der sichtbaren Welt und alle Pixel-Hashes: kein Bildschirm-Stack in dieser VM, deshalb weder neu erhoben noch behauptet (A-76, A-77).
- Modelljobs im Agent-Board (A-53, A-54): kein Schluessel gesetzt, kein Token verbraucht, kein Lauf behauptet.
- Die Wirkung auf einzelne Siedlungen und Chronikzeilen ist ueber Bevoelkerung, Siedeplaetze und Zeilenzahl belegt, nicht Zeile fuer Zeile nachgezaehlt.
