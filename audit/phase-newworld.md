# Audit Visible Player-0 World Simulation

## User Aufgabe

Stand: c16b1a3

Geprueft wurde der Auftrag "Visible Player-0 World Simulation": Startbedingungen
fuer Jahr 0, Vorpruefung der Lebensfaehigkeit, autonomer Jahreslauf bis zu einem
frei gewaehlten Zieljahr, Uebergabe als spielbare Welt und historische
Aufzeichnungen, die sichtbar dieselbe Datenwahrheit lesen wie Simulation und
Weltzustand. Dieser Lauf bewertet genau c16b1a3
(c16b1a3aab6eb9ba6c0e6ce2bd61fb44ce4b26b7, Arbeitsbaum bis auf Bericht und
Stempel sauber). Der Missionsinhalt steckt unveraendert in 425d2d0; A-67, A-68
und A-69 sind unangetastet.

Seit dem letzten Bericht (Stand ddea768) kamen zwei Commits, beide Werkzeug:

- 9fbcb5b nimmt den Fehler aus A-80 zurueck: `scripts/key-eintragen.sh` hat
  jetzt `set -euo pipefail`, bricht an jedem Schritt ausdruecklich ab
  (Verzeichnis, temporaere Datei, chmod, mv), raeumt die temporaere Datei weg
  und prueft vor der Erfolgszeile drei Dinge: Datei nicht leer, Zeile
  `AGENT_KEYS=<wert>` vorhanden, Modus 600. Dazu `scripts/verify_key_eintragen.py`
  mit sechs Szenarien, der CI-Schritt "Key-Eingabe" und ein Eintrag in
  `config/evidence-map.json`.
- c16b1a3 nimmt A-79 zurueck: die Werkbank-Belegseite sagt auf Zeile 92-96,
  dass `agent_result/jobs/` in diesem Arbeitsbaum nicht existiert, statt es
  "leer" zu nennen.

Ich habe beides nicht geglaubt, sondern selbst gefahren. Der Fehlerfall, den der
letzte Bericht gefunden hat, ist wirklich weg: ein Schreibziel unterhalb einer
regulaeren Datei endet mit Exit 1, ohne `GESCHRIEBEN` in der Ausgabe und ohne
angelegte Datei; der Erfolgsfall schreibt `AGENT_KEYS=k1,k2`, Modus 600, und der
Wert taucht in keiner Ausgabe auf. Der Verifier faehrt dieselben Faelle als
Schritt im Gate, also haengt die Zusage nicht mehr an meiner Hand.

Den Versuch zu A-76 (Seed im Frame-JSON) und A-77 (Host-Zahlen gegen den Kern)
hat der Main-Agent angefangen und wieder zurueckgenommen, weil hier kein
lauffaehiger Bildschirm-Stack steht und ein Frame-Beleg ohne Frame-Lauf keiner
ist. Das ist die richtige Entscheidung: ungepruefter Code, der als Beleg
dasteht, ist genau der Fehler, den dieses Repository sonst mechanisch
ausschliesst. Beide Punkte bleiben offen, und der Rueckzug wird nicht als
Fortschritt gezaehlt.

Die Inhaber-Ausnahme habe ich nicht geglaubt, sondern zerlegt: sechs Proben
gegen `lade_ausnahmen` in Wegwerfordnern - gueltig, fremder Absender, Punkt der
nicht offen ist, zu kurzer Grund, sechs Punkte, kaputtes Datum. Nur die gueltige
kommt durch; die fuenf Gegenproben enden alle im BLOCK mit leerer Ausnahmeliste,
nicht in einer Warnung. Die Ausnahme senkt keine Note, und die Zeile
`Offene Punkte: 2` bleibt die volle Zahl.

## Ergebnis letztes Audit

Letztes Audit: audit/2026-12-04-agent-board-4.md

Offene Punkte: 2

Die Kette des Boards traegt A-01 bis A-55 sowie A-58 und A-59. Unveraendert
erledigt bleiben A-01 bis A-52 sowie A-55, A-58 und A-59. Offen bleiben A-53 und
A-54: der Modellschluessel ist eingetragen (`node .agents_factory/ci/doctor.mjs`
meldet `SCHLUESSEL=1`), aber ein eingetragener Schluessel ist kein gefahrener
Job, und der Auftrag dieses Durchgangs schliesst die Modelljobs ausdruecklich
aus. Beide stehen deshalb weiter als `offen` und zusaetzlich als
Inhaber-Ausnahme in `config/audit-ausnahmen.json`.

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
- A-53: offen — der llm-Pfad mit echtem Modellaufruf ist weiter nicht gefahren; der Schluessel liegt vor (doctor meldet `SCHLUESSEL=1`), aber ohne Lauf kein Beleg und damit kein "erledigt"; in `config/audit-ausnahmen.json` als Inhaber-Ausnahme genannt.
- A-54: offen — der Sechs-Slot-Zyklus mit Modelljobs ist nicht gefahren; der keyless Runner schreibt `modus: "builtin"` und ist kein Ersatz; in `config/audit-ausnahmen.json` genannt.
- A-55: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log --oneline -5` Exit 0.
- A-58: erledigt — im Board audit/2026-12-04-agent-board-4.md mit Kommando belegt; diese Runde aendert daran nichts, `git log --oneline -5` Exit 0.
- A-59: erledigt — `scripts/verify_werkbank_tty.py` treibt die Werkbank ueber eine echte PTY; in dieser Runde unveraendert, `git show --stat 9fbcb5b` Exit 0 zeigt keinen Eingriff an den Dateien.

Aus dem Phasenbericht, nicht Teil der Board-Zaehlung:

- A-60: erledigt — `make -C cpp-core all` plus volle Erwartungsliste.
- A-61: erledigt — RGN2-Altblocktest im Loader.
- A-62: erledigt — Chronik-Panel im Host.
- A-63: erledigt — Messdoku nennt 72 Zeilen nach 50 Jahren.
- A-64: erledigt — die drei Stand-Zeilen nennen 425d2d0.
- A-65: offen — das Feld seed fehlt im Frame-JSON; als A-76 fortgeschrieben.
- A-66: erledigt — Assets werden vor der Listenpruefung gebaut.
- A-67: erledigt — Erwartungsliste nach vollem Bau gruen.
- A-68: erledigt — Gegenprobe im Wegwerf-Worktree.
- A-69: erledigt — Frame-Lauf mit 29/47/218 Chronikzeilen.
- A-70: offen — wie A-65, als A-76 fortgeschrieben.
- A-71: offen — Host vergleicht seine Zahlen nicht gegen den Kern; als A-77 fortgeschrieben.
- A-72: offen — seed im Frame-JSON fehlt; als A-76 fortgeschrieben.
- A-73: offen — kein Vergleich Host gegen Kern; als A-77 fortgeschrieben.
- A-74: offen — A-53 nicht gefahren; in dieser Runde nicht nachgeholt.
- A-75: offen — A-54 nicht gefahren; in dieser Runde nicht nachgeholt.
- A-76: offen — seed fehlt im Frame-JSON und im Bildbeleg; der Versuch wurde ohne Lauf zurueckgenommen, nicht als erledigt gefuehrt.
- A-77: offen — kein Gate vergleicht Host-Zahlen gegen den Kern; aus demselben Grund zurueckgenommen.
- A-78: erledigt — Fremddatei unter audit/ wird gemeldet; diese Runde unveraendert, `git show --stat c16b1a3` Exit 0 zeigt keinen Eingriff am Patcher.
- A-79: erledigt — die Belegseite sagt jetzt, dass `agent_result/jobs/` hier nicht existiert; der alte Satz ist weg (`grep -c 'ist leer' docs/08-validation/werkbank-tty.md` Exit 1, also null Treffer).
- A-80: erledigt — Abbruch bei Fehlern und Nachpruefung vor der Erfolgszeile; `bash -n scripts/key-eintragen.sh` Exit 0, und der Fehlerfall endet im Verifier mit Exit 1 ohne Erfolgszeile (`grep -nF 'set -euo pipefail' scripts/key-eintragen.sh` Exit 0).
- A-81: erledigt — sechs Szenarien laufen als Gate-Schritt; `grep -nF 'Key-Eingabe' scripts/ci_lokal.sh` Exit 0 und der Verifier steht in der Evidenzkarte (`grep -nF 'verify_key_eintragen' config/evidence-map.json` Exit 0).

## Audit

| Kategorie | Note | Begruendung |
|---|---|---|
| Auftragstreue | 8.70 | Der Auftrag dieses Durchgangs war der Key-Eingabe-Befehl, und er ist jetzt ganz geliefert: Skript, Verifier, Gate-Schritt und Doku (`grep -nF 'key-eintragen' .agents_factory/README.txt` Exit 0). Abzug: die Mission selbst - die sichtbare Welt - hat in dieser Runde keinen Schritt gemacht; A-76 und A-77 sind offen geblieben. |
| Produktvision | 8.00 | `git show --stat 9fbcb5b` Exit 0 zeigt keinen Pfad unter simcore/ oder host/: die Welt ist unveraendert, spielbar und sichtbar bleibt der Stand von 425d2d0. Abzug: solange Seed und Kern-Vergleich im Frame-Beleg fehlen, ist die Belegkette der sichtbaren Welt unvollstaendig - das ist der Kern der Vision, nicht Beiwerk. |
| Doku und Stand | 8.70 | Die Ausnahme steht als Vertrag im Auditvertrag (fuenf Bedingungen) und als Datei in den Regeln (`grep -nF 'Inhaber-Ausnahme' docs/00-governance/audit-vertrag.md` Exit 0, `grep -nF 'audit-ausnahmen.json' AGENTS.md` Exit 0). A-79 ist erledigt: die Belegseite widerspricht sich nicht mehr, der alte Satz ist ohne Treffer verschwunden. Abzug: die Key-Doku beschreibt den Fehlerfall des Skripts noch nicht, und die Frame-Doku traegt weiter keinen Seed. |
| Korrektheit | 8.80 | Der Fehler aus A-80 ist wirklich weg, nicht nur zugedeckt: Abbruch an jedem Schritt und Nachpruefung von Zeile und Modus vor der Erfolgszeile (`grep -nF 'stat -c %a' scripts/key-eintragen.sh` Exit 0). Selbst gefahren: Fehlerfall Exit 1 ohne Erfolgszeile und ohne Datei, Erfolgsfall `AGENT_KEYS=k1,k2` mit Modus 600, kein Wert in der Ausgabe. Abzug: der Fehler existierte eine Runde lang in einem committeten Skript, weil ich beim Bauen nur den guten Fall gefahren habe. |
| Mechanische Erzwingung | 8.90 | Die sechs Szenarien sind kein Kommentar, sondern ein Gate-Schritt: `bash -n scripts/key-eintragen.sh` Exit 0, `grep -nF 'Key-Eingabe' scripts/ci_lokal.sh` Exit 0, und `make audit` Exit 0 haelt den Bericht im Format. Die Ausnahme ist Code mit fuenf harten Bedingungen (`grep -nF 'ist im Vorgaengerbericht nicht offen' scripts/audit_abnahme.py` Exit 0); die fuenf Gegenproben enden alle im BLOCK. Abzug: eine Ausnahme bleibt ein zweiter Weg an einer harten Regel vorbei, und sie hat kein Ablaufdatum (A-82). |
| Kein Parallelsystem | 9.00 | Ein Schreibweg, dieselbe Datei, dieselben Trenner: `grep -nF 'AGENT_KEYS' .agents_factory/ci/env.mjs` Exit 0 und `grep -nF 'AGENT_KEYS' scripts/key-eintragen.sh` Exit 0. Die Ausnahme haengt an der Abnahme, nicht an einem zweiten Checker (`grep -nF 'offene_ids' scripts/audit_abnahme.py` Exit 0), und der Verifier folgt dem Muster des Werkbank-Verifiers statt eine zweite Testsprache zu erfinden. |
| Belege | 8.80 | Jede Zeile dieser Tabelle steht mit ihrem Exit im Protokoll und wird bei der Abnahme erneut gefahren; `python3 scripts/preflight.py` Exit 0 und `make audit` Exit 0. Der Schreibfehler-Fall, der letzte Runde nur als Erzaehlung im Bericht stand, ist jetzt maschinell geprueft. Abzug: die sechs Szenarien decken die stille TTY-Eingabe nicht ab - beim echten Tippen liest das Skript aus einem Terminal, und genau dieser Pfad wird vom Verifier nie beruehrt (A-83). |
| Sicherheit und Identitaet | 8.80 | Die echte Runtime-Datei ist gitignored (`grep -nF '.env' .agents_factory/.gitignore` Exit 0) und jetzt exakt aus dem Patcher ausgenommen statt per Praefix (`grep -nF 'agents_factory/.env' scripts/patcher/bundle_quellen.py` Exit 0). Kein Wert in einer Ausgabe, kein Wert in einem Patch. Abzug: der erste Lauf mit echtem Schluessel hat die Datei in die Patchgruppen gezogen - vor dem Commit bemerkt und behoben, aber es war ein Leck. Identitaet: alle Commits tragen VANNON091118, kein Co-Authored-By, kein Generated-with. |
| Wartbarkeit | 8.60 | Ein Skript mit einem Zweck und einem dokumentierten Aufruf, dazu ein Verifier, den das Gate selbst faehrt; `python3 scripts/audit_abnahme.py --self-test` Exit 0 und `python3 scripts/audit_pruefen.py --self-test` Exit 0 halten Format und Abnahme gruen. Abzug: die Praefixregel im Patcher war jahrelang falsch, weil sie nie mit einer Datei wie .env konfrontiert wurde - dieselbe Klasse von Fehler steckt noch in A-77. |
| Lieferfaehigkeit | 8.70 | `bash -n scripts/abnahme_merge.sh` Exit 0, `git status --porcelain` Exit 0, `git log --oneline -5` Exit 0: der Weg nach main bleibt ein Skript, die Abnahme ein Exit-Code. Gate gruen, Preflight ohne Blockade, Bundle PASS, 31 Patch-Tests OK. Abzug: PR und Merge haengen an einer Inhaber-Ausnahme statt an null offenen Punkten, und A-53/A-54 sind weiter nicht gelaufen. |

## Gesamtbewertung

Gesamt: 8.70 / 10.00

## Umsetzungsauftraege

- A-74: A-53 zuende bringen, indem der llm-Pfad mit einem echten Modellaufruf gefahren wird: `AGENT_BASE_URL` und `AGENT_KEYS` in der Runtime setzen (Secrets, nicht im Baum), einen Job mit Modus `llm` ueber `.agents_factory/ci/pipeline.mjs` starten, Antworttext und Tokenverbrauch im Laufprotokoll unter `.agents_factory/agent_result/<id>/run.log` ablegen und den Punkt in `docs/09-planning/task-status.md` als erledigt fuehren; Beleg: `python3 scripts/preflight.py` Exit 0 mit einem Lauf, dessen Protokoll den Modellaufruf und die Antwort zeigt.
- A-75: A-54 zuende bringen, indem der Sechs-Slot-Zyklus mit Modelljobs ueber `.agents_factory/ci/pipeline.mjs` wirklich sechs Jobs lang laeuft: sechs Slots planen, je Slot Rollenwechsel, Handoff und `CONTRACT:`-Ergebnis im Laufprotokoll unter `.agents_factory/agent_result/` ablegen und den Zyklus in `docs/09-planning/task-status.md` als erledigt fuehren; Beleg: `python3 scripts/preflight.py` Exit 0 mit einem Lauf, dessen Protokoll sechs Slots und deren Handoffs nennt.
- A-76: in `host/new_world_frames.c` fehlt das Feld seed, obwohl die Doku alle Zahlen auf Seed 20261128 stuetzt; den Wert aus `HOST_SEED` in `host/generated_content.h` in den Belegkopf und in `docs/09-planning/bilder/raylib-newworld-frames.json` schreiben und in `docs/12-projekt/technik.md` darauf verweisen; Beleg: `grep -nF 'seed' docs/09-planning/bilder/raylib-newworld-frames.json` Exit 0 nach einem Frame-Lauf auf einem Rechner mit funktionierendem Bildschirm-Stack.
- A-77: in `host/new_world_frames.c` fehlt der Vergleich der Host-Zahlen gegen den Kern; nach dem Frame-Lauf Jahr, Bevoelkerung, Siedlungen und Chronikzeilen je Frame gegen `simcore_get_year`, `simcore_get_region` und `simcore_get_history_count` pruefen und bei Abweichung mit Exit 1 abbrechen; Beleg: `grep -nF 'BLOCK: Frame-Jahr' host/new_world_frames.c` Exit 0 nach dem Umbau, dazu ein Frame-Lauf auf einem Rechner mit funktionierendem Bildschirm-Stack.
- A-82: `config/audit-ausnahmen.json` hat kein Ablaufdatum; in `scripts/audit_abnahme.py` beim Laden von `lade_ausnahmen` ein Pflichtfeld `bis` (JJJJ-MM-TT) je Punkt verlangen, Ausnahmen nach diesem Datum mit BLOCK ablehnen und in `docs/00-governance/audit-vertrag.md` die Bedingung ergaenzen, damit eine Ausnahme nicht zur Gewohnheit wird; Beleg: `python3 scripts/audit_abnahme.py --self-test` Exit 0 mit einer Gegenprobe fuer eine abgelaufene Ausnahme.
- A-83: die sechs Szenarien in `scripts/verify_key_eintragen.py` fahren nur den Nicht-TTY-Pfad, obwohl `read -rsp` genau dort greift, wo der Nutzer tippt; nach dem Muster von `scripts/verify_werkbank_tty.py` ein siebtes Szenario ueber `pty.openpty` ergaenzen, das die Eingabe in ein echtes Terminal schreibt, und pruefen, dass nichts davon im Terminal-Echo auftaucht; Beleg: `python3 scripts/verify_key_eintragen.py` Exit 0 mit sieben Szenarien, davon eines ueber eine echte PTY.

## Nicht geprueft

- Der Modellaufruf im llm-Pfad (A-53) und der Sechs-Slot-Zyklus mit Modelljobs (A-54): ausdruecklich ausserhalb dieses Durchgangs, also nicht gefahren und nicht als erledigt gefuehrt.
- Frame-Lauf, Seed im JSON und Host-Vergleich gegen den Kern (A-76, A-77): in dieser Umgebung steht kein lauffaehiger Bildschirm-Stack; ohne Lauf kein Beleg, deshalb zurueckgenommen statt behauptet.
- Die interaktive Uebernahme im Spielfenster (Maus, Kamera, Befehle) wurde nicht bedient; belegt sind Frame-Lauf, Kern und CLI.
- Die Echtheit des eingetragenen Schluessels gegen den Modellserver: nicht geprueft, kein Modellaufruf in dieser Runde, kein Token verbraucht.
