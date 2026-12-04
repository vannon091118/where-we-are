# Arbeitsablauf

0. Laeuft eine Pipeline, wird nicht gewartet: Doku-Kontrolle, Repo-Pfad-Check, Ordner-Hierarchie und Hygiene statisch gegen den Baum pruefen und korrigieren, die README ohne Technik auf den Projektstand ziehen. Ohne Bedarf genau ein kleiner, abgegrenzter Scope. Die eigentliche Arbeit ist der Distill-Report des Laufs. Die Runtime arbeitet ereignisgesteuert: kein Polling, kein `sleep`, keine wiederholten Echos, keine Timeout-Steuerung. Slot B belegt eine freie Kapazitaet nur bei anstehender Review; Hygiene und Fallback laufen nach dem letzten Hauptjob ausserhalb der Worker-Grenze (`AGENT_MAX_WORKERS`, Default 2). Aufgaben und Claims stehen im Agent Board unter `.agents_factory/board/tasks/`; `make board-check` prueft den Statusfluss. Der Bericht steht im Run unter `nebenbahn/`.

## Ohne Modellschluessel (Stand 2026-12-04)

Fehlen `AGENT_BASE_URL`/`AGENT_KEYS`, oder scheitert der Modellspawn, besetzt
der Main-Agent die sechs Slots mit dem eingebauten Spawn-Werkzeug der
Host-Umgebung. Der Slot laeuft durch dieselbe Buchfuehrung: Claim und
Statuswechsel ueber das Board, Lauf-Ordner unter `artifacts/agents/runs/builtin-*`
mit `job.json` (`modus: "builtin"`), `meta.json`, `result.md`, `exit.json`.

    node .agents_factory/ci/extern.mjs --start --id T-28 --slot 6 --agent editor
    node .agents_factory/ci/extern.mjs --ende --run builtin-20261204T184124-s6 --ergebnis "..."

`--status` listet die externen Laeufe. `--start` verweigert den Lauf, solange
ein Modellschluessel gesetzt ist; der Modellpfad ist dann zustaendig, und nur
bewusst kommt `--erzwingen` dazu. Grenze: kein Modellaufruf, kein
`CONTRACT:`-Block, kein `distill`, keine Modell-Bewertung — der Slot arbeitet,
aber das Modellurteil fehlt. Regel 0a bleibt gewahrt, weil der Main-Agent den
Slot vergibt und der Agent weder Prozess noch Agent startet; Regel 0d bleibt
gewahrt, weil deterministische Pruefungen vorgehen.

1. Vertrag und Owner lesen. Einen, nicht vierzig.
2. Preflight. Blockade zuerst beseitigen.
3. Änderung am Owner-Dokument und an `content/`, wenn sich eine Zahl ändert.
4. Inventar, Katalog und String-Matrix nur mitziehen, wenn sich Schnittstelle oder Text wirklich ändern.
5. Preflight erneut.
6. Diff, Zeilen, Belege nennen. Auf Freigabe warten. Den Distill-Report quittieren, bevor Git schreibt: Checkliste abhaken oder `pipeline --quittieren T-001,T-002`; `Last run` setzt der Finalizer erst danach.

Keine parallelen Umbauten an demselben Zustand. Die Phasenreihenfolge hat eine Datei. Wer eine zweite anlegt, hat die Arbeit nicht verstanden.

## Hook-Modell (Stand 2026-12-02)

Die kanonische Quelle `.agents_factory/ci/hooks-quelle.mjs` schreibt **eine**
Hook-Gruppe pro Phase mit Matcher `*`. Der Harness startet PreToolUse und
PostToolUse als getrennte Kommandos; pro Edit sind daher **2 Prozesse** (1x
before, 1x after) die strukturelle Untergrenze. `0 Hook-Prozesse` ist mit
diesem Hook-Modell nicht erreichbar, ohne die Hooks in den Harness-Prozess zu
verlagern. Messung aus `hooks-e2e.mjs`: `HOOK-GRUPPEN pre=1 post=1
pro_edit=2`; ein simulierter Edit startet zwei getrennte PIDs (`HOOK-PROZESSE
pro_edit=2 pids=2`). Der Dispatcher entscheidet anhand des Payloads, ob Bash-, Datei-
oder sonstiger Aufruf; es gibt keine ueberlappenden Datei-Matcher mehr.

## Review-Kette (Stand 2026-12-02)

Jede Dateiaenderung erzeugt ueber den After-Hook einen Queue-Eintrag. Der Hook
startet keinen Review-Prozess; ohne Scheduler arbeitet `pipeline.mjs --review`
die Queue in genau einem expliziten Prozess ab. Mit laufender Pipeline
uebernimmt Slot B die Queue, aber nur wenn wirklich eine Review-Anfrage vorliegt.
Der Reviewer liefert den
Vertrag `factory.review/v1` (Schema, Request, Datei, Content-, Diff- und
Kriterien-Hash, Urteil, Findings, Reviewer-Identitaet); Texttreffer nach
GO/NO_GO gibt es nicht. Ein GO gilt nur fuer den gespeicherten Hash einer Datei.
NO_GO erzeugt Blocker und Fix-Aufgabe; freigegeben wird nur mit neuem GO auf
dem korrigierten Stand und abgehakter Aufgabe. Checkpoints, Blocker und Fixes
liegen standardmaessig unter `.agents_factory/state/reviews`, der aktive Request
in `.agents_factory/state/request.json` (beide sind Laufzeitpfade: sie entstehen
beim ersten Review und stehen nicht im Baum). `AGENT_STATE_DIR` verschiebt diesen
State vollstaendig; der Pfad wird in `statePfade()` **bei jedem Zugriff** aus
der Umgebung gelesen, nicht beim Import eingefroren. Damit koennen Tests die
Variable auch nach dem Import setzen; `test/state-basis.mjs` belegt das. Ein Job ohne Lease ist `WAITING_FOR_EVENT`; bei aktiven Jobs wird nach
deren Exit erneut geprueft. Bleibt kein Job aktiv und keine Lease frei, endet er
mit exit 97, nicht durch Polling oder Timeout. Slot B reserviert vor den
Hauptjobs nur fuer Review; ohne Review bleibt der Platz frei.
`naechsteNebenarbeit()` waehlt fuer den Nachlauf Hygiene vor Fallback. Berichte
und stdout/stderr liegen unter `nebenbahn/` im Run-Ordner.

## Checkpoint und Quarantaene (Stand 2026-12-02)

`Status.1` entsteht nur beim ersten echten Modellaufruf (`llm.mjs`), nicht beim
blossen Anlegen oder Finalisieren eines Laufs. Ein Lauf ohne Modellstart oeffnet
also keinen Checkpoint und gibt auch nichts frei.

- `pipeline --quittieren T-001,T-002` setzt ausschliesslich die genannten Haken
  im Distill-Report. Der normalisierte Report-Hash bleibt unveraendert; fehlt
  eine ID, bricht der Befehl ab.
- `pipeline --quarantaene <run> --grund "..."` verschiebt `Status.1` und die
  Laufdaten nach `.agents_factory/agent_result/evidence/<run>-quarantaene/`,
  schreibt `quarantaene.json` mit Grund, Zeitpunkt und Entscheider und gibt den
  Request-State frei; die Inbox bleibt unangetastet. Ein Abbruch nach dem
  Run-Move ist wiederholbar: der Evidence-Record existiert vor dem Move, ein
  erneuter Aufruf erkennt den halbfertigen Zustand. `COMMIT.OK` wird entfernt;
  Git bleibt gesperrt, der Lauf zaehlt nicht als
  abgeschlossen und `Last run` bleibt unveraendert.
- `pipeline --status` zeigt `CHECKPOINT`, `GIT` und die Zahl der Evidence-
  Ordner. Ein offener Checkpoint ist damit sichtbar, ohne in die Konsole zu
  greifen.
