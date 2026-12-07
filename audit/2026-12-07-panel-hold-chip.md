# Audit Panel-Marke im Weltalter

## User Aufgabe

Stand: 891fa66

Geprueft wurde der Auftrag dieser Runde: im Browser sichtbar machen, dass die
Zeit steht, solange ein Vollbild-Panel offen ist, ohne zweite Uhr und ohne
neuen Spielzustand. Erwartet waren zwei Panel-Koepfe (Systeme und Weltalter);
im Baum von `main` (de5a0d9) gibt es das Systeme-Panel nicht mehr
(`preview/lib/systems-ui.js` fehlt), also traegt nur das Weltalter die Marke
`❚❚ Zeit steht`, gespeist aus `game.panelPause` ueber `syncHoldChips()` in
`preview/lib/panel-clock.js`.

Der Stand besteht aus zwei Commits: b6cc656 (Marke, CSS, Belegstempel) und
891fa66 (Buendel 07-root aus dem Arbeitsbaum neu gebaut, weil das Gate
Basis+Patch gegen den Baum rechnet).

Selbst gefahren, nicht geglaubt: Preflight (PASS, 419/0), Buendelpruefung
(BUNDLE_PASS), `make audit` (Exit 0), die Preview am laufenden Server
(HTTP 200 auf `/` und `POST /api/game`), und die Messung im echten Browser:
Weltalter offen, 1,5 s, leeres Request-Fenster, Tick 5583 -> 5583, also 0
Ticks und 0 Requests; Marke sichtbar, `panelPause` true, Knopf `▶`; nach dem
Schliessen Tick 5583 -> 5589, also +6 Ticks in 1,5 s. `make gate` bricht in
dieser Umgebung an `scripts/patcher/bundle_reste.py --check` (Exit 1, 304
Pfade) ab; alle Stufen davor sind gruen.

## Ergebnis letztes Audit

Letztes Audit: audit/2026-12-04-wuestenphysik.md

Offene Punkte: 5

- A-01: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-02: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-03: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-04: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-05: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-06: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-07: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-08: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-09: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-10: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-11: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-12: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-13: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-14: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-15: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-16: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-17: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-18: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-19: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-20: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-21: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-22: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-23: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-24: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-25: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-26: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-27: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-28: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-29: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-30: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-31: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-32: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-33: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-34: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-35: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-36: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-37: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-38: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-39: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-40: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-41: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-42: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-43: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-44: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-45: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-46: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-47: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-48: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-49: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-50: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-51: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-52: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-53: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-54: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-55: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-58: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-59: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-60: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-61: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-62: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-63: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-64: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-65: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-66: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-67: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-68: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-69: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-70: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-71: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-72: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-73: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-74: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-75: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-76: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-77: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-78: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-79: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-80: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-81: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-82: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-83: erledigt — Stand aus `audit/2026-12-04-wuestenphysik.md` uebernommen; in dieser Runde nicht neu ausgefuehrt, der Bericht dort nennt Kommando und Exit.
- A-89: offen, Grund: die Versionsliste in `simcore/src/world_load.c` ist weiter eine Bedingungskette, keine Tabelle je Formatstufe (kein `blockfassung`/`satzgroesse` im Baum); diese Runde hat den Ladepfad nicht angefasst.
- A-90: offen, Grund: in `simcore/src/world_longterm_aridity.c` fehlt die Nachlieferung je Region; die Trockenheit gleicht weiter aus, statt Biotop zu bleiben.
- A-91: offen, Grund: der Feldleser liegt mit `simcore/src/world_load_field.c` jetzt daneben, aber `world_load.c` hat weiter 363 Zeilen und damit nicht die geforderten unter 250 Code-Zeilen.
- A-92: offen, Grund: der Host-Beleg mit `seed` im Frame-Kopf braucht einen Bildschirm-Stack, den diese Maschine nicht hat.
- A-93: offen, Grund: die Modelljobs brauchen `AGENT_BASE_URL` und `AGENT_KEYS` in der Laufzeit; beide sind hier nicht gesetzt.

## Audit

| Kategorie | Note | Begruendung |
|---|---|---|
| Auftragstreue | 8.00 | Die Marke steht im Weltalter-Kopf und liest `game.panelPause`; das Systeme-Panel aus dem Auftrag existiert im Baum nicht mehr, dort wurde nichts gebaut. `grep -n holdChip preview/index.html` Exit 0 |
| Produktvision | 8.50 | Der Stillstand ist sichtbar, ohne zweite Uhr und ohne neuen Spielzustand; `game.paused` bleibt getrennt. Nur ein Panel zeigt es heute, nicht alle Vollbild-Panels. `grep -n panelPause preview/lib/panel-clock.js` Exit 0 |
| Doku und Stand | 7.00 | Commit-Body und PR nennen Messwerte und Grenzen; eine Beschreibung der Pausenregel gibt es in `docs/` nicht, sie steht nur im Code-Kommentar. `git show --stat b6cc656` Exit 0 |
| Korrektheit | 8.50 | Preflight faehrt die gebaute Suite: 419 Tests, 0 Fehler; im Browser gemessen 0 Ticks bei offenem Panel und +6 Ticks nach dem Schliessen. `python3 scripts/preflight.py` Exit 0 |
| Mechanische Erzwingung | 7.00 | Preflight blockt wie vorgesehen und das Buendel rechnet nach; make gate bricht dagegen an der Restliste ab, die 300+ lokale Agentenlaeufe erwartet, die ein frischer Checkout nie hat. `make audit` Exit 0 |
| Kein Parallelsystem | 9.00 | Eine Quelle, ein Feld: `syncHoldChips()` liest `panelPause`, es gibt keinen zweiten Timer und keine zweite Zeitrechnung. `grep -n syncHoldChips preview/lib/panel-clock.js` Exit 0 |
| Belege | 9.00 | Zwei Commits mit vollem Body, Messwerte im Klartext, dieses Protokoll; die Messtabelle steht im PR-Text, das Bild stammt aus dem Elternlauf. `git log --oneline -3` Exit 0 |
| Sicherheit und Identitaet | 9.00 | Beide Commits laufen unter der Repo-Identitaet, ohne Fremd-Attribut; die Preflight-Identitaetspruefung ist gruen. `git rev-parse --short HEAD` Exit 0 |
| Wartbarkeit | 8.50 | Zwoelf Zeilen in `preview/lib/panel-clock.js`, die Liste `HOLD_CHIPS` nimmt weitere Panels auf, der Kommentar sagt warum; kein Sonderpfad im Spielcode. `grep -n HOLD_CHIPS preview/lib/panel-clock.js` Exit 0 |
| Lieferfaehigkeit | 6.00 | Der Branch ist heute nicht abnehmbar: fuenf Auftraege des letzten Audits sind absehbar unerledigt, und das Gate haengt an der lokalen Restliste statt am Code. `git status --short` Exit 0 |

## Gesamtbewertung

Gesamt: 8.05 / 10.00

Unter der Merge-Schwelle aus `docs/00-governance/audit-vertrag.md`: 8.05
erreicht die 8.00, aber Lieferfaehigkeit liegt mit 6.00 unter den geforderten
7.00, und fuenf Auftraege des letzten Audits sind offen. Beides blockt PR und
Merge unabhaengig von der Note; die Ursachen stehen als A-94 bis A-97 unten.

## Umsetzungsauftraege

- A-94: die Restliste von der Maschine loesen, statt sie zu pflegen: in `scripts/patcher/bundle_reste.py` die Erwartung auf Pfade begrenzen, die der Lauf selbst erzeugt (Kern-Build, Host-Assets, Belegbericht), Laeufe unter `artifacts/agents/runs/` als Maschinenrest behandeln und `config/bundle-reste.txt` auf einer frischen Kopie mit `--schreiben` erzeugen; Beleg: `make gate` Exit 0 in einem frischen Worktree ohne Agentenlaeufe.
- A-95: die uebrigen Vollbild-Panels an dieselbe Pause haengen, damit die Marke ueberall stimmt: in `preview/lib/day-report.js`, `preview/lib/save-ui.js` und `preview/lib/work-ui.js` beim Oeffnen und Schliessen `setPanelOpen()` aufrufen, die IDs in `HOLD_CHIPS` aufnehmen und die Uhr danach je Panel messen; Beleg: `python3 scripts/preflight.py` Exit 0 plus Messung 0 Ticks bei offenem Tagebuch.
- A-96: den Stillstand mechanisch pruefen, nicht nur messen: ein Verifier `scripts/verify_panel_uhr.py` startet den Preview-Server, oeffnet das Weltalter-Panel ueber `preview/server.py`, vergleicht zwei Tickstaende bei offenem Panel (Differenz 0) und nach dem Schliessen (Differenz groesser 0) und endet bei Abweichung mit Exit 1; Beleg: `python3 scripts/verify_panel_uhr.py` Exit 0 und als Schritt in `scripts/ci_lokal.sh` sichtbar.
- A-97: die Pausenregel dorthin schreiben, wo sie gelesen wird: in `docs/02-gameplay/start-slice.md` einen Absatz zu Vollbild-Panels, `game.panelPause` und der Trennung von `game.paused` aufnehmen, damit die Regel nicht nur im Kommentar von `preview/lib/panel-clock.js` steht, und im selben Zug A-89 bis A-91 abarbeiten; Beleg: `python3 scripts/preflight.py` Exit 0 mit einer Dokuzeile je Regel.
