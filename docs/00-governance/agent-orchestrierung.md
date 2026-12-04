# Agent-Orchestrierung: sechs Slots, ein Board

Diese Seite beschreibt den Betrieb, den die Runtime bereits führt. Sie erfindet
keine zweite Ablage und keine zweite Statusliste; sie nennt die Kommandos, die
im Baum liegen, und die Grenzen, die dabei gelten. Regeln stehen in `AGENTS.md`,
die Runtime in `.agents_factory/README.txt`.

## Sechs Slots sind Aufgaben, keine Schlüssel

Sechs Slots heißt 2 × 3 gleichzeitig bearbeitete Aufgaben. Ein Slot ist an eine
Board-Aufgabe gebunden, nicht an einen Modellschlüssel: `board.mjs` prüft
`--slot 1..6` und verhindert, dass zwei Aufgaben denselben Slot halten.
`AGENT_MAX_WORKERS` begrenzt dagegen Modelljobs je Lauf und ist eine andere
Zahl; wer beide verwechselt, baut eine Warteschlange, die niemand braucht.

## Rolling Spawn

Der Kreislauf ist: spawnen, Board lesen, Ergebnis prüfen, Slot freigeben,
nächsten Auftrag spawnen. Es wird nie auf einen vollständigen Batch gewartet —
der nächste Agent startet, sobald ein Slot frei ist, und der Orchestrator
entscheidet über `DONE`, nicht der Agent.

## Das Board ist die Wahrheit

Eine Datei je Aufgabe in `.agents_factory/board/tasks/T-NN.json`. Ein Claim ist
eine Reservierung per Dateiexistenz; fremde Claims räumt nur der Orchestrator
mit `--force`.

```
node .agents_factory/ci/board.mjs --liste
node .agents_factory/ci/board.mjs --pruefen
node .agents_factory/ci/board.mjs --id T-24 --claim --agent editor --slot 2
node .agents_factory/ci/board.mjs --id T-24 --set --status IN_PROGRESS --fortschritt "arbeitet"
node .agents_factory/ci/board.mjs --id T-24 --set --status REVIEW --ergebnis "..." --beleg "make board-check => Exit 0"
node .agents_factory/ci/board.mjs --id T-24 --frei
make board-check
```

Der Statusfluss steht in `.agents_factory/ci/board-regeln.mjs`:
`QUEUED → CLAIMED → IN_PROGRESS → REVIEW → DONE`, dazu `BLOCKED`, `FAILED`,
`NEEDS_ORCHESTRATOR`. Jeder andere Wechsel wird abgewiesen, auch im Verlauf.
`REVIEW` heißt abgegeben und gibt den Slot frei; `DONE` setzt der Orchestrator
und nur mit Ergebnis und Beleg. Belegt am 04.12.2026 (Scratch-Board unter
`--root /tmp/root31`, damit das echte Board unberuehrt bleibt; die Task-ID im
Zitat ist die des Laufs):

```
$ node .agents_factory/ci/board.mjs --root /tmp/root31 --id T-31 --claim --agent probe --slot 3
BOARD: BLOCK T-31 ist IN_PROGRESS; Claim nur aus QUEUED, BLOCKED oder CLAIMED ohne Claim  # Exit 1
$ node .agents_factory/ci/board.mjs --root /tmp/root31 --id T-31 --set --status DONE
BOARD: BLOCK Statuswechsel IN_PROGRESS -> DONE ist nicht erlaubt        # Exit 1
```

## Handoff und Job-Spuren

Rollen senden keinen Zustand, sie fordern einen `HANDOFF` mit Zielrolle,
Folgeaufgabe und Kontext an; die Runtime validiert Rolle, Modus, Tiefe,
Obergrenze, Pflichtfelder, Skills und Duplikate und legt den Job an. Jeder Job
liegt in `artifacts/agents/runs/<id>` mit `job.json`, `meta.json`, `result.md`
und `exit.json`. Ein Modelljob endet zusätzlich mit einem `CONTRACT:`-Block
(`role`, `status`, `summary`, `evidence`); ein `check`-Job erzeugt ihn
deterministisch.

## Ohne Modellschlüssel: eingebautes Spawn-Werkzeug

Fehlen `AGENT_BASE_URL`/`AGENT_KEYS`, oder scheitert der Modellspawn, besetzt
der Main-Agent die sechs Slots mit dem eingebauten Spawn-Werkzeug der
Host-Umgebung. Damit dieselben Spuren entstehen, läuft Claim und
Run-Ordner über `extern.mjs`:

```
node .agents_factory/ci/extern.mjs --start --id T-24 --slot 2 --agent editor
# Ausgabe: builtin-20261204T184129-s2
node .agents_factory/ci/extern.mjs --ende --run builtin-20261204T184129-s2 --ergebnis "kurz"
node .agents_factory/ci/extern.mjs --status
```

`--start` verweigert den Lauf, solange Schlüssel gesetzt sind; `--erzwingen`
umgeht den Modellpfad nur bewusst und schreibt den Grund in `job.json`. Die
Grenze gehört dazu und wird nicht beschönigt: ein externer Slot erzeugt keinen
Modellaufruf, keinen `CONTRACT:`-Block und keinen `distill`-Report, und der
Lauf erscheint nicht im Run-Manifest der Runtime. Das Board ist trotzdem
verbindlich: ohne Claim kein Start, ohne Ergebnis kein `DONE`.

## Reihenfolge, die nicht verhandelbar ist

1. Board vollständig lesen, dann claimen; niemals mit einem Chat-Text beginnen.
2. Arbeit im eigenen Dateibereich; fremde Dateien sind ein Blocker, kein Vorschlag.
3. Ergebnis, Belege und offene Fragen in die eigene Taskdatei schreiben.
4. `REVIEW` setzen, Slot freigeben, dem Orchestrator die Entscheidung lassen.
5. Builds, Tests und Preflight macht ausschließlich der Main-Agent.
