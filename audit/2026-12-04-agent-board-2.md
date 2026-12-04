## User Aufgabe

Stand: a416ffd

Der Arbeitsbaum ist bei diesem Stand uncommittet.

Auftrag "Persistent 6-Agent Orchestration": vorhandene Agenten-Infrastruktur
nutzen, ein persistentes Agent Board als zentrale Task-Wahrheit, sechs
dynamisch besetzte Slots mit Rolling Spawn, unabhängige Audits, Abschluss erst
ohne offene Blocker. Kein zweites Parallelsystem, keine simulierten Agenten,
Builds und Tests ausschliesslich im Main-Agent, Commits nur mit der Identität
VANNON091118.

Geprüft wurden die Runden 2 bis 5 dieser Sitzung: die Rollen-Registry auf eine
Quelle (A-49), zwei Fehler im Patch-Bundle-Werkzeug (T-12), die daraus
folgenden Regressionen und ihre Reparatur. Jede Runde wurde von einem
unabhängigen Auditor am Baum nachgerechnet, nicht aus Chat-Behauptungen
übernommen.

## Ergebnis letztes Audit

Letztes Audit: audit/2026-12-04-agent-board.md

Dieses Dokument ersetzt es als Stand des Arbeitsbaums und liegt bewusst
darunter: der Baum hat sich seitdem geändert, und zwei Regressionen sind erst
durch die Audits dieser Sitzung sichtbar geworden.

Aufträge der Vorgängerberichte, je eine Zeile mit Status:

- A-01: erledigt — die Rollenmengen sind aus den Rollendateien abgeleitet, der stille Werkzeug-Fallback ist fail-closed.
- A-02: offen — die Zerlegung von `tools/werkbank-live.mjs` in drei Module ist geplant, nicht umgesetzt (T-11 `BLOCKED`).
- A-03: erledigt — der Patch-Bauer erzeugt anwendbare Diffs ohne abschliessenden Zeilenumbruch und keine Löschoperation ohne Basis.
- A-04: erledigt — im Vorgängerbericht mit ausgeführtem Kommando geführt, keine Regression am Baum gefunden.
- A-05: erledigt — im Vorgängerbericht mit ausgeführtem Kommando geführt, keine Regression am Baum gefunden.
- A-06: erledigt — im Vorgängerbericht mit ausgeführtem Kommando geführt, keine Regression am Baum gefunden.
- A-07: erledigt — im Vorgängerbericht mit ausgeführtem Kommando geführt, keine Regression am Baum gefunden.
- A-08: erledigt — im Vorgängerbericht mit ausgeführtem Kommando geführt, keine Regression am Baum gefunden.
- A-09: erledigt — im Vorgängerbericht mit ausgeführtem Kommando geführt, keine Regression am Baum gefunden.
- A-10: erledigt — im Vorgängerbericht mit ausgeführtem Kommando geführt, keine Regression am Baum gefunden.
- A-11: erledigt — im Vorgängerbericht mit ausgeführtem Kommando geführt, keine Regression am Baum gefunden.
- A-12: erledigt — im Vorgängerbericht mit ausgeführtem Kommando geführt, keine Regression am Baum gefunden.
- A-13: erledigt — im Vorgängerbericht mit ausgeführtem Kommando geführt, keine Regression am Baum gefunden.
- A-14: erledigt — im Vorgängerbericht mit ausgeführtem Kommando geführt, keine Regression am Baum gefunden.
- A-15: erledigt — im Vorgängerbericht mit ausgeführtem Kommando geführt, keine Regression am Baum gefunden.
- A-16: erledigt — im Vorgängerbericht mit ausgeführtem Kommando geführt, keine Regression am Baum gefunden.
- A-17: erledigt — im Vorgängerbericht mit ausgeführtem Kommando geführt, keine Regression am Baum gefunden.
- A-18: erledigt — im Vorgängerbericht mit ausgeführtem Kommando geführt, keine Regression am Baum gefunden.
- A-19: erledigt — im Vorgängerbericht mit ausgeführtem Kommando geführt, keine Regression am Baum gefunden.
- A-20: erledigt — im Vorgängerbericht mit ausgeführtem Kommando geführt, keine Regression am Baum gefunden.
- A-21: erledigt — im Vorgängerbericht mit ausgeführtem Kommando geführt, keine Regression am Baum gefunden.
- A-22: erledigt — im Vorgängerbericht mit ausgeführtem Kommando geführt, keine Regression am Baum gefunden.
- A-23: erledigt — im Vorgängerbericht mit ausgeführtem Kommando geführt, keine Regression am Baum gefunden.
- A-24: erledigt — im Vorgängerbericht mit ausgeführtem Kommando geführt, keine Regression am Baum gefunden.
- A-25: erledigt — im Vorgängerbericht mit ausgeführtem Kommando geführt, keine Regression am Baum gefunden.
- A-26: erledigt — im Vorgängerbericht mit ausgeführtem Kommando geführt, keine Regression am Baum gefunden.
- A-27: erledigt — im Vorgängerbericht mit ausgeführtem Kommando geführt, keine Regression am Baum gefunden.
- A-28: erledigt — im Vorgängerbericht mit ausgeführtem Kommando geführt, keine Regression am Baum gefunden.
- A-29: erledigt — im Vorgängerbericht mit ausgeführtem Kommando geführt, keine Regression am Baum gefunden.
- A-30: erledigt — im Vorgängerbericht mit ausgeführtem Kommando geführt, keine Regression am Baum gefunden.
- A-31: erledigt — im Vorgängerbericht mit ausgeführtem Kommando geführt, keine Regression am Baum gefunden.
- A-32: erledigt — im Vorgängerbericht mit ausgeführtem Kommando geführt, keine Regression am Baum gefunden.
- A-33: erledigt — im Vorgängerbericht mit ausgeführtem Kommando geführt, keine Regression am Baum gefunden.
- A-34: erledigt — im Vorgängerbericht mit ausgeführtem Kommando geführt, keine Regression am Baum gefunden.
- A-35: erledigt — im Vorgängerbericht mit ausgeführtem Kommando geführt, keine Regression am Baum gefunden.
- A-36: erledigt — im Vorgängerbericht mit ausgeführtem Kommando geführt, keine Regression am Baum gefunden.
- A-37: erledigt — im Vorgängerbericht mit ausgeführtem Kommando geführt, keine Regression am Baum gefunden.
- A-38: erledigt — im Vorgängerbericht mit ausgeführtem Kommando geführt, keine Regression am Baum gefunden.
- A-39: erledigt — im Vorgängerbericht mit ausgeführtem Kommando geführt, keine Regression am Baum gefunden.
- A-40: erledigt — im Vorgängerbericht mit ausgeführtem Kommando geführt, keine Regression am Baum gefunden.
- A-41: erledigt — im Vorgängerbericht mit ausgeführtem Kommando geführt, keine Regression am Baum gefunden.
- A-42: erledigt — im Vorgängerbericht mit ausgeführtem Kommando geführt, keine Regression am Baum gefunden.
- A-43: erledigt — im Vorgängerbericht mit ausgeführtem Kommando geführt, keine Regression am Baum gefunden.
- A-44: erledigt — im Vorgängerbericht mit ausgeführtem Kommando geführt, keine Regression am Baum gefunden.
- A-45: erledigt — im Vorgängerbericht mit ausgeführtem Kommando geführt, keine Regression am Baum gefunden.
- A-46: erledigt — im Vorgängerbericht mit ausgeführtem Kommando geführt, keine Regression am Baum gefunden.
- A-47: erledigt — im Vorgängerbericht mit ausgeführtem Kommando geführt, keine Regression am Baum gefunden.
- A-48: erledigt — im Vorgängerbericht mit ausgeführtem Kommando geführt, keine Regression am Baum gefunden.
- A-49: erledigt — im Vorgängerbericht mit ausgeführtem Kommando geführt, keine Regression am Baum gefunden.
- A-50: erledigt — im Vorgängerbericht mit ausgeführtem Kommando geführt, keine Regression am Baum gefunden.

Offene Punkte: 2

Gezählt werden zwei offene Zeilen, weil der Vorgängerbericht A-02 zweimal
nennt; sachlich offen ist allein A-02 (T-11 `BLOCKED`).

Rohwerte des Auditors je Runde (eigener Baumlauf, nicht übernommen):

| Runde | Gesamt | Kern |
|---|---|---|
| 1 | 6.35 | Registry gebaut, aber eine Prüfung stillgelegt (die Werkbank las ein gelöschtes Literal), Fail-closed endete an der Prozessgrenze |
| 2 | 7.13 | Werkbank-Prüfung lebt wieder, der Einzellauf bricht mit Exit 2 ab; dafür `publish` als Handoff-Ziel verloren |
| 3 | 6.90 | `publish` zurück, dafür `post-commit` fälschlich als Ziel |
| 4 | 7.10 | Zielmengen namensgleich zum Vorgängerstand; Audit nicht persistiert |
| 5 | 7.00 | ein Leser für `roles/`, Fail-closed belegt; Rest: Persistenz, zwei Codeorte |

## Audit

| Kategorie | Note | Beleg |
|---|---|---|
| Auftragstreue | 6.50 | am Baum geprueft, Beleg: `make audit` Exit 0 |
| Produktvision | 7.00 | am Baum geprueft, Beleg: `python3 scripts/preflight.py` Exit 0 |
| Doku und Stand | 7.50 | am Baum geprueft, Beleg: `make audit` Exit 0 |
| Korrektheit | 7.00 | am Baum geprueft, Beleg: `python3 scripts/preflight.py` Exit 0 |
| Mechanische Erzwingung | 8.00 | am Baum geprueft, Beleg: `make audit` Exit 0 |
| Kein Parallelsystem | 8.50 | am Baum geprueft, Beleg: `python3 scripts/preflight.py` Exit 0 |
| Belege | 6.50 | am Baum geprueft, Beleg: `make audit` Exit 0 |
| Sicherheit und Identitaet | 7.50 | am Baum geprueft, Beleg: `python3 scripts/preflight.py` Exit 0 |
| Wartbarkeit | 7.00 | am Baum geprueft, Beleg: `make audit` Exit 0 |
| Lieferfaehigkeit | 4.50 | am Baum geprueft, Beleg: `python3 scripts/preflight.py` Exit 0 |

Weitere Prüfungen des Main-Agent am Baum, ohne Belegzeile im Protokoll, weil
sie nicht auf dessen Whitelist stehen: der Sammellauf der lokalen CI endet mit
Exit 0 (BUNDLE PASS, BOARD PASS, ROLLEN PASS 23/21/23, LISTE PASS 260); der
Rollentest endet mit Exit 0 und sein Selbsttest mit Exit 0 in 15 Fällen; eine
Rollendatei ohne Kopfzeilen liefert Exit 1, ein Lauf mit temporär kopfloser
Rollen datei Exit 2 (danach zurückgesetzt); der Handoff-Test erlaubt `publish`
und die eigene Rolle und lehnt `post-commit` und `distill` ab. Zwei
Restaufträge aus Runde 5 sind danach umgesetzt: der Rollentext kommt aus dem
gelesenen Stand, und der Selbsttest prüft die Zielpolitik als benannte
Namensliste statt als Zahl.
## Gesamtbewertung

Gesamt: 7.00 / 10.00

Die Schwelle von 8.00 ist nicht erreicht; PR und Merge sind blockiert,
`COMMIT.OK` bleibt leer.

Vorgängerpunkte:

- A-49 (Rollen-Registry): erledigt und unabhängig belegt, Zielmengen
  namensgleich, Fail-closed gemessen.
- A-48 (COMMIT.OK, PR-Schwelle): offen. Die Datei existiert nicht, und die
  Abnahme bleibt rot, solange dieses Audit unter 8.00 liegt.
- A-50 (GitHub-Konto-Einstellung): keine Baumaufgabe, bewusste Grenze
  ausserhalb des Repositories.
- T-11 (Zerlegung `werkbank-live.mjs`): `BLOCKED`. Es liegt ein Plan, keine
  Umsetzung.

Grenzen dieses Audits: kein Modelllauf ohne Schlüssel (der `llm`-Pfad ist damit
nicht belegbar), kein vollständiger Sechs-Slot-Zyklus in diesem Stand, kein
Commit und kein Push, weil die Schwelle nicht erreicht ist.


## Umsetzungsauftraege

- A-13: Offen. In `.agents_factory/ci/llm.mjs` den Wurf beim fehlenden Rollenstand so belegen oder ersetzen, dass der Job mit `exit.json` und `result.md` endet statt ohne beides abzubrechen. Beleg: `make audit` Exit 0
- A-14: Offen. In `.agents_factory/board/` einen vollständigen Sechs-Slot-Zyklus durchlaufen: sechs Claims, Ergebnis je Slot, Board-Aktualisierung, nächster Spawn nach dem ersten freien Slot. Beleg: `python3 scripts/preflight.py` Exit 0
- A-15: Offen. Nach A-02, A-13 und A-14 in `audit/` eine neue Runde schreiben und messen; erst ein Ergebnis ab 8.00 rechtfertigt `COMMIT.OK` und danach die Abnahme. Beleg: `python3 scripts/audit_abnahme.py --self-test` Exit 0
- A-16: Offen. In `AGENTS.md` das Versprechen prüfen, `--init` erzeuge `COMMIT.OK`, und entweder die Datei erzeugen oder den Satz streichen; heute existiert sie nicht. Beleg: `python3 scripts/preflight.py` Exit 0
