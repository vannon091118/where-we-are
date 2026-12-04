# AGENTS.md

Last run: 78

## P0: Ereignisgesteuert, ohne Warten (gilt fuer Runtime, Hooks, Rollen und Agents)

- **Kein Polling, kein `sleep`, keine Watch-Loops, keine kuenstlichen Warteschleifen.**
- **Keine wiederholten `echo`- oder Statusaufrufe als Warteersatz.** `--status` ist eine Abfrage, kein Polling.
- **Keine Timeout-Steuerung fuer Agenten.** Hook-Timeouts bleiben leer; Jobs und Modellaufrufe enden durch ihren tatsaechlichen Exit. Ein Gate darf einzelne Unterprozesse hart begrenzen und meldet den Abbruch als BLOCK (Regel 0c).
- **Ereignisse steuern den Ablauf:** ein beendeter Job, ein Hook-Ergebnis, ein Handoff oder ein Checkpoint loest die naechste zulaessige Aktion aus. Der Scheduler wartet auf `Promise.race` ueber die aktiven Jobs, nicht auf Zeit. Bleibt kein Job aktiv und keine Lease frei, endet der Job mit exit 97.
- **Slot B:** Ist ein Platz der Worker-Grenze frei und liegt eine Review-Anfrage vor, belegt sie genau diesen Platz. Ohne Review bleibt der Platz frei; Hygiene und ein begrenzter Fallback laufen deterministisch erst nach dem letzten Hauptjob, ausserhalb der Worker-Grenze. Slot B startet keinen zusaetzlichen Agenten und laeuft hoechstens einmal je Run.

## P0: Agent Board und sechs Slots (gilt fuer jede Orchestrierung)

Das Board liegt in `.agents_factory/board/tasks/`: eine Datei je Task, ein
Eigentuemer je Datei, keine zweite Ablage. Es ist die Task-Wahrheit neben dem
Run-Manifest, das die Runtime fuer Modelljobs fuehrt; ein Board-Eintrag ersetzt
kein Manifest und ein Manifest keinen Board-Eintrag.

- **Startgrenze (mechanisch):** `ci/run.mjs` startet keinen Lauf ohne Aufgabe in
  `CLAIMED` oder `IN_PROGRESS` fuer die Rolle und schreibt die Board-ID in
  `job.json` und `meta.json`; geprueft wird die Grenze von
  `ci/board-gate.mjs --self-test` im Preflight, nicht von der Prosa.
- **Abschluss (mechanisch):** `ci/llm.mjs` schreibt am Ende eines erfolgreichen
  Laufs Status, `ergebnis` und den Beleg `artifacts/agents/runs/<id>` selbst in
  die geclaimte Aufgabe, geht die Statuskette nur ueber erlaubte Uebergaenge bis
  `REVIEW` und gibt den Claim frei. Fehlt der Run, das Ergebnis oder die
  Board-ID, endet der Lauf mit Exit 2 und schreibt `BOARD: BLOCK`; ein Erfolg
  ohne Board-Eintrag gibt es nicht.
- **Lesepfad:** kein Agent beginnt ohne das vollstaendige Board
  (`node .agents_factory/ci/board.mjs --liste` plus jede Taskdatei) und ohne
  Claim; vor dem Abschluss liest er es erneut und schreibt sein Ergebnis in die
  eigene Taskdatei. Ein Chat-Text ist kein Ergebnis.
- **Claim:** `--id T-NN --claim --agent <rolle> --slot <1..6>`. Ein Claim ist
  eine Reservierung per Dateiexistenz; fremde Claims raeumt nur der
  Orchestrator mit `--force`, nie ein Agent im Vorbeigehen.
- **Statusfluss:** `QUEUED -> CLAIMED -> IN_PROGRESS -> REVIEW -> DONE`, dazu
  `BLOCKED`, `FAILED`, `NEEDS_ORCHESTRATOR`. `--set` weist jeden anderen
  Wechsel ab, auch einen im Verlauf.
- **REVIEW heisst abgegeben:** der Slot ist frei und der Orchestrator
  entscheidet `DONE`. Kein Agent gibt seine eigene Arbeit frei.
- **Sechs Slots:** `AGENT_MAX_WORKERS` begrenzt die Modelljobs je Run (Default
  2, `pipeline.mjs`); die Orchestrierung fuehrt sechs Slots, weil ein Slot eine
  Aufgabe ist und nicht ein Schluessel. Wer keinen Slot hat, wartet nicht,
  sondern nimmt die naechste freie Aufgabe.
- **Pruefung:** `make board-check` endet mit Exit 1 bei doppelter ID,
  unerlaubtem Uebergang, Claim ohne Arbeit, doppeltem Slot, fehlender
  Rollendatei, fehlendem Pflichtfeld oder `DONE` ohne Ergebnis und Beleg.

## Waehrend des Laufs: parallele Pflichtarbeit (P0, gilt ab dem Start jedes Laufs)

Sobald ein Lauf laeuft, wartet der Main-Agent nicht. Kein `sleep`, kein Timeout, kein Polling, kein Terminal-Warten (Regel 0c). Er arbeitet statisch am Baum, ohne den Lauf zu beeinflussen:

1. **Doku-Kontrolle:** Aussagen, Pfade, Index und Links gegen den Baum lesen; falsche oder veraltete Aussagen korrigieren.
2. **Repo-Pfad-Check:** jede genannte Datei und jeder genannte Ordner muss existieren; tote Pfade korrigieren.
3. **Ordner-Hierarchie und Hygiene:** Ablage, Namen, ignorierte Reste und veraltete Verweise pruefen; korrigieren, was eindeutig falsch ist.
4. **README ohne technische Dokumentation** auf den aktuellen Projektstand ziehen. Technik bleibt in `docs/12-projekt/technik.md`, die README traegt Spielidee, Stand und Grenzen.

Ist keine dieser Aufgaben noetig, bearbeitet er fuer die Dauer des Laufs genau einen kleinen, abgegrenzten Scope und nennt ihn. Kein Leerlauf, keine Beschaeftigungstherapie.

Die eigentliche Arbeit ist das Ergebnis des Laufs: den Distill-Report vollstaendig lesen, Widersprueche am Baum pruefen und die Punkte abarbeiten. Erst danach gilt der Lauf als aufgenommen (Regel 0). Waehrend des Laufs aendert der Main-Agent nichts an `.agents_factory/`, startet keine neuen Laeufe und greift nicht in Run-Ordner ein. Ausnahme ist die Quittung: die Haken in der Checkliste des Distill-Reports setzt er selbst.

## Pipeline-Pflicht (P0, vor allen anderen Regeln)

Jede Aufgabe laeuft durch die Agent Factory. Niemand wartet auf eine Aufforderung, niemand prueft sich selbst.

1. **Vorpruefung:** `Last run`, Manifest und jeden Job seit der letzten ID lesen (Regel 0) und Preflight ausfuehren (Regel 2).
2. **Plan:** `node .agents_factory/ci/pipeline.mjs --zyklus "<Aufgabe>"` legt den Standardzyklus an; `harvest`, `reason` und `editor` planen, sie lesen nur. `--klein` erzeugt fuer Aufgaben ohne Editor-Diff nur zwei Jobs (`harvest`, `reason`); der automatische `distill` kommt wie immer hinzu.
3. **Umsetzung:** Der Main-Agent setzt den Plan um. Agenten liefern Diffs und Belege, sie schreiben nicht.
4. **Verifikation:** mindestens zwei unabhaengige Pruefungen laufen **parallel** gegen die Umsetzung (`static-analyst` und `crosscheck`); bei Sicherheits- oder Missbrauchsfragen zusaetzlich `red-team`; `gate` belegt sie. Ein Ergebnis ohne Gegenpruefung ist kein Ergebnis.
5. **Destillation:** Der letzte Job eines Laufs mit Modellarbeit ist **immer** `distill`. Die Runtime haengt ihn automatisch an, sobald alle anderen Jobs beendet sind; er liest jedes Ergebnis mit Status und Exit und schreibt einen lueckenlosen Report, der Widersprueche aufloest.

Regeln:

- Beleg je Arbeitsstand: jede Aenderung braucht `config/run-evidence.json` mit Datum und `stand`, dem Hash ueber Pfad und Inhalt aller Aenderungen. `python3 scripts/preflight_run_evidence.py --stempel` setzt ihn; fehlend, veraltet oder nach jeder weiteren Aenderung blockt Preflight, auch fuer `.agents_factory/**`.
- Agenten werden ohne Aufforderung genutzt: Arbeit verifizieren, Entscheidungen legitimieren, Follow-ups planen.
- Parallel heisst im selben Lauf, nicht nacheinander.
- Ein eigener Plan (`--submit`/`--plan`) ist erlaubt und ersetzt den Standardzyklus, wenn er die Pflichtpruefungen enthaelt. `evil-twin` und `red-team` sind zusaetzliche Gegenpruefungen, kein Ersatz fuer `crosscheck`.
- Ein Plan enthaelt keinen eigenen `distill`; die Runtime haengt ihn an. Handoffs duerfen ihn nicht anfordern.
- Reine `check`-Laeufe (Gate, CI) bleiben modellfrei und bekommen keinen `distill`.

## Patch-Artefakte (P1, gilt fuer Agenten und Maintainer)

Agenten aendern den Arbeitsbaum nicht direkt. Ein Ergebnis ist ein Patch
`*.wpatch.json` (Format `where-we-are.patch`, Schema-Version 1) mit
Basisrevision, geordneten Dateioperationen und SHA-256 des Ausgangsinhalts.

1. `make patch-check PATCH=<datei>` prueft Schema, Basis, Hashes, Impact und
   Sprachvalidatoren, ohne den Arbeitsbaum zu aendern.
2. `make patch-check-vm PATCH=<datei>` ergaenzt die native Referenz;
   `MIRROR_PASS` ist keine C-Build-Freigabe.
3. `make patch-check-native PATCH=<datei>` wendet den Patch in einer Kopie an
   und fuehrt C11-Build, Kerntests, Parity und Golden aus. Ohne diesen Lauf
   bleibt eine C11-Aenderung `NATIVE_REQUIRED`.
4. `make patch-apply PATCH=<datei>` wendet nur vollstaendig gepruefte Patches an,
   rollt bei Fehlern zurueck und setzt den Run-Evidence-Stempel.

`make gate` rechnet das Buendel nach; Format und Grenzen stehen ausschliesslich
in `docs/00-governance/patch-protocol.md#buendel-und-erwartungsliste`.

Kein Apply ohne gruenen Check, kein automatischer Commit, kein Push. Ein Patch
mit falscher Basis oder falschem Dateihash wird abgelehnt. Details:
`docs/00-governance/patch-protocol.md`.

## Phasen-Audit (P0, am Ende jeder Phase)

Jede Phase endet mit einem Audit durch einen eigenen Sub-Agenten, bevor ein PR
oder Merge freigegeben wird. Der Agent liest, fuehrt hoechstens lesende Befehle
aus und hat genau eine Schreiboperation: er legt in der VM die leere
Freigabedatei `COMMIT.OK` an, wenn die Schwelle erreicht ist. Sonst legt er sie
nicht an und liefert nur Auftraege.

- Zehn feste Kategorien je `0.00` bis `10.00` mit Begruendung und Beleg; Namen und Kriterien stehen in `docs/00-governance/audit-vertrag.md` und als `KATEGORIEN` in `scripts/audit_bericht.py`.
- Er prueft zuerst, ob die Auftraege des vorherigen Audits erledigt sind.
- PR und Merge nur bei Mittelwert `>= 8.00`, keiner Kategorie `< 7.00`, kein
  offener P0/P1-Punkt und alle vorherigen Auftraege erledigt. Die Zahl steht als
  Konstante in `scripts/audit_bericht.py`; ein abweichender Satz hier ist falsch.
- Sonst keine Freigabe, sondern ausschliesslich nummerierte Umsetzungsauftraege
  mit Datei, Aenderung, Abnahmekriterium und Schwere.
- Die Freigabedatei `COMMIT.OK` entsteht ausschliesslich durch diesen
  Sub-Agenten in der VM. Der Main-Agent legt sie nicht an, kopiert sie nicht aus
  einem anderen Lauf und entfernt sie nach dem Commit wieder.

Kategorien, Schwelle, Auftragsformat und Ledger:
`docs/08-validation/phase-audit.md`.

## Pflichtdokumente (Rang = Vorrang bei Konflikt)

| Rang | Datei | Inhalt |
|------|-------|--------|
| 1 | `AGENTS.md` | diese Regeln |
| 2 | `docs/00-governance/engineering-guardrails.md` | Guardrails |
| 3 | `docs/00-governance/preflight-contract.md` | Preflight-Gate |
| 4 | `docs/00-governance/agent-workflow.md` | Ablauf |
| 5 | `.agents_factory/README.txt` | Runtime, Rollen, Laeufe |
| 6 | der eine Vertrag des betroffenen Systems | Systemvertrag |
| 7 | die Taskbeschreibung | Auftrag |
| 8 | `content/`, `config/loc-limits.json` | Spielwahrheit und Grenzen |

Diese Tabelle ist die einzige Rangliste. `CLAUDE.md` verweist darauf und wiederholt sie nicht.

## Identitaet und Verbot (P0)

- Jeder Commit, PR und Merge traegt die Identitaet **VANNON091118** `<vannon091118@users.noreply.github.com>`.
- Verboten in Commit-, PR-, Merge- und Veroeffentlichungs-Bodies: `Co-Authored-By`, `Generated with`, `Generated with Codebuff`, das Roboter-Emoji, jede fremde Identitaet. `WIP` ist kein Body.
- Jeder Body ist ein vollstaendiger Changelog: was, warum, Beleg. Ist unklar, was gepusht wird, erst analysieren, dann schreiben.
- Graphify aktiv nutzen, Memories aktuell halten: [api.graphify.com/v1/mcp](https://api.graphify.com/v1/mcp)
- Durchsetzung: der `commit-msg`-Hook prueft Autor und Committer gegen die eine Identitaet, verlangt einen nichtleeren Changelog und lehnt die verbotenen Zeilen ab. `preflight_hooks` prueft dieselbe Identitaet in der Git-Konfiguration. Ein Verstoss blockt den Commit; eine Erinnerung waere keine Regel. Einen von GitHub erzeugten Merge-Commit erreicht der lokale Hook nicht — dort gilt derselbe Text als PR-Pflicht.

## Regel 0: Pipeline-Ergebnisse uebernehmen (P0)

`Last run` ist kein Fortschrittszaehler, sondern das Commit-Signal fuer einen abgeschlossenen Arbeitszyklus. Bei jeder Aenderung der ID im Git-Diff gilt:

1. Alten und neuen Stand vergleichen und alle fehlenden Runs zwischen beiden IDs lesen, nicht nur den neuesten.
2. Je Run das Manifest und jeden urspruenglichen wie dynamischen Job lesen: Auftrag, Ergebnis, Log, Exit-Code, Fehler und Handoff-Kette.
3. Fehlende oder beschaedigte Resultate als Blockade melden, nicht als gelesen.
4. Nichts als geprueft betrachten, bevor es tatsaechlich geprueft wurde.
5. `completed_with_errors` ist ein abgeschlossener Run mit bekannten Fehlern; `running` ist kein Abschluss.
6. Die Rohdaten der Runs sind gitignored und geraeteabhaengig: es gilt dasselbe lokale Arbeitsverzeichnis, ein Diff allein uebertraegt sie nicht. Geteilt wird der Verlauf in `docs/00-governance/agent-verlauf.md` (Regel 12); fertige Distill-Reports stehen dort mit Zeile, nicht als fremder Run-Ordner.

Die `.agents_factory`-Runtime setzt die ID genau einmal, nachdem Queue, Worker und Handoffs leer sind und jedes Ergebnis gespeichert ist. Laeufe zwischen alter und neuer ID gehoeren dazu, auch fehlgeschlagene. Seit dem Workflow-Checkpoint setzt der Finalizer die ID erst, wenn der Distill-Report quittiert ist; der Zustand steht im Manifest (`checkpoint`), nicht als zweite Statusliste in dieser Datei.

Abgeschlossene Pipeline-Runs verschiebt die Rotation nach `.agents_factory/agent_result/jobs/<run>/`; dort bleiben hoechstens fuenf Runs (`AGENT_RESULT_KEEP`). Ein laufender Run bleibt unter `.agents_factory/agent_result/<run>`. Ein Run mit genau einem Job liegt flach direkt im Run-Ordner; nur Mehr-Job-Runs haben `jobs/<nr>/`-Unterordner.

## Regel 0a: Agentenverträge (P0)

Die Runtime ist der alleinige Orchestrator. Agenten starten keine Prozesse, keine Jobs und keine anderen Agenten; sie dürfen nur einen strukturierten `HANDOFF` mit Zielrolle, Folgeaufgabe und Kontext anfordern. Die Runtime validiert Rolle, Modus, Tiefe (max. 12), Job-Obergrenze (100), Pflichtfelder, Skills und Duplikate, erstellt den Job und übergibt bei einem Handoff ausschließlich den angeforderten `kontext`; ohne expliziten Handoff-Kontext wird das Vorgänger-`result.md` verwendet. Herkunft, `dependsOn` und `kette` stehen im Manifest.

Jede Rolle nennt ihre Skills in `SKILLS: pfad1, pfad2` und enthält `{{"Skillinhalt"}}`. Die Runtime liest die Dateien und ersetzt den Platzhalter direkt durch den vollständigen Skillinhalt; der Agent wählt keine Skills. Einzelaufruf und Pipeline benutzen denselben Prompt.

Seit A-49 trägt jede Rollendatei vier Kopfzeilen: `HANDOFF: ja|nein` (darf senden), `ZIEL: alle|<zielrollen>` (Pflicht bei `ja`; `alle` ist jedes empfangsfähige Ziel einschließlich der eigenen Rolle, ein Gemisch aus `alle` und Namen ist ein Fehler), `ZIELBAR: ja|nein` (darf empfangen; Default wie `HANDOFF`, `nein` ist auch bei einem Absender erlaubt — `post-commit` sendet und empfängt nicht) und `WERKZEUGE: <liste|keine>`. Senderecht und Empfangsrecht sind unabhängig: `publish` empfängt, sendet nicht; `post-commit` sendet, empfängt nicht. Rollen, Handoff-Fähigkeit, Ziele und Werkzeugrechte liest die Runtime ausschließlich daraus (`ci/rollen.mjs`, `ci/tools.mjs`); es gibt keine zweite Rollenliste und keinen stillen Werkzeug-Fallback. Eine fehlende Kopfzeile endet mit Exit 2 in `pipeline.mjs`, `run.mjs` und `llm.mjs` und mit Exit 1 in `ci/rollen-check.mjs`, das im Gate läuft; `preflight_werkbank` ruft dieselbe Prüfung auf und blockt, wenn sie nicht laufen kann.

Jeder llm-Job endet mit `CONTRACT:` und einem fenced JSON-Objekt (`role`, `status`, `summary`, `evidence`). `red-team` und `crosscheck` ergaenzen `verdict` (pass | pass_with_notes | block) und `findings` (Array, darf leer sein, je Eintrag `id`, `severity`, `problem`, `required_correction`); ein fehlendes Feld ist Exit 95. Die Runtime prüft Pflichtfelder, Typen, Status und Rollenbindung gegen `.agents_factory/contracts/output.json`. Ein check-Job erzeugt denselben Block deterministisch (`complete` bei Exit 0, sonst `blocked`); die Runtime prüft ihn, führt aber keinen Modell-Korrekturversuch aus. Bei einem Formatfehler folgt genau ein Korrekturversuch mit demselben Rollenprompt, Skill und Kontext; danach Exit 95. Ein gültiger, aber nicht erfolgreicher Status endet mit Exit 96. Kein ungültiges Ergebnis wird still als Erfolg veröffentlicht. `result.md` enthält auch nach einer Formatkorrektur das vollständige fachliche Ergebnis; `run.log` enthält Prompt, alle Antworten, Werkzeugaufrufe und Werkzeugausgaben vollständig.

## Regel 0b: Prozessgrenze für Agenten (P0, zwingend)

Agenten dürfen das Terminal nur für read-only Inspektion nutzen. Tests, Testrunner, Builds, Skripte, Hintergrundprozesse und eigenmächtige Prozessstarts sind ohne ausdrückliche Main-Freigabe verboten. Das verhindert verwaiste Prozesse, unkontrollierten Ressourcenverbrauch und gegenseitige Korruption zwischen `.agents_factory`-Pipeline und Main-Agent.

- Der Main-Agent gibt Freigaben ausschließlich im Plan je Job an: `"freigaben": ["tests"]`, `"scripts"` oder beide. Ein direkter Aufruf nutzt `run.mjs --freigabe tests,scripts`.
- Ohne diese Angabe blockiert die Runtime jeden Test-, Build- und Skriptbefehl sowie Hintergrundprozesse im Werkzeug `run_command`. Die Blockade ist technisch und wirkt unabhaengig vom Prompt, weil sie im Runner sitzt; der Guard normalisiert Wrapper (`sudo`, `command`, `time`, `nice`), Paketmanager-Optionen mit Wert (`pnpm -C`, `npm -w`, `--filter`, `--prefix`) und direkte Test-/Build-Binaries (`.bin/jest`, `.bin/tsc`, `gradlew`, `dotnet`). `timeout` ist verboten.
- Handoffs dürfen weder `check` noch `freigaben` anfordern und erben keine Main-Freigabe. Ein `check`-Job ist nur aus einem Main-Plan oder einem direkten Main-Aufruf erlaubt.
- Die Rollen `basher`, `test-agent` und `gate` sind keine Ausnahme: Auch sie benötigen die ausdrückliche Freigabe, wenn sie Tests oder Skripte starten. Reine Leseoperationen bleiben erlaubt. Eine Rolle `preflight` gibt es nicht.
- Jeder Job dokumentiert `freigaben` in `job.json` und `meta.json`; das Fehlen der Liste bedeutet keine Freigabe.

Die Blockade wirkt im Werkbank-Runner (`run.mjs`, `llm.mjs`). Ausserhalb der Werkbank — etwa ein Subagent der Host-Umgebung — hat der Agent seine eigene Shell. Das ist eine Grenze, keine Durchsetzung, und wird hier nicht als solche behauptet.

## Regel 0c: Kein Timeout, kein Terminal-Warten (P0)

Die Runtime benutzt keine kuenstlichen Fristen fuer Agenten-Jobs, Modellaufrufe und Warteschleifen. Ein Job endet durch den tatsaechlichen Prozess-Exit, nicht durch `timeout`, `--job-timeout` oder `AGENT_RUN_TIMEOUT`. Gates duerfen einzelne Unterprozesse hart begrenzen (Build, Testbinary, SSOT) und muessen den Abbruch als BLOCK melden; eine Prozessgrenze im Gate ist keine Wartezeit. `run.mjs`, `factory.mjs` und `pipeline --plan/--submit` starten asynchron und kehren sofort zurück; es gibt kein blockierendes `--wait` auf einen Modelljob.

Wenn alle Jobs beendet sind, schreibt der Finalizer genau einmal die neue `Last run`-ID in diese Datei und verschiebt den Run ins Archiv. Dieser Diff auf `AGENTS.md` ist das Abschluss-Signal: ID lesen, Manifest und jeden Job prüfen, nicht im Terminal auf einen Timer warten. `--status` ist eine kurze Abfrage, kein Polling-Ersatz.

## Regel 0d: Mock und granular vor echtem Agentenlauf (P0)

Ein echter Modelllauf ist die Ausnahme, nicht die Standardprüfung. Datenlieferung, Contracts, Handoff-Validierung, Status, Archiv/ID-Konsistenz, Guard und Metadaten werden zuerst deterministisch geprüft: mit einem lokalen Stub (`AGENT_BASE_URL`, `AGENT_KEYS`) oder mit granularen Checks (`node --check`, Guard-Matrix, Contract-Parser, Manifest-/Status-Abfrage). Ein echter Lauf ist nur für die End-to-End-Abnahme oder zur Reproduktion eines Fehlers nötig, der mit Mock nicht erreichbar ist. Dann genau ein Lauf, asynchron gestartet; kein Polling, keine Serienläufe. Mehrere parallele Jobs in einem Lauf sind kein Serienlauf: die Pruefungen gehoeren in denselben Lauf. Stub- und Testdateien liegen außerhalb des Trees und werden nach der Prüfung entfernt.

## Regel 0e: Zwei Ablagen, zwei Zwecke (P0)

`.agents_factory/` ist ausschließlich die Runtime: Rollen, Pipeline-Skills, Jobs, Verträge und Läufe. `.agents/` ist die lokale Ablage der umgebenden Agenten, Skills, MCP- und Provider-Daten (u. a. Claude-Settings, Freebuff-Marker, Graphify/Codegraph, Memory); sie ist kein Runtime-Pfad: Die Runtime legt dort keine Rollen, Skills, Jobs oder Verträge ab und liest sie nicht als Konfiguration; sie wird nicht als Cleanup-Rest gelöscht. Pipeline-Skills bleiben in `.agents_factory/skills` und werden nicht nach `.agents` verschoben; umgekehrt wandern Provider-Daten nicht in die Runtime. Die Werkzeugsuche überspringt `.agents/` und `graphify-out/`.

Zahlen, Rezepte, Pools und Takt stehen in `content/`. Widerspricht ein Satz dort den JSON-Dateien, ist der Satz falsch.

## Regel 0f: Eine PR ist ein fertiger Arbeitszustand (P0)

Eine PR entsteht nie atomar fuer einen einzelnen Nachtrag. Sie enthaelt immer
einen vollstaendigen, reviewed und abgenommenen Arbeitszustand: Umsetzung,
Doku, Belege und die Antwort auf die Review-Befunde. Reine Doku-Fixes,
Typo-Korrekturen, Zaehlerstaende und einzelne Audit-Nachbesserungen werden
nicht als eigene PR veroeffentlicht; sie gehoeren in die PR, die den Zustand
verursacht hat, oder in ein vollstaendiges Arbeitspaket mit eigenem
Abnahmekriterium. Ein Nachtrag zu einer bereits gemergten PR wird mit dem
naechsten vollstaendigen Arbeitszustand gebuendelt. Eine PR nennt den
Zustand, nicht die Reihenfolge ihrer Commits; ein einzelner Doku-Fix ist kein
Arbeitszustand.

## Regel 1: Deutsch

Dokumentation, Kommentare und Berichte sind Deutsch. Bezeichner im Code dürfen Englisch sein. APIs werden nicht künstlich übersetzt.

## Regel 2: Preflight nur im Main-Agent, vor jedem Commit (P0)

Kanonischer Einstieg ist `python3 scripts/preflight.py`. `scripts/preflight.ps1` ist nur ein optionaler Wrapper fuer Windows und keine Vorschrift; er sucht den Interpreter und startet dasselbe Skript. Fehlt ein Python-Interpreter, endet der Lauf mit Blockade. Ein nicht ausgefuehrter Lauf ist kein bestandener Lauf.

Nur der Main-Agent und der Freebuff-Agent fuehren Preflight aus. Die Rolle `preflight` ist entfernt; kein Subagent, kein Handoff und kein Plan fuehrt eine Repository-Pruefung aus (Regel 0a). Der `pre-commit`-Hook ruft Preflight selbst auf, damit die Pflicht nicht von Erinnerung abhaengt: `core.hooksPath` muss `.agents_factory/hooks` sein, sonst blockt der Lauf. Ein frischer Klon richtet das mit `make hooks` ein (fuehrt `run.mjs --init` aus, setzt den Pfad und legt `COMMIT.OK` leer an); ohne diesen Schritt ist Preflight absichtlich BLOCK.

Der Lauf muss:

1. den Worktree erfassen, auch ohne Git (Bootstrap, dann Warnung statt Abbruch)
2. neue, geänderte und gelöschte Dateien nennen
3. Code- und Kommentarzeilen je Kategorie gegen ihre Budgets und die harte `hard_cap`-Obergrenze stellen; Schrumpfen über einem Kategorie-Budget ist kein Block
4. Arbeitsmarker nur als ganze Wörter finden
5. JSON, Markdown-Links und die Kanonprüfung wirklich ausführen
6. eine unlesbare Datei als Block melden, nicht als sauber
7. einen Bericht mit PASS, WARN oder BLOCK schreiben, außerhalb des Scans
8. genannte `host/`-Dateien in Doku und Kommentaren gegen den Baum prüfen; Changelog sowie Zeilen mit `historisch` oder `geplant` sind ausgenommen

**WARN sind BLOCK.** Eine Warnung hat keine Alternative außer sofortiger Behebung oder einer vorher eingetragenen Freigabe in `config/accepted-warnings.json` mit Owner, Grund und Ablaufdatum; dann meldet der Lauf WARN_ACCEPTED statt WARN_OPEN. Ein Lauf mit WARN_OPEN ist kein bestandener Lauf. Vor jedem Commit muss Preflight PASS oder WARN_ACCEPTED melden. Niemals mit WARN_OPEN commiten, mergen oder pushen.

## Regel 3: entfallen

Die Nummer 3 ist mit einer frueheren Fassung entfallen und wird nicht neu belegt. Die Zaehlung bleibt, damit vorhandene Verweise gueltig bleiben.

## Regel 4: Hotzone

`hard_cap` in `config/loc-limits.json` ist die einzige harte Obergrenze: 500 nichtleere Zeilen je Datei, unabhängig von der Kategorie. Darunter werden Code- und Kommentarzeilen je Kategorie (Kern, Host, Tests, Skripte, Fassade, Zustandsmaschine, Doku) gemessen. Die Kategorie-Grenzen stehen berechnet in `config/loc-limits.json`: `hart` ist der gemessene Maximalwert, bei Kategorien mit `cap` der kleinere Wert aus Messung und Cap; `hot` ist `ceil(min + (max - min) * Ratio)` je Metrik; Kommentare rechnen analog mit `comment_cap`. Für leere Kategorien gelten die Fallback-Werte aus `config/preflight.json`; die harte Obergrenze steht nicht mehr dort. `enforce_limits` ist `true`. Über `hart` blockiert; eine Datei in der Hotzone darf gegenüber ihrer eingefrorenen Baseline in `config/loc-limits.json` nicht wachsen, eine neue Datei darf nicht in der Hotzone starten. Schrumpfen ist nur strikt unter dem eingefrorenen Wert erlaubt (Gleichstand zählt nicht), auch über einer Ausnahme-Grenze und ohne Git. Eine ungültige Grenzdatei blockiert einmal; die Dateivergleiche entfallen. Eine Kalibrierung ist ein eigener Schritt (`python scripts/loc_limits.py`) und wird im Diff geprüft; normales Arbeiten verschiebt keine Grenze. Über `hard_cap` blockiert auch Schrumpfen. Eine Ausnahme braucht Owner, Grund und Ablaufdatum; abgelaufene Ausnahmen blockieren.

## Regel 5: Ein Owner

Jedes System hat einen Owner in `docs/04-architecture/system-inventory.md`. Andere lesen Snapshots, stellen Queries und schicken Commands. Sie schreiben fremden Zustand nicht. Fassaden halten keinen Zustand, führen keine Regeln aus und machen keine I/O; sie verdrahten nur zum Owner.

## Regel 6: Eine Zustandsmaschine

Wiederholte Abläufe nutzen die Maschinen in `docs/05-simulation/state-machine-catalog.md`. Der Owner führt sie aus. Die 50-Zeilen-Grenze gilt nur für Definition und Transitionstabelle; der gemeinsame Runner ist Kern-Code. Events, die doppelt ankommen, ändern den Zustand kein zweites Mal.

Der Deckel gilt ab der ersten Datei unter `simcore/src/machines`. Solange dort keine Datei liegt, ist die Kategorie inaktiv; der Bericht nennt sie so, und die Grenze ist dann keine Aussage ueber Code.

## Regel 7: Simulation ist die Wahrheit

Darstellung individualisiert niemanden. Es gibt keine zweite Person, kein Teleportieren von Gütern, kein Geld ohne Buchung, keine Erkenntnis ohne Pool und Experiment, keine Herstellung ohne Rezept, Ort, Werkzeug und Material.

## Regel 8: Kein Fertig ohne Beleg

Ein Satz, eine Prüfung sei gelaufen, gilt nur mit dem Bericht. Ein grüner Parser ist kein Spiel. Visuelle Änderungen brauchen ein Bild aus der Engine, sobald eine Engine existiert. Vorher wird das nicht behauptet.

## Regel 9: Kleine Pakete

Ein Task hat Owner, betroffene Zustände, Abhängigkeiten und ein Abnahmekriterium.

## Regel 10: Geschlossen bleibt geschlossen

Pre-0.1 hat keine offenen Produktentscheidungen. Eine neue Unklarheit wird ein Eintrag mit Status `VORGESCHLAGEN` und blockiert nur das Feature, das sie braucht. Geschlossene IDs werden ersetzt, nicht still umgedeutet.

## Regel 11: Doc-IDs

Ein Kommentar, der eine Regel zitiert (Regel, Vertrag, Invariante, Kanon), nennt genau eine registrierte ID und einen Kurzsatz: `// DOC-001: Kurzsatz.` für Erklärungen, `// INV-001: Kurzsatz.` für lokale Invarianten (Python `#`, Lua `--`). Reine Implementierungskommentare bleiben frei. Die Registry steht in `docs/00-governance/doc-id-contract.md`; Preflight prüft ID, Pfad, Anker und Owner und prueft im Diff jedes neue Regelzitat gegen die Registry. Bestehende Kommentare bleiben unangetastet.

## Regel 12: Kontext-Kompression und Distill-Reports im Verlauf (Pflicht)

Jede Kontext-Kompression dieses Chats wird als eigene Datei unter
`.agents/kompression/` abgelegt: `JJJJ-MM-TT-HHMM-<kurzthema>.md`. Der Ordner
ist lokale Ablage nach Regel 0e, gitignored und geraeteabhaengig: jede
Umgebung hat ihre eigenen Dateien, ein Pfad aus einem anderen Rechner ist hier
keine Wahrheit.

- Jede Datei traegt den vollstaendigen Verlauf in verdichteter Form: Auftrag,
gelesene Regeln und Vertraege, Stand von Baum und Pipeline (Last run, Runs,
Jobs, Exits), Entscheidungen mit Grund, offene Punkte und naechster Schritt.
Auch der scheinbar unwichtige Punkt bleibt drin; sonst verliert er in langen
Auftraegen seine Wichtigkeit.
- Vor dem Weiterarbeiten prueft der Main-Agent immer die letzte Datei, bei
langen Laeufen die letzten beiden, gegen den Baum. Was dort steht und nicht
mehr stimmt, wird korrigiert.
- Die Ablage ist ein Protokoll, keine zweite Wahrheit: widerspricht sie dem
Baum, gilt der Baum.

Geteilt wird nicht der Rohordner, sondern das Dokument:
`docs/00-governance/agent-verlauf.md` nennt je fertiger Kompression und je
fertigem Distill-Report eine Zeile mit Datum, Art, Lauf, Status und Link auf
ihr Dokument. `python3 scripts/preflight_verlauf.py --sammeln` schreibt fehlende
Dokumente und Zeilen und repariert abweichende; der Preflight blockt, solange
eine fertige lokale Datei fehlt, ein Dokument oder eine Zeile nicht zum
Artefakt passt. `--prune` loescht lokale Kompressionen erst, wenn Dokument und
Zeile in `HEAD` committet und im Upstream veroeffentlicht sind.
Je Artefakt liegt der vollstaendige Inhalt unter `verlauf/<ID>.md` mit
Digest; parallele Agenten lesen denselben Verlauf und denselben Report, ohne
dass ihnen lokale Job-Ordner fehlen oder als gemeinsam unterstellt werden.

## Regel 13: Audit am Ende jeder Phase (P0)

Jede Phase endet mit einem Auditbericht unter `audit/<phase>.md` nach
`audit/VORLAGE.md` und `docs/00-governance/audit-vertrag.md`: User-Aufgabe mit
`Stand:`, Ergebnis des letzten Audits mit Status je Auftrag und
`Offene Punkte: <n>`, zehn feste Kategorien mit Noten von 0.00 bis 10.00,
Gesamtnote als Mittel und ausschliesslich ausfuehrliche Umsetzungsauftraege
`A-NN` (was, wo, wie, Beleg; neue Doku ist kein Auftrag). Offene Punkte aus dem
letzten Audit blocken PR und Merge unabhaengig von der Note. Ausnahme ist keine
Ermessensfrage, sondern eine Datei: `config/audit-ausnahmen.json` nennt je
Punkt den Grund, der Inhaber steht als `von`, und `scripts/audit_abnahme.py`
blockt jede Ausnahme fuer einen Punkt, der nicht offen ist. Der Punkt bleibt
im Bericht `offen` und wird bei jeder Abnahme namentlich gedruckt. Der Audit
kommt von einem Subagenten, nicht vom Main-Agent selbst. Die Detailpflicht gilt fuer
Berichte nach `4170744`; die fuenf Berichte bis dahin bleiben Bestand.

`scripts/audit_pruefen.py` prueft jeden Bericht bei jedem Preflight und ueber
`make audit`; fehlende Kategorien, Noten ausserhalb 0.00-10.00, eine Zeile
ohne Kommando und `Exit <n>`, ein abweichendes Mittel, ein fehlender oder
nicht erreichter `Stand:`-Commit, ein fehlender Abgleich mit dem letzten
Audit, eine fehlende oder falsche Zeile `Offene Punkte: <n>` und ein nicht
ausfuehrlicher Auftrag blocken. Vor Push und Merge ist
`python3 scripts/audit_pruefen.py --abnahme pr` bzw. `--abnahme merge`
Pflicht; unter der Schwelle endet es mit Exit 1. Der Merge nach `main` laeuft ausschliesslich
ueber `scripts/abnahme_merge.sh`; es ruft `--abnahme merge` auf und bricht
unter der Schwelle ab. Ein CI gibt es nicht: Workflow- und Pipeline-Konfigurationen sind
entfernt, `.github/` und `.circleci/` existieren nicht. PR ab Gesamt 8.00 und keiner
Kategorie unter 7.00, Merge ab 8.00 und keiner unter 7.00, jeweils nur ohne
offenen Punkt aus dem letzten Audit. Ein Merge unter der Schwelle ist ein
Verstoss, kein Ermessen.
