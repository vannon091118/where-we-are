WERKBANK .agents_factory
========================

Rollen, die Freebuff nicht als Sub-Agent anbietet, laufen hier unabhaengig:
lokal, im Hintergrund oder als CI-Matrix. Fuer Pruefungen von Datenlieferung,
Contracts, Status und Metadaten werden deterministische Stubs/Mocks oder
granulare Checks benutzt; der echte NVIDIA-Endpunkt ist der Abnahmefall, nicht
der Standardtest. Die Rollen schreiben nicht in den Baum: sie lesen, suchen,
pruefen und berichten. Basher, Preflight, Gate und Test-Agent fuehren echte
Befehle nur mit ausdruecklicher Main-Freigabe aus; der Basher darf dann bauen
(make) und mehrere gezielte Laeufe kombinieren, aber keine Schreibbefehle,
Umleitungen oder Secret-Pfade. Die Runtime bleibt der einzige Orchestrator.

Pflicht-Pipeline
----------------
Die fuenf Schritte und die Pflicht, Agenten ohne Aufforderung zu nutzen,
stehen in AGENTS.md (Pipeline-Pflicht). Diese Datei beschreibt nur die
Mechanik: `pipeline.mjs --zyklus "<Aufgabe>"` legt den Standardzyklus an
(harvest, reason, editor; static-analyst und crosscheck parallel) und die
Runtime haengt `distill` als letzten Job an.

Die Runtime haengt distill automatisch an, sobald alle anderen Jobs eines
Laufs mit mindestens einem llm-Job beendet sind, auch mit Fehlern. Er bekommt
jedes result.md mit Status und Exit im Auftrag, loest Widersprueche auf und
schreibt den Report, der fuer den Main-Agent ohne Luecke ist. Der Job traegt
`quellen` mit allen Job-Nummern; `dependsOn` bleibt leer, damit der Report
auch nach Fehlern entsteht. Reine
check-Laeufe (Gate, CI) bleiben modellfrei. Ein Plan enthaelt keinen eigenen
distill; Handoffs duerfen ihn nicht anfordern.

Waehrend der Lauf laeuft, wartet der Main-Agent nicht und pollt nicht: er
prueft Doku, Pfade, Ordner-Hierarchie und Hygiene statisch am Baum, zieht die
README ohne Technik auf den Projektstand und arbeitet sonst genau einen
kleinen, abgegrenzten Scope. Die eigentliche Arbeit ist der Distill-Report;
verbindlich steht die Regel oben in AGENTS.md.

Workflow-Checkpoint
--------------------
Ein Modelllauf schliesst nicht mehr ab, nur weil der letzte Job fertig ist.
Drei Root-Artefakte halten den Zustand, die Hooks setzen ihn durch:

| Datei | Ablage | Bedeutung |
|---|---|---|
| `Status.0` | versioniert im Root | Ausgangszustand, wird nie veraendert |
| `Status.1` | lokal, gitignored | entsteht beim ersten Modellaufruf oder beim Oeffnen des Checkpoints, hat Vorrang |
| `COMMIT.OK` | lokal, gitignored, 0 Byte | Freigabe fuer Git-Schreibzugriffe |

Erlaubt ist nur: `Status.0` da, `Status.1` weg, `COMMIT.OK` vorhanden und leer.
Alles andere sperrt. `llm.mjs` legt `Status.1` atomar mit `wx` an und entfernt
die alte Freigabe; nur der erste Uebergang zaehlt, parallele Jobs sehen EEXIST.
Der `daemon()` beginnt mit einem Root-Scan der drei Marker und blockiert dabei
nie: die Sperre tragen `pre-commit`, `pre-push` und `pre-merge-commit`,
`post-merge` entfernt die Freigabe. `run.mjs --init` legt die Hooks unter
`.agents_factory/hooks` an und setzt `core.hooksPath`; `doctor.mjs` meldet den
Stand, ohne etwas zu aendern.

Der Distill-Report traegt eine TODO-Liste mit stabilen IDs. `finalisiere()`
legt beim ersten Durchlauf Bestand und SHA-256 der normalisierten Aufgabenliste
im Manifest ab (`checkpoint`) und gibt nicht frei. Der Main-Agent liest den
Report, arbeitet die Punkte ab und setzt die Haken selbst auf `[x]`; `--resume`
prueft IDs, Texte und Haken gegen den Bestand. Erst dann entfernt der Finalizer
`Status.1`, legt `COMMIT.OK` als leere Datei an, setzt `Last run` genau einmal
und archiviert. Solange der Checkpoint offen ist, laufen keine Folgelaeufe,
kein `Last run`, keine Archivierung. Ein fehlender oder fehlgeschlagener
Distill-Report gibt nie frei; `completed_with_errors` schliesst nach quittiertem
Report regulaer ab. Reine check-Laeufe ohne Modellarbeit behalten ihren Ablauf.

Ein frischer Klon hat keine Freigabe: `run.mjs --init` legt `COMMIT.OK` leer an,
solange kein `Status.1` liegt. Scheitert der Distill oder liefert er keine
Checkliste, startet `--resume` den Job erneut, genau ein Versuch pro Aufruf;
eine blosse Plan-Einreichung loest keinen Modellaufruf aus. Erst ein gueltiger,
quittierter Report schliesst den Lauf. Ein Plan mit unbekanntem Modus wird abgelehnt, damit kein
Lauf das Gate ueberspringt.

Geprueft am 01.12.2026 mit 27 Modulpruefungen (Zustandstabelle, atomarer
Uebergang, Hash bei Haken/Text/Luecke, Hook-CLI) und 36 End-to-End-Pruefungen
gegen einen lokalen Stub (fehlender Distill, Report ohne Checkliste,
Wiederholung per `--resume`, offener Checkpoint, veraenderte und halb
quittierte Liste, Freigabe, Archivierung, abgelehnter Plan-Modus). Die Testskripte lagen ausserhalb
des Baums; ein echter Modellaufruf war dafuer nicht noetig.

1M-Kontext
----------
Das 120B-Thinking-Modell liest betroffene Dateien vollstaendig und verdichtet
selbst: zurueck kommt nur, was der Auftraggeber braucht, mit Pfad:Zeile.
Der Main-Agent muss die Dateien dafuer nicht selbst oeffnen. Jeder Lauf ist
einmalig, endet mit seinem Ergebnis und setzt die Vorlage zurueck; Schluessel
liegen in .agents_factory/.env und rotieren bei 429.

Was Freebuff selbst kann, wird hier nicht nachgebaut
----------------------------------------------------
- Reviewer und Audit: freebuff_auditor (nativ).
- Websuche und Recherche im Netz: researcher_web, web_search, read_url (nativ).
- Denken, Planen und Editieren am Baum: der Root-Agent.

Die Werkbank deckt die fehlenden Spawn-Rollen ab: Kontextsammler, Denker,
Code-Recherche, Editor (nur Diff-Vorschlag), Dateifinder, Basher, Code-Sucher,
Preflight und Gate.

Rollen-Matrix
-------------
| Rolle           | Zweck                                                        | Werkzeuge                          |
|-----------------|--------------------------------------------------------------|------------------------------------|
| harvest         | sammelt Aufgabenkontext und bindende Vertraege               | list_dir, read_file, search_code   |
| kontext         | liefert die Karte eines Bereichs samt bindenden Vertraegen   | list_dir, read_file, search_code   |
| file-picker     | ordnet eine Aufgabe Dateien zu, mit Grund und Risiko         | list_dir, search_code, read_file   |
| code-searcher   | findet Stellen zu einem Muster, ohne Bewertung               | search_code, read_file             |
| code-researcher | beantwortet eine Code-Frage mit Pfad:Zeile als Beleg         | search_code, read_file             |
| static-analyst  | analysiert Code ohne Ausfuehrung, mit Belegpfaden            | read_file, search_code, list_dir   |
| export-mapper   | inventarisiert oeffentliche Exports und Signaturen           | read_file, search_code, list_dir   |
| function-mapper | zeichnet einen begrenzten, belegten Funktionsgraphen         | read_file, search_code, list_dir   |
| reason          | erstellt ein ausfuehrbares Arbeitspaket                      | list_dir, read_file, search_code   |
| thinker         | zerlegt eine Frage, nennt Belege und Abbruchkriterien        | keine                              |
| crosscheck      | prueft ein Ergebnis adversarial gegen Belege                 | read_file, search_code, list_dir   |
| evil-twin       | formuliert den staerksten Gegenentwurf                       | read_file, search_code, list_dir   |
| red-team        | sucht Angriffs- und Missbrauchspfade                         | read_file, search_code, list_dir   |
| synthesize      | fuehrt Quellen konfliktbewusst zusammen                      | read_file, search_code, list_dir   |
| harden          | schaerft Abnahmekriterien und Grenzen                        | read_file, search_code, list_dir   |
| compress        | verdichtet ohne Entscheidungsverlust                         | read_file, search_code, list_dir   |
| publish         | erzeugt ein pruefbares Veroeffentlichungspaket               | read_file, search_code, list_dir   |
| editor          | schlaegt einen Unified-Diff vor, schreibt ihn nicht          | read_file, search_code, list_dir   |
| basher          | beweist Builds/Tests mit Freigabe und Exit-Codes              | run_command                        |
| test-agent      | fuehrt gezielte Tests mit Freigabe aus, belegt Exit-Code/Log | run_command, read_file, search_code|
| gate            | fuehrt eine benannte Abnahme aus und berichtet PASS/FAIL     | run_command                        |
| post-commit     | analysiert Kompression/Hooks nach Git-Commit, liest-rollup.md, gibt Verbesserungsempfehlungen read-only         | read_file, search_code, list_dir   |
| distill         | schreibt den lueckenlosen Abschlussreport aller Jobs         | read_file, search_code, list_dir   |

Skills und Vertraege
--------------------
Jede Rolle beginnt mit `SKILLS: pfad1, pfad2`, danach folgen vier Kopfzeilen:
`HANDOFF: ja|nein`, `ZIEL: alle|<zielrollen>` (Pflicht bei `ja`),
`ZIELBAR: ja|nein` und `WERKZEUGE: <liste|keine>`.
`ZIEL: alle` loest zu jedem empfangsfaehigen Ziel (ZIELBAR) einschliesslich der
eigenen Rolle auf; `alle` gemischt mit Namen ist ein Fehler. Senderecht und
Empfangsrecht sind unabhaengig: `publish` traegt `HANDOFF: nein` + `ZIELBAR: ja`,
`post-commit` `HANDOFF: ja` + `ZIELBAR: nein`. Fehlt `ZIELBAR`, gilt `HANDOFF`.
Rollen, Ziele und Werkzeugrechte kommen ausschliesslich aus diesen Dateien
(`ci/rollen.mjs`, `ci/tools.mjs`); `ci/rollen-check.mjs` prueft sie im Gate und
endet mit Exit 1, wenn eine Kopfzeile fehlt oder ein Ziel keine Rollendatei hat.
Die Rollendatei enthaelt ausserdem `{{"Skillinhalt"}}`.
Die Runtime liest die genannten Dateien, entfernt die `SKILLS:`-Zeile und
setzt den vollstaendigen Skillinhalt direkt an die Platzhalterstelle. Der
Agent waehlt keine Skills und liest keine Skillpfade nach; Einzelaufruf und
Pipeline benutzen denselben Rollenprompt und dieselbe Injektion.

Jeder llm-Job muss als letzten Block `CONTRACT:` mit einem ```json-Objekt
abschliessen: `role`, `status`, `summary`, `evidence`. Die Runtime prueft
Pflichtfelder, Typen, Status und Rollenbindung gegen `.agents_factory/contracts/output.json`.
Bei einem Formatfehler gibt es genau einen Korrekturversuch mit demselben
Rollenprompt, Skill und Handoff-Kontext. Bleibt die Ausgabe ungueltig, endet
der Job mit Exit 95; ein gueltiger, aber nicht erfolgreicher Status endet mit
Exit 96. Es gibt keinen stillen Erfolg. Check-Jobs erzeugen einen deterministischen
CONTRACT (Status `complete` bei Exit 0, sonst `blocked`); die Runtime prueft
auch ihn, fuehrt aber keinen Modell-Korrekturversuch aus.

Die Werkbank haengt nicht an Freebuff: Rollen, Runner und CI liegen
vollstaendig in .agents_factory und laufen mit Node und NVIDIA-Keys. Spielcode,
Governance und Vertraege werden nur gelesen, nie geaendert.

Einrichten: nur .env ausfuellen
-------------------------------
1. Vorlage kopieren und fuellen:

   cp .agents_factory/.env.example .agents_factory/.env

   Eine Quelle genuegt: AGENT_KEYS (Liste), AGENT_KEYS_FILE (Pfad zu einer
   Notizdatei mit NVIDIA-Tokens, Praefix nvapi) oder NVIDIA_API_KEY. Bestehende
   Umgebungsvariablen haben Vorrang, leere Werte werden ignoriert.

2. Umgebung pruefen:

   node .agents_factory/ci/doctor.mjs
   node .agents_factory/ci/doctor.mjs --ping

   Der Doctor zeigt Node-Version, .env-Status, Anzahl der Schluessel, Modell
   und Basis-URL. Er gibt nie einen Schluesselwert aus. --ping macht genau
   einen Aufruf und meldet nur den HTTP-Status.

3. Auftragsvorlagen anlegen (einmalig, ergaenzt fehlende Felder):

   node .agents_factory/ci/run.mjs --init

.gitignore schliesst .agents_factory/.env aus; eingecheckt wird nur .env.example.

Auftrag stellen
---------------
Jede Rolle hat eine Vorlage unter .agents_factory/jobs/<rolle>.json mit leeren Feldern.
Felder fuellen, dann starten:

   node .agents_factory/ci/run.mjs --role file-picker
   node .agents_factory/ci/run.mjs --role basher --set befehl="ls scripts"

Vor jedem Start steht die Board-Grenze: run.mjs verweigert einen Lauf, wenn
keine Aufgabe dieser Rolle den Status CLAIMED oder IN_PROGRESS hat, und
schreibt die Board-ID in job.json und meta.json. Erst
`node .agents_factory/ci/board.mjs --id T-01 --claim --agent X --slot 1`,
dann starten. Trockenlaeufe (--mode dry) schreiben nichts und bleiben frei.
`--backend llm` ist der einzige lauffaehige Weg; `--backend freebuff` blockt
mit Exit 2, weil im Baum weder CLI noch Aufrufvertrag (Prompt, exit.json,
result.md) existiert. Die Grenze selbst prueft
`node .agents_factory/ci/board-gate.mjs --self-test` im Preflight.

Der Abschluss gehoert zum Lauf: llm.mjs schreibt nach einem erfolgreichen
Durchlauf Status REVIEW, ergebnis und den Beleg artifacts/agents/runs/<id> in
die Aufgabe, geht nur ueber erlaubte Uebergaenge (CLAIMED -> IN_PROGRESS ->
REVIEW) und loescht den Claim. Ohne Run-Ordner, ohne Ergebnis oder ohne
AGENT_BOARD_ID endet der Lauf mit Exit 2 und `BOARD: BLOCK`. Board-Regeln
liegen einmal in ci/board-regeln.mjs; board.mjs und board-gate.mjs lesen
dieselbe Tabelle. `board.mjs --pruefen --root <dir>` prueft eine andere Ablage
(der Selbsttest nutzt das fuer ein echtes Pruefboard).

Ablauf: Ein direkter `run.mjs --role`-Aufruf fuer llm oder check wird als
Ein-Job-Plan an die Runtime uebergeben; die Runtime validiert, startet den
Job und schreibt den kanonischen Satz. Der Aufruf kehrt sofort zurueck; er
wartet nicht auf Modell, Exit oder einen Timeout. Den Abschluss erkennst du
an `exit.json`, dem Manifest und an der automatisch aktualisierten
`Last run`-ID in AGENTS.md. Die Pipeline startet ihre Jobs mit einem Payload
ueber denselben run.mjs-Pfad; Prompt und Rohlog liegen unter
artifacts/agents/runs/<id>/. Der direkte Aufruf veraendert die Vorlage nicht;
Plan- und Submit-Aufrufe arbeiten mit ihrer eigenen Plandatei.

Prozessgrenze (zwingend)
-------------------------
Agenten duerfen das Terminal nur fuer read-only Inspektion nutzen. Tests,
Testrunner, Builds, Skripte, Hintergrundprozesse und eigenmaechtige
Prozessstarts sind verboten, solange der Main-Agent sie nicht ausdruecklich
freigibt. Die Runtime prueft das technisch im Werkzeug run_command; ein Prompt
allein genuegt nicht.

   Plan:  "freigaben": ["tests", "scripts"]   # je Job, nur Main-Plan
   Direkt: node .agents_factory/ci/run.mjs --role test-agent --freigabe tests,scripts

Ohne Freigabe blockiert die Runtime Test-, Build- und Skriptbefehle sowie
Hintergrundprozesse. Reine Leseoperationen (ls, grep, git status, sed -n,
read_file) bleiben erlaubt. Handoffs duerfen weder `check` noch `freigaben`
anfordern und erben keine Freigabe; `check` ist nur aus einem Main-Plan oder
direkten Main-Aufruf erlaubt. Jeder Job dokumentiert `freigaben` in job.json
und meta.json; fehlende Liste bedeutet keine Freigabe.

Modi
----
- llm:  Standard. Agentenschleife gegen NVIDIA mit der Werkzeugliste der Rolle.
- dry:  Prompt rendern, nichts ausfuehren.
- check: festes Skript ausfuehren; braucht das Feld befehl (basher, gate) und ist nur dem Main-Agenten erlaubt.

Ohne Modellschluessel: externe Slots
------------------------------------
Fehlen `AGENT_BASE_URL`/`AGENT_KEYS` (oder scheitert der Modellspawn), besetzt
der Main-Agent die sechs Slots mit dem eingebauten Spawn-Werkzeug seiner
Host-Umgebung. Der Slot bekommt dieselbe Buchfuehrung wie ein Modelljob: Claim
und Statuswechsel laufen ueber dasselbe Board, der Lauf bekommt einen Ordner
unter `artifacts/agents/runs/builtin-*` mit `job.json` (`modus: "builtin"`),
`meta.json`, `result.md` und `exit.json`.

   node .agents_factory/ci/extern.mjs --start --id T-28 --slot 6 --agent editor
   node .agents_factory/ci/extern.mjs --ende --run builtin-20261204T184124-s6 --ergebnis "..."
   node .agents_factory/ci/extern.mjs --status

`--start` verweigert den Lauf, solange ein Modellschluessel gesetzt ist; der
Modellpfad ist dann zustaendig. Nur wenn er bewusst umgangen wird, kommt
`--erzwingen` dazu. Grenze des Verfahrens, ausdruecklich: kein Modellaufruf,
kein `CONTRACT:`-Block, kein `distill`, keine Modell-Bewertung. Es ersetzt den
Modellpfad nicht, es haelt die sechs Slots arbeitsfaehig und das Board ehrlich.
Regel 0a bleibt gewahrt, weil der Main-Agent den Slot vergibt und der Agent
keinen Prozess und keinen weiteren Agenten startet; Regel 0d bleibt gewahrt,
weil auch hier zuerst deterministisch geprueft wird.

Modellschluessel eintragen
--------------------------
Braucht die Factory einen Schluessel (Modellpfad, Review, Distill), wird
`bash scripts/key-eintragen.sh` gestartet. Das Skript fragt die Eingabe ohne
Echo ab, nimmt mehrere Schluessel durch Komma getrennt (Leerzeichen und
Semikolon gelten ebenfalls) und schreibt ausschliesslich `AGENT_KEYS` in
`.agents_factory/.env` (gitignored, `chmod 600`); andere Zeilen der Datei
bleiben erhalten. Der Wert erscheint weder im Terminal noch im Verlauf und
wird nicht committet. Danach meldet `node .agents_factory/ci/doctor.mjs`
`SCHLUESSEL=<n>`; `AGENT_BASE_URL` und `AGENT_MODEL` sind bereits als Default
im Doctor hinterlegt. Ein leerer Aufruf oder unerwartete Zeichen enden mit
Exit 1, ohne dass eine Datei geschrieben wird.

Pruefstrategie (mock/granular zuerst)
------------------------------------
Ein echter Modelllauf ist die Ausnahme. Fuer Datenlieferung, Output-Contracts,
Handoff-Validierung, Status, Archiv/ID-Konsistenz und Metadaten gilt:

1. `node --check` fuer alle `.agents_factory/ci/*.mjs`.
2. Guard-Matrix: verbotene Tests/Builds/Skripte ohne Freigabe blocken,
   freigegebene Test- und Build-Wege erlauben.
3. Contract-Parser mit gueltigem Block und mit einem `CONTRACT:`-Marker im
   Evidence-Text pruefen.
4. Manifest, `exit.json`, `meta.json`, `--status` und `AGENTS.md`-ID
   gegeneinander pruefen; kein Polling.
5. Nur wenn der Datenpfad selbst bewiesen werden muss: lokaler Stub ueber
   `AGENT_BASE_URL`/`AGENT_KEYS`, ein asynchroner Lauf, danach Stubdateien
   ausserhalb des Trees entfernen.

Ein echter Lauf ist nur fuer die End-to-End-Abnahme oder fuer einen Fehler
noetig, der mit Mock nicht reproduzierbar ist. Dann genau ein Lauf; kein
Serienlauf, kein Warten auf Zeitfenster.

Ergebnisse und Pollen
---------------------
Ergebnisse liegen kanonisch unter
.agents_factory/agent_result/<run>/jobs/<nr>/{job.json,result.md,run.log,exit.json,meta.json}.
Ein Run mit genau einem Job liegt flach direkt unter
.agents_factory/agent_result/<run>/{job.json,result.md,run.log,exit.json,meta.json}
plus manifest.json und request.json; ein verschachteltes jobs/001 gibt es
dafuer nicht. Mehr-Job-Runs behalten einen Unterordner je Job. `job.json` ist
der aufgeloeste Auftrag mit Rolle, Skills und Contract-Pfad, `result.md` das
Ergebnis, `run.log` das vollstaendige Protokoll (Prompt, Antworten,
Werkzeugaufrufe und -ausgaben), `exit.json` Exit und Contract-Pruefung,
`meta.json` Rolle, Modus, Skills, Freigaben, Contract, Herkunft, Kette und Startzeit. Nach einer Formatkorrektur bleibt die vollstaendige Analyse in
`result.md` erhalten; der korrigierte Contract wird angehaengt. Direkte Einzelaufrufe laufen ebenfalls ueber die Runtime und
landen in einem Run unter `<run>/`. Laufdaten
(Prompt, Rohlog, PID) stehen unter artifacts/agents/runs/<id>/ und sind
gitignored. Check-Laeufe (basher, gate) veroeffentlichen Exit-Code
und Protokoll ebenfalls. Ein Fehllauf laesst das letzte gute Ergebnis
unangetastet; die 24-h-Loeschroutine existiert nicht mehr.

   node .agents_factory/ci/run.mjs --role kontext --set auftrag="..." &
   node .agents_factory/ci/poll.mjs                  # Tabelle aller Laeufe
   node .agents_factory/ci/poll.mjs --id <id> --tail 60
   tail -f artifacts/agents/runs/<id>/run.log
   cat artifacts/agents/runs/<id>/exit.json

exit.json erscheint erst am Ende; sein Fehlen heisst: laeuft noch oder wurde
abgebrochen. run.mjs schreibt pid.json; die Runtime beobachtet den
Prozess-Exit, nicht eine Frist. Es gibt keine kuenstlichen Timeouts und kein
Terminal-Warten auf einen Job.

Context Factory (dynamische Kette)
----------------------------------
   node .agents_factory/ci/factory.mjs --task "..." --size klein
   node .agents_factory/ci/factory.mjs --task "..." --stages 5

Die Factory waehlt die Stufen nach Auftrag: klein zwei (harvest, reason),
gross sieben (harvest, reason, crosscheck, synthesize, harden, compress,
publish); --stages 2..100 verlaengert die Kette in Runden aus crosscheck,
synthesize, harden, compress, publish. Die automatische Wahl ist eine
Signalheuristik (Architektur/Entscheidung/Risiko oder lange Aufgabe -> gross),
keine feste Matrix; --size und --stages sind verbindlich. Jede Stufe
ist ein eigener Job mit dependsOn auf die vorherige; Platzhalter {{job:001}}
werden vor dem Start durch das Ergebnis des Jobs ersetzt. compress und publish
stehen als eigene Rollen bereit, wenn ein Paket verdichtet oder veroeffentlicht
werden soll. Es gibt keine feste Matrix und keine Token-Obergrenze.

Rollen der Factory: harvest, reason, crosscheck, synthesize, harden, compress,
publish. Sie lesen nur und schreiben nichts in den Baum. Spezialisten wie
static-analyst, export-mapper, function-mapper, evil-twin, red-team und
test-agent lassen sich in jedem Plan frei mit ihnen kombinieren.

Pipeline (async, Inbox, Worker bis AGENT_MAX_WORKERS)
------------------------------------
   node .agents_factory/ci/pipeline.mjs --submit plan.json    # sofort zurueck
   node .agents_factory/ci/pipeline.mjs --status
   node .agents_factory/ci/pipeline.mjs --resume
   node .agents_factory/ci/pipeline.mjs --plan plan.json      # asynchron, kein Warten

--submit und --plan legen den Auftrag als JSON in .agents_factory/inbox/, starten
bei Bedarf den Daemon und kehren sofort zurueck. Der Daemon entnimmt die
aelteste Datei, schreibt `request.json` in den Run-Ordner, loescht die Queue-Datei
und verarbeitet die Auftraege nacheinander; nach Abarbeitung ist `inbox/` leer.
Der Ordner ist gitignored und wird bei Bedarf neu angelegt. Der Daemon haelt das
Lock-Verzeichnis .agents_factory/runtime.lock und startet hoechstens
AGENT_MAX_WORKERS Worker (Default 2). Mehr Worker als Key-Leases
(.agents_factory/keys/key-<n>.lock) helfen nicht: job-runtime.mjs vergibt nur
min(Schluessel, AGENT_MAX_WORKERS) echte Plaetze, der Rest wird
WAITING_FOR_EVENT mit exit 97. Sechs Modellslots brauchen also
AGENT_MAX_WORKERS=6 UND sechs Schluessel.
Jeder Worker bekommt eine exklusive Key-Lease
(.agents_factory/keys/key-<n>.lock, AGENT_KEY_INDEX). Die Runtime wartet auf
Job-Ereignisse, nicht auf Zeit: kein sleep, kein Polling, keine Watch-Loops.
Ein Job ohne freie Lease bleibt offen und wird beim naechsten abgeschlossenen
Job erneut geprueft. Bleibt gar kein Job aktiv, meldet die Runtime ihn als
blockiert (exit 97), statt still zu warten. Ein Job endet durch seinen
Prozess-Exit (AGENT_SYNC), und der Scheduler laeuft auf `Promise.race` ueber
die aktiven Jobs.

Slot B (produktive Nebenarbeit)
--------------------------------
Solange ein Platz der Worker-Grenze frei ist, belegt die Runtime ihn mit
Nebenarbeit: zuerst eine anstehende Review-Anfrage, sonst die Hygiene-Pruefung.
Die Hygiene prueft Markdown-Links und genannte Pfade in README, AGENTS, CLAUDE
und docs/** und schreibt den Bericht nach <run>/nebenbahn/hygiene.md. Sie
zaehlt gegen dieselbe Grenze wie die Hauptjobs, startet keinen Agenten ueber
die Grenze und laeuft hoechstens einmal je Run (`nebenbahn` im Manifest).
Feste Fristen, Wiederholungs-Echos und Statusabfragen als Warteersatz sind
verboten; der Fortschritt haengt an Ereignissen.

Agent Board (Aufgaben, Claims, Statusfluss)
--------------------------------------------
   node .agents_factory/ci/board.mjs --liste        # ganzes Board als Tabelle
   node .agents_factory/ci/board.mjs --pruefen      # Invarianten, Exit 1 bei Fehler
   node .agents_factory/ci/board.mjs --id T-01 --claim --agent <rolle> --slot 1
   node .agents_factory/ci/board.mjs --id T-01 --set --status IN_PROGRESS --fortschritt "..."
   node .agents_factory/ci/board.mjs --id T-01 --set --status REVIEW --ergebnis "..." --beleg "<kommando> => Exit 0"
   node .agents_factory/ci/board.mjs --id T-01 --frei [--force]

Je Task eine Datei unter `.agents_factory/board/tasks/T-NN.json`, geschrieben
ueber Temp-Datei plus `renameSync`; Claims liegen als `board/claims/T-NN.lock`
und sind Laufzeitzustand (gitignored). Ein Claim gilt durch Existenz, nicht
ueber die PID: Host-Agenten haben keine dauerhafte Prozess-ID. Die PID
entscheidet nur, ob ein fremder Claim mit `--force` geraeumt werden darf.
Der Statusfluss ist `QUEUED -> CLAIMED -> IN_PROGRESS -> REVIEW -> DONE` plus
`BLOCKED`, `FAILED`, `NEEDS_ORCHESTRATOR`; `REVIEW` gibt den Slot frei, `DONE`
setzt der Orchestrator. `make board-check` faehrt `--pruefen`.

Ein Plan ist JSON: {"name":"...","jobs":[{"rolle":"basher","modus":"llm",
"felder":{"befehl":"..."},"freigaben":["tests","scripts"]}]}. Jede Rolle mit
Handoff-Recht darf eine Zeile
   HANDOFF {"rolle":"gate","modus":"llm","felder":{...},"kontext":"nur die benoetigten Belege und Einschraenkungen"}
schreiben. Handoffs duerfen keinen check-Modus und keine freigaben setzen;
sie erben keine Main-Freigabe. Die Runtime validiert Zielrolle, Modus, Pflichtfelder, Skills,
Kontexttyp, Tiefe (max 12), Job-Obergrenze (100) und Duplikate, bevor sie den
Folgeauftrag einreiht. Bei explizitem Handoff-Kontext wird nur dieser
uebergeben; ohne ihn das Vorgaenger-`result.md`. Das Manifest dokumentiert
`herkunft`, `dependsOn`, `kette`, `skills`, `contract` und verworfene
Handoffs. Agenten starten niemals selbst Prozesse und manipulieren keine
Queue.

Waehrend eines Laufs liegen Ergebnisse unter
.agents_factory/agent_result/<run>/jobs/<nr>/{job.json,result.md,run.log,exit.json,meta.json}.
Nach dem Finalizer verschiebt die Rotation den kompletten Run nach
.agents_factory/agent_result/jobs/<run>/; dort bleiben die letzten fuenf Runs
(AGENT_RESULT_KEEP, Default 5). Beim naechsten abgeschlossenen Run wird der
aelteste Archived Run geloescht. Aktive Runs bleiben unter <run>.
Der Finalizer setzt Last run in AGENTS.md genau einmal, nachdem Queue, Worker
und Handoffs leer sind: success oder completed_with_errors. Ein Absturz oder
offener Worker ist kein Abschluss; --resume beendet alte Prozesse und setzt
laufende Jobs erneut in die Queue. Last run ist das Commit-Signal, kein
Fortschrittszaehler (P0 in AGENTS.md).

CI-Matrix (ueber die Runtime)
----------------------------
   node .agents_factory/ci/ci.mjs --matrix ci/matrix.json --ci

ci.mjs startet keine Agenten mehr selbst: es schreibt die Matrix als Plan und
uebergibt sie der Runtime, die hoechstens AGENT_MAX_WORKERS Worker startet. Je Matrixlauf
entstehen plan.json und summary.json unter artifacts/agents/ci/; summary
enthaelt nach dem asynchronen Submit die Request-ID, nicht einen erwarteten
Run-Status. Die Job-Ergebnisse liegen bei Mehr-Job-Runs unter
.agents_factory/agent_result/<run>/jobs/, bei einem Ein-Job-Run direkt unter
.agents_factory/agent_result/<run>/; nach dem Finalizer unter
.agents_factory/agent_result/jobs/<run>/ (dort entsprechend flach). Es gibt keine
feste Run-Frist und keinen Timeout-Abbruch: der Finalizer wartet auf den
echten Prozess-Exit und setzt danach `Last run`. Run-Verzeichnisse werden
exklusiv angelegt und nie ueberschrieben; ein Daemon ohne Lock-Eigentum
schreibt nicht mehr. `ci.mjs` reicht den Plan nur ein und liefert `REQUEST`;
den Abschluss liest du anschliessend aus Status und Manifest.

Schluessel, Drosselung, Routing
-------------------------------
- Modell: nvidia/nemotron-3.5-super-vl-120b-a12b, Endpunkt
  https://integrate.api.nvidia.com/v1 (per /v1/models geprueft).
- Bis zu 32k Ausgabetokens, bei abgeschnittener Antwort waechst das Budget
  schrittweise bis 65k. AGENT_STEPS begrenzt die Werkzeugschritte (Standard 64); nach der Grenze folgt eine Zusammenfassung ohne Werkzeuge. Dateien werden vollstaendig gelesen (bis 2 MB je Datei), Suchausgaben bis 200k Zeichen; das Modell verdichtet selbst auf Pfad:Zeile.
- 401/403: sofort der naechste Schluessel.
- 429: kontrollierter Lease-Wechsel auf einen freien Schluessel; die eigene
  Lease wird freigegeben, belegte fremde Leases bleiben unangetastet.
- Netzfehler und 5xx: kurze Pause, dann naechster Schluessel, zwei Runden.
- 200 ohne content (nur reasoning): gilt als Fehlversuch und routet weiter.
- Sind alle Schluessel gescheitert: Exit 3 mit dem letzten Fehler, nie mit
  einem Schluesselwert.

Secrets
-------
- Schluessel stehen nur in .agents_factory/.env oder in der Umgebung, nie im Baum.
- run.log zeigt Schluessel nur als key#1, key#2, ... . Umgebungsabfragen
  (env, printenv, $AGENT_KEYS, process.env) und Secret-Pfade blockt der Guard.
- Agenten koennen .agents_factory/.env und .cloud-attachments nicht lesen: read_file,
  list_dir, search_code und der Befehlsschutz verweigern sie.
- .agents_factory/.gitignore haelt .env und lokale Laeufe aus dem Repository.
- Vor dem Veroeffentlichen: node .agents_factory/ci/pipeline.mjs --status und das
  Manifest des letzten Runs lesen.

Belege (01.12.2026)
-------------------
- Lokal im Archiv sind nur Runs 69-73 (die Rotation behaelt fuenf; agent_result/ ist gitignored). Alle frueheren Runs in dieser
  Liste sind historische Belege; `jobs/36` und `jobs/59` existieren nach
  der Retention nicht mehr.
- ECHT: Run 31 war eine kleine Factory (2 Stufen), beide Jobs Exit 0,
  success; der Lauf ist nach der 5er-Retention nicht mehr im Archiv.
- DIREKT-TEST: ein thinker-Lauf gegen einen lokalen Stub: erste Ausgabe ohne
  Vertrag, genau ein Korrekturversuch, zweite Ausgabe gueltig, Exit 0,
  Ergebnis kanonisch flach unter dem Run. Kein echter Modellbeleg.
- ECHT: Run 33, grosse Factory (7 Stufen), echte Modellantworten, Jobs
  001->007 alle ok mit dependsOn, publish-Paket im Jobordner, success,
  Last run 33, keine Key-Lease offen; nach der Retention nicht mehr im Archiv.
- ECHT: Run 34, kleine Factory (2 Stufen), kanonischer 5-Datei-Satz je Job,
  success, keine Key-Lease offen; nach der Retention nicht mehr im Archiv.
- STUB: Runs 20-30 (Rotation, Parallelitaet, Crash/Resume, Watchdog,
  2/5/7-Stufen-Ketten) sind ausdruecklich Stub-Laeufe und keine Belege fuer
  externe Intelligenz.
- Run 19 ist ein alter, vor der Eigentumspruefung ueberschriebener Lauf und
  kein Beleg.
- CONTRACT-TEST: Run 35, ein thinker-Job, erste Ausgabe ohne Vertrag,
  genau ein Korrekturversuch, zweite Ausgabe gueltig, success,
  contract.versuche=2. Kein echter Modellbeleg.
- ABBRUCH: Run 36, function-mapper, Parent durch Nutzer unterbrochen;
  verwaister Kindprozess gestoppt, Exit 130, completed_with_errors,
  kein CONTRACT. Damals unter jobs/36, heute nicht mehr im Archiv; kein Erfolg.
- Rollen: file-picker, kontext, code-researcher, thinker, editor,
  code-searcher, basher, gate und preflight mit Exit 0 belegt; die neuen
  Spezialisten sind ueber Rollen, Skills und Jobvorlagen verdrahtet.
- ROUTE-TEST: Runs 37 und 39 starten einen Direktaufruf ueber die Runtime
  (Stub, kein echter Modellbeleg); Run 39 success mit kanonischem Satz.
  Run 38 scheiterte am nicht erreichbaren Stub (Exit 3, completed_with_errors).
- ECHT: Run 40, static-analyst, echte Modellantwort, Exit 0, success,
  Contract versuche=1, kanonischer 5-Datei-Satz; der Agent las die
  Vertragsdatei versehentlich unter contracts/output.json statt
  .agents_factory/contracts/output.json, was nur sein Belegpfad betrifft.
- ROUTE-CHECK: Run 41, basher check ueber den Direktaufruf, Exit 0,
  success, kanonischer 5-Datei-Satz; damals war der Check-Contract noch
  nicht aktiv (historischer Lauf, seit Run 58 gilt das Gegenteil).
- FLACH-TEST: Run 42, basher check ueber den Direktaufruf, Exit 0, success;
  die fuenf Jobdateien liegen direkt unter jobs/42, kein jobs/001.
- MEHR-JOB-TEST: Run 43, zwei basher-checks, success; die Jobs liegen
  getrennt unter jobs/43/jobs/001 und jobs/002.
- FLACH-TEST: Run 44, basher check, Exit 0, success; flache Ablage und
  Meta mit Skills/Startzeit erneut belegt.
- ECHT: Run 55, thinker -> harvest, beide Jobs ok, success; Zieljob mit
  eigenem Prompt/Skill, `herkunft=001`, `dependsOn=[001]`, `kette=[001]`,
  kurzem Handoff-Kontext, vollstaendigem `result.md` und Meta inklusive
  Freigaben. Der Ziel-Prompt enthaelt keine vollstaendige Vorgaengeranalyse.
- SPERRE: Run 51, test-agent, echte Runtime mit lokalem Modell-Stub; der
  Agent rief `npm test` auf, die Runtime blockierte mit
  `Test ohne Main-Freigabe`; `freigaben=[]` in Job und Meta. Kein Test lief.
- FREIGABE: Run 52, derselbe Pfad mit `--freigabe tests,scripts`; der
  freigegebene Testhilfebefehl lief, `freigaben` steht in Job und Meta.
- KEIN-TIMEOUT: Run 57 (historischer Lauf), echter Handoff ohne `--wait`;
  der Aufruf kehrte sofort zurueck, der Finalizer setzte `Last run: 57` nach
  dem echten Exit. Run 56 war der fruehere Check-Lauf mit noch leerem Log;
  seit Run 58 schreibt der Check Befehl und Ausgabe ins Log.
- GUARD: `npm --silent test`, `command npm test`, `time npm test`,
  `./node_modules/.bin/jest`, `gradlew test`, `powershell -File ...` und
  `dotnet run` werden ohne Freigabe blockiert; `timeout` ist generell
  verboten. Mit `tests`/`scripts` bleiben die freigegebenen Wege offen.
- CHECK-VERTRAG: Run 58 (historischer Lauf), basher check mit
  `--freigabe tests`; `run.log` enthaelt Befehl, Ausgabe und Exit,
  `result.md` enthaelt einen gueltigen CONTRACT, `exit.json` und Manifest
  tragen `contract.ok=true`.
- FEHLERERHALT: Run 59 (historisch), thinker gegen einen lokalen Stub ohne CONTRACT;
  nach genau einer Korrektur Exit 95, aber `result.md` enthaelt die
  fachliche Analyse plus die Ausgabe vor der Korrektur, nicht `(kein Ergebnis)`.
- FEHLERCONTRACT: Run 60/61 (historische Stub-Laeufe), `exit.json` und
  Manifest tragen `contract.ok=false`, `grund=CONTRACT-Block fehlt`; Exit 95
  und die vollstaendige Analyse bleiben erhalten. Run 61 belegt `versuche:2`
  fuer die tatsaechlich zwei Modellaufrufe.
- INBOX-TEST: Runs 66-70, je ein `request.json` im Run-Ordner; die frischen
  Runs 69/70 kamen aus einem sichtbaren `--submit`- und `--plan`-Queue-Eintrag
  und wurden erfolgreich abgearbeitet. Ablauf und Lebenszyklus stehen genau
  im Pipeline-Abschnitt oben.
- LAYOUT-MOCK: Run 65 (historischer Lauf; aktuell 73), lokaler Stub; der flache
  Ein-Job-Run migriert beim Handoff nach `jobs/001/`, der Zieljob liegt
  kanonisch unter `jobs/002/`. Damals meldeten `--status` und `AGENTS.md`
  dieselbe ID 65; heute ist der aktuelle Stand `LAST_RUN=73`. Beide Jobs sind
  `success`, `meta.contract` ist in beiden Jobs identisch zu `exit.json` und
  Manifest. Run 63 war der Vorlauf.
- Der abgebrochene Altfall 48 liegt
  technisch getrennt unter `.agents_factory/agent_result/evidence/48-abgebrochen`.
  Run 36 ist der abgebrochene function-mapper und ausdruecklich kein Erfolg.
- ECHT: Run 71, vier lesende Rollen (static-analyst, crosscheck, red-team,
  harden) ohne freigaben, success, vier Jobs Exit 0, Contract ok, Last run 71.
  Der erste Anlauf mit einem gate-Job (preflight.py als Subagent) verstiess
  gegen AGENTS.md Regel 2, wurde gestoppt und liegt als
  agent_result/evidence/71-abgebrochen-regel2.
- ECHT: Run 72, fuenf Jobs plus automatische Destillation. harvest, reason,
  editor und static-analyst ok; crosscheck Exit 95, weil der verschaerfte
  Contract verdict/findings verlangte, die Rollendatei sie aber nicht nannte
  (behoben in crosscheck.txt, red-team.txt und AGENTS.md Regel 0a). Die
  Runtime haengte danach Job 006 distill selbst an (automatisch=true), obwohl
  Job 005 gescheitert war; der Report wertet 005 als ungueltig und loest den
  Widerspruch zugunsten der validen Jobs auf. Last run 72.
- ECHT: Run 73 belegt die Identitaetsregel am Merge-Commit. harvest (Exit 96)
  und static-analyst (Exit 96) liefern einen gueltigen Vertrag mit Status
  partial, weil die Rollen kein Git ausfuehren duerfen; reason und editor
  erben das als Exit 98 (Abhaengigkeit). crosscheck Exit 0
  (pass_with_notes, Findings F-001 bis F-004, nicht blockierend), distill
  automatisch angehaengt (Exit 0). Die Destillation loest den Widerspruch um
  363db09 zugunsten von Job 004 auf: bei Run 73 trugen
  `.git/refs/heads/main` und `.git/refs/remotes/origin/main` die SHA.
  Last run 73.
- ROLLEN: 23 Rollendateien und 23 Datenzeilen in der Matrix (Stand Run 73); die Zahl 18 aus
  Job 001 war ein Zaehlfehler des Modells, keine Aussage der Datei.
- ENTSCHEIDUNG: Von den Optionen O1-O4 aus Job 002 ist O4 umgesetzt
  (Konsolidierung von AGENTS.md und README), weil die Widersprueche belegt
  waren: doppelte Ranglisten und fuenf wiederholte Schritte. Eine eigene
  Onboarding-Datei (O3) entfaellt; die Pipeline-Pflicht ist die Checkliste.
- PRUEFUNG: Die Ergebnisse wurden vom Main-Agent gegen den Baum geprueft.
  Widerlegt: Overflow-Guard in world_lt_add_resource (die Funktion clampt),
  LOC-Baseline gegen nonblank (das Budget misst code), 377/0 (das Binary
  druckt es), Preflight ohne Testlauf (preflight_build startet das Binary).
  Bestaetigt: simcore_init und SIMCORE_CMD_INIT_WORLD setzen Zustand und
  erzeugen Terrain/Wasser/Regionen doppelt; hash_at nutzt % 1001, waehrend
  docs/06-data/determinism.md 0..999 per Rejection Sampling nennt. Das ist
  kein Determinismusbruch, der Vertragstext wurde praezisiert.
- FORMAT: red-team lieferte sechs Belegzeilen ohne Finding-Format (keine
  Schwere, kein Szenario, keine Korrektur) und behauptete im Contract sieben
  Findings. Seit 01.12.2026 verlangt er fuer red-team und crosscheck zusaetzlich ein findings-Array mit verdict; derselbe Fall waere damit Exit 95 gewesen. Geprueft und offen:
  AGENT_RESULT_DIR (llm.mjs, publish-check.mjs) und AGENT_KEYS_FILE (env.mjs)
  werden seit 01.12.2026 ueber pfadImBaum auf ROOT begrenzt; ein Ausbruch
  bricht den Job mit klarer Meldung ab (belegt: legitime Notiz gelesen,
  C:/Windows/win.ini und ../../ abgelehnt). run.mjs reicht opt.env in die
  Prozessumgebung; guard.mjs erkennt '&' nur mit Trenner danach. Beides
  bleibt offen und ist Main-kontrolliert.
- GATE: .venv/ (32.426 Dateien, 14.028 .py) wurde von Preflight mitgescannt,
  weil nur .venv/.gitignore es ausschliesst, os.walk aber nicht. Seit
  01.12.2026 stehen .venv und rag_input in exclude_directories; Preflight
  meldet 709 Dateien, Build, 377/0 Tests und SSOT gruen.
- HYGIENE: run.mjs setzt die Rollenvorlagen mit ihren vorhandenen Zeilenenden
  zurueck; ein Trockenlauf belegt danach git status ohne Eintrag fuer
  .agents_factory/jobs. pipeline.mjs schreibt 'Last run', ohne das CRLF der
  Zeile zu verschlucken.
Grenzen
-------
- `.agents/` ist die lokale Agent-/Skill-/MCP-/Provider-Ablage der
  umgebenden Werkzeuge (Claude-Settings, Freebuff-Marker, Graphify-Skill
  und Codegraph-Daten, Memory) und ausdruecklich kein Runtime-Pfad. Sie
  bleibt erhalten und ist kein Cleanup-Rest. Die Pipeline-Skills bleiben
  unveraendert unter `.agents_factory/skills`. Die Runtime schreibt nicht
  nach `.agents`: ihr Zustand liegt in `.agents_factory/`, ihre Protokolle
  unter `artifacts/agents/`, das Abschluss-Signal `Last run` in `AGENTS.md`.
  Die Werkzeugsuche ueberspringt `.agents/`, `graphify-out/` und die
  Agent-Ergebnisordner.
- Die Werkbank ist read-only per Auftrag und Werkzeugliste, keine Sandbox.
  Der Guard blockt Schreibbefehle, Umleitungen und Programmtext-Flags; ein
  entschlossener Befehl kann ihn umgehen. Keine fremden Repos damit bespielen.
- Die Rollen sind Prompts, keine Garantie: Modellverhalten schwankt. Jede
  Behauptung braucht den Beleg aus run.log oder exit.json.
- Review-Kette: der After-Hook legt pro Dateiaenderung einen Queue-Eintrag
  an. Ohne aktiven Lauf startet er `pipeline.mjs --review` sofort; mit Lauf
  uebernimmt Slot B die Queue vor Hygiene und Fallback. Der Reviewer liefert
  `factory.review/v1` als JSON; Texttreffer nach GO/NO_GO gibt es nicht.
  Checkpoints, Blocker und Fix-TODOs liegen in `.agents_factory/state/reviews`
  (Laufzeitpfad: entsteht beim ersten Review, nicht im Baum vorfindbar).
- Kein Lease ist `WAITING_FOR_EVENT`, kein Fehler. Bei aktiven Jobs wird nach
  deren Exit erneut geprueft; bleibt kein Job aktiv und keine Lease frei, endet
  der Job mit exit 97, statt still zu warten. Kein Polling, kein Timeout.
- Slot B reserviert vor den Hauptjobs; `naechsteNebenarbeit()` entscheidet
  Review vor Hygiene vor Fallback. stdout/stderr und Berichte landen unter
  `nebenbahn/`, das Manifest nennt die Pfade.
- Ohne Schluessel endet jeder llm-Lauf mit Exit 2 und klarer Meldung; die
  Gates laufen weiterhin ohne Netz.
- basher und code-searcher sind in dieser Freebuff-Sitzung nicht als
  Sub-Agent spawnbar (spawn_agents kennt nur researcher-web und
  freebuff-auditor). Genau dafuer existiert die Werkbank. Wer sie doch
  spawnen will, braucht eine Umgebung, die diese Agententypen registriert;
  alternativ lassen sich run_terminal_command und code_search direkt nutzen.
- Freebuff-Hooks: eine Belegdatei dazu liegt nicht im Baum (`artifacts/agents/`
  enthält nur `runs/`); die App-Sicht ist Settings > Hooks. Keine visuelle
  Bestätigung der Liste in dieser Sitzung.

Live-Konsole (headed Terminal)
------------------------------
   node tools/werkbank-live.mjs            # Live-Ansicht; q beendet
   node tools/werkbank-live.mjs --once     # ein Bild, kein TTY noetig
   node tools/werkbank-live.mjs --json     # Zustandsmodell fuer weitere Oberflaechen
   node tools/werkbank-live.mjs --run 75   # archivierten Lauf ansehen
   node tools/werkbank-test.mjs            # Ausgabe gegen beide Golden-Dateien
   node tools/werkbank-vorfassung.mjs      # Golden der Vorfassung (a416ffd) neu erzeugen
   node tools/werkbank-live.mjs --once --zustand <datei> --breite 110 --hoehe 34

Die gerenderte Ausgabe ist ein Testfall: `tools/werkbank-test.mjs` rendert einen
festen Zustand in allen drei Panels und im leeren Fall und vergleicht Byte fuer
Byte gegen `tools/werkbank-golden.json`; die Geometrie ist im Test fest
(110x34), damit ein schmales Terminal nichts verschiebt. Zusaetzlich laeuft der
Einstieg zweimal und muss ausser `zeit` gleich bleiben. Aendert der Renderer
seine Formatierung, wird der Test rot. Geprueft ist damit der Renderer, den
auch `--once` und der Live-Pfad benutzen, nicht der Live-Pfad selbst. Der
Preflight ruft den Test in `scripts/preflight_werkbank.py` auf und blockt bei
Exit ungleich 0. `--schreiben` setzt die Golden-Datei neu, wenn die Aenderung
gewollt ist.

Die Konsole liest Manifest, Jobsaetze, run.log, Leases, Inbox, Review-Queue,
Blocker und die drei Root-Marker. Sie schreibt nichts, startet keine Jobs und
pollt nicht: neu gezeichnet wird auf fs.watch-Ereignisse und Tastendruck.
`1` Jobs, `2` Warteschlange, `3` Ereignisse, `j/k` Jobauswahl; das Protokoll
des gewaehlten Jobs steht unter der Tabelle. Die Zugriffsebene ist damit
read-only; Steuerung bleibt der CLI-Aufruf, nicht ein Tastendruck im Monitor.
