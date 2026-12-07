# Audit Panel-Marke: Nachbesserung

## User Aufgabe

Stand: 774f31a

Geprueft wurde der Auftrag dieser Runde an PR #122: erstens den Defekt der
Restpruefung beheben, damit `bundle_reste.py --check` in einem frischen Clone
ohne lokale Agentenlaeufe gruen ist; zweitens die fuenf offenen Vorgaben
A-89 bis A-93 inhaltlich pruefen und entweder bauen oder als fremden Scope
benennen, ohne sie in `config/audit-ausnahmen.json` wegzuschreiben; drittens
die Marke auf alle Vollbild-Panels ziehen, mechanisch pruefen, dokumentieren
und im echten Browser messen.

Selbst gefahren, nicht geglaubt:

- Frischer Clone von GitHub (`git clone -b fix/panel-hold-chip`), vor dem
  Lauf 0 Dateien unter `artifacts/`, `make gate`: Exit 0, `CI_LOKAL: PASS`,
  darin `== Host-Assets`, `LISTE: PASS (248 Pfade)` und `PANEL_UHR: PASS
  (0 Befunde)`. Der erste Clone-Lauf brach bei 261 Pfaden ab, weil der neue
  Verifier dem Preview-Server eine leere Umgebung gab und damit
  `preview/__pycache__/*.pyc` schrieb; nach dem Fix (Umgebung erben,
  `PYTHONDONTWRITEBYTECODE=1`) laeuft derselbe Clone gruen. Der Fehler war
  in dieser Runde reproduzierbar und ist weg, nicht umgangen.
- Die Restliste erwartet jetzt 248 Pfade statt 341: Maschinenreste unter
  `artifacts/agents/`, `jobs/`, `board/tasks/`, `ci/hooks/` und
  `agent_result` werden weder erwartet noch gemeldet.
- Alle vier Vollbild-Panels melden sich bei `setPanelOpen` an; `HOLD_CHIPS`
  ist eine Tabelle Marke->Panel. Vorher schaltete `syncHoldChips()` alle
  vier Marken gleichzeitig sichtbar — den Fehler fand der neue Verifier,
  nicht der Augenschein.
- Messung im echten Browser am Stand 774f31a (`preview/server.py` auf
  `0.0.0.0:3001`, `game.speed = 3`, je 1,6 s offen und 1,4 s zu): Weltalter
  0 Ticks / 0 Requests offen, danach +9 Ticks / +3 Requests; Tagebuch 0/0,
  danach +6/+2; Spielstaende 0/0, danach +9/+3; Arbeit 0/0, danach +6/+2.
  Je Panel nur die eigene Marke sichtbar, die anderen drei verborgen, Knopf
  `▶` offen und `❚❚` zu, `panelPause` true/false. Screenshot liegt im
  Elternlauf (`artifacts/panel-hold-arbeit.png`), nicht im Repo.

Beim Messen aufgefallen und ausdruecklich nicht in diesem PR repariert: der
Statusbalken meldet „Pruefung: 62 von 66 bestanden". Die vier fehlenden
Punkte sind `Kein Ertrag vor der Tagesgrenze` (Tick 143: 42 AE an der
Staude), `Ertrag landet genau auf der Tagesgrenze` (Tick 144: 92 AE),
`Startlage ist ausgespielt, nicht gewuerfelt` (-1 Jahre Vorgeschichte, 30
Ereignisse) und `Arbeit mit Werkzeug erzeugt das Rezept-Ergebnis statt der
Rohstoffladung` (Rohholz 1000, Zweig im Lager 60, Wald 23000). Gegenprobe
auf `main` (de5a0d9) mit demselben Seed 20261128 liefert dieselben 62 von 66
mit denselben vier Texten: Altstand aus dem Kern, nicht Folge dieser
Aenderung, und nicht der Auftrag dieser Runde.

## Ergebnis letztes Audit

Letztes Audit: audit/2026-12-07-panel-hold-chip.md

Offene Punkte: 6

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
- A-89: offen — die Versionsliste in `simcore/src/world_load.c:22-26` ist
- A-90: offen — `simcore/src/world_longterm_aridity.c` hat 41 Zeilen und
- A-91: offen — `simcore/src/world_load.c` hat 348 nichtleere Zeilen, der
- A-92: offen — `host/new_world_frames.c` existiert, traegt aber keinen Seed
- A-93: offen — `.agents_factory/ci/pipeline.mjs` existiert, aber
- A-94: erledigt — `scripts/patcher/bundle_reste.py` filtert Maschinenreste
- A-95: erledigt — Weltalter, Tagebuch, Spielstaende und Arbeit rufen
- A-96: erledigt — `scripts/verify_panel_uhr.py` mit
- A-97: offen — der Doku-Teil steht (`docs/02-gameplay/start-slice.md:54`,

## Audit

| Kategorie | Note | Begruendung |
|---|---|---|
| Auftragstreue | 9.00 | A-94 bis A-96 vollstaendig gebaut und belegt, A-95 auf alle vier Vollbild-Panels statt nur Weltalter; A-97 nur zur Haelfte (Doku ja, A-89 bis A-91 nein) und genau so als offen gefuehrt, ohne Ausnahmedatei. `grep -n setPanelOpen preview/lib/day-report.js preview/lib/save-ui.js preview/lib/controls.js` Exit 0 |
| Produktvision | 9.00 | Der Stillstand ist auf jeder Vollbild-Flaeche sichtbar, an genau einer Quelle (`game.panelPause`), ohne zweite Uhr und ohne neuen Spielzustand; `game.paused` bleibt getrennt. Im Browser gemessen 0 Ticks offen und +6 bis +9 Ticks nach dem Schliessen. `grep -n HOLD_CHIPS preview/lib/panel-clock.js` Exit 0 |
| Doku und Stand | 8.50 | Die Pausenregel steht jetzt dort, wo sie gelesen wird, samt Trennung von `game.paused` und Verweis auf den Verifier; offen bleibt die Beschreibung der vier fehlenden Edge-Pruefungen aus `main`, die dieser PR nicht anfasst. `grep -n "Die Uhr steht" docs/02-gameplay/start-slice.md` Exit 0 |
| Korrektheit | 9.00 | Preflight faehrt die gebaute Suite mit 419 Tests und 0 Fehlern, 908 Dateien geprueft, Ergebnis PASS; die Panel-Uhr ist mechanisch geprueft und im Browser gegengemessen. `python3 scripts/preflight.py` Exit 0 |
| Mechanische Erzwingung | 9.50 | Die Restpruefung haengt nicht mehr an lokalen Agentenlaeufen: frischer Clone von GitHub, 0 Dateien unter artifacts/, make gate Exit 0 mit LISTE: PASS (248 Pfade); der erste Clone-Lauf deckte den Bytecode-Nebeneffekt des Verifiers auf, der jetzt behoben ist. `grep -n "Panel-Uhr" scripts/ci_lokal.sh` Exit 0 |
| Kein Parallelsystem | 9.50 | Eine Quelle, ein Feld, ein Set: `setPanelOpen` fuehrt `openPanels`, `panelPause` ist davon abgeleitet, `syncHoldChips` liest nur `panelPause`; kein zweiter Timer, keine zweite Zeitrechnung, kein Sonderpfad im Spielcode. `grep -n panelPause preview/lib/panel-clock.js` Exit 0 |
| Belege | 9.00 | Belegprotokoll mit Kommando und Exit je Zeile, Commit-Bodies mit Messwerten, diesem Bericht und dem Bild aus dem Elternlauf; die Browserwerte stehen in den Commit-Bodies und hier — der PR-Text ist in dieser Sitzung nicht aenderbar, weil das GitHub-Werkzeug fehlt. `git log --oneline -3` Exit 0 |
| Sicherheit und Identitaet | 9.00 | Alle Commits laufen unter der Repo-Identitaet, kein Fremd-Attribut im Body, keine Ausnahmedatei, die Punkte wegschreibt. `git config --get user.email` Exit 0 |
| Wartbarkeit | 9.00 | `HOLD_CHIPS` ist eine Tabelle, ein weiteres Panel ist ein Eintrag plus zwei Aufrufe; der Verifier liegt neben den anderen scripts/verify_* und ist in `config/evidence-map.json` mit Umgebung, Gate und Owner eingetragen. `grep -n verify_panel_uhr config/evidence-map.json` Exit 0 |
| Lieferfaehigkeit | 6.50 | Der Code-Anteil ist fertig und im frischen Clone gruen, aber die Abnahme bleibt blockiert: A-97 ist zur Haelfte offen, und A-89 bis A-93 sind fremder beziehungsweise umgebungsgebundener Scope. Es gibt keine Ausnahme, also keine Freigabe. `grep -c audit-ausnahmen config/audit-ausnahmen.json` Exit 2 |

## Gesamtbewertung

Gesamt: 8.80 / 10.00

Die Note liegt ueber der Schwelle von 8.00, das Minimum mit 6.50 unter den
geforderten 7.00, und sechs Vorgaengerpunkte sind offen: A-89 bis A-93 sowie
A-97, das die Doku liefert, aber ausdruecklich auch A-89 bis A-91 verlangt.
Damit ist die Abnahme nach `docs/00-governance/audit-vertrag.md` blockiert:
nicht wegen fehlender Arbeit an diesem PR, sondern weil fuenf Auftraege
fremder beziehungsweise umgebungsgebundener Scope sind und der sechste
deshalb nur zur Haelfte offen bleibt. Der Code-Anteil dieser Runde ist
fertig, im frischen Clone mit Exit 0 belegt und im Browser gemessen.

## Umsetzungsauftraege

- A-98: die Versionspruefung in `simcore/src/world_load.c` von der if-Kette auf eine Tabelle je Formatstufe umstellen (Spalten Version, Blockfassung, Satzgroesse, Leser), damit ein neues Feld ein Tabelleneintrag ist und kein weiteres `else if`; alle `SAVE_VERSION_WITHOUT_*`-Makros muessen dabei als Zeilen erhalten bleiben und die bestehenden Ladetests unveraendert gruen laufen. Beleg: `python3 scripts/preflight.py` Exit 0
- A-99: in `simcore/src/world_longterm_aridity.c` die Nachlieferung je Region bauen, sodass Trockenheit ein Biotop mit Wiederauffuellung bleibt statt auszugleichen, und einen Test ueber 200 Jahre Laufzeit ergaenzen, der die Nachlieferung je Region misst statt sie zu behaupten. Beleg: `python3 scripts/preflight.py` Exit 0
- A-100: `simcore/src/world_load.c` unter 250 Code-Zeilen bringen, indem die Feldleser in `simcore/src/world_load_field.c` und die Versionslogik in ein eigenes Modul wandern; die Grenze wird als Test im Buendel geprueft, damit sie nicht zurueckwaechst. Beleg: `python3 scripts/preflight.py` Exit 0
- A-101: den Host-Beleg in `host/new_world_frames.c` um den Seed im Frame-Kopf ergaenzen (Seed, Framezaehler, Vorgeschichte, je Frame protokolliert) und auf einer Maschine mit Bildschirm-Stack aufnehmen; hier fehlt der Stack, deshalb bleibt der Punkt bis dahin offen. Beleg: `python3 scripts/verify_host_live.py` Exit 0
- A-102: die Modelljobs in `.agents_factory/ci/pipeline.mjs` mit `AGENT_BASE_URL` und `AGENT_KEYS` aus der Laufzeit betreiben, inklusive Abbruch ohne Schluessel statt Scheinlauf; die Variablen setzt der Inhaber, nicht der Agent. Beleg: `make gate` Exit 0
