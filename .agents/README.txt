WERKBANK .agents
===============

Rollen, die Freebuff nicht als Sub-Agent anbietet, laufen hier unabhaengig:
lokal, im Hintergrund oder als CI-Matrix. Echter NVIDIA-Endpunkt, kein Mock.
Die Rollen aendern keine Dateien: sie lesen, suchen, pruefen und berichten.
Basher, Preflight und Gate fuehren echte Befehle aus; der Basher darf bauen
(make) und mehrere gezielte Laeufe kombinieren, aber keine Schreibbefehle,
Umleitungen oder Secret-Pfade.

1M-Kontext
----------
Das 120B-Thinking-Modell liest betroffene Dateien vollstaendig und verdichtet
selbst: zurueck kommt nur, was der Auftraggeber braucht, mit Pfad:Zeile.
Der Main-Agent muss die Dateien dafuer nicht selbst oeffnen. Jeder Lauf ist
einmalig, endet mit seinem Ergebnis und setzt die Vorlage zurueck; Schluessel
liegen in .agents/.env und rotieren bei 429.

Was Freebuff selbst kann, wird hier nicht nachgebaut
----------------------------------------------------
- Reviewer und Audit: freebuff_auditor (nativ).
- Websuche und Recherche im Netz: researcher_web, web_search, read_url (nativ).
- Denken, Planen und Editieren am Baum: der Root-Agent.

Die Werkbank deckt die fehlenden Spawn-Rollen ab: Kontextsammler, Denker,
Code-Recherche, Editor (nur Diff-Vorschlag), Dateifinder, Basher, Code-Sucher,
Preflight und Gate.

Rollen
------
| Rolle         | Zweck                                                        | Werkzeuge                          |
|---------------|--------------------------------------------------------------|------------------------------------|
| file-picker   | ordnet eine Aufgabe Dateien zu, mit Grund und Risiko         | list_dir, search_code, read_file   |
| code-searcher | findet Stellen zu einem Muster, ohne Bewertung               | search_code, read_file             |
| kontext       | liefert die Karte eines Bereichs samt bindenden Vertraegen   | list_dir, read_file, search_code   |
| code-researcher | beantwortet eine Code-Frage mit Pfad:Zeile als Beleg       | search_code, read_file             |
| thinker       | zerlegt eine Frage, nennt Belege und Abbruchkriterien        | keine                              |
| editor        | schlaegt einen Unified-Diff vor, schreibt ihn nicht          | read_file, search_code, list_dir   |
| basher        | beweist Builds/Tests mit echten Befehlen und Exit-Codes     | run_command                        |
| preflight     | fuehrt eine Repository-Pruefung aus und berichtet das Urteil | run_command                        |
| gate          | fuehrt eine benannte Abnahme aus und berichtet PASS/FAIL     | run_command                        |

Die Werkbank haengt nicht an Freebuff: Rollen, Runner und CI liegen
vollstaendig in .agents und laufen mit Node und NVIDIA-Keys. Spielcode,
Governance und Vertraege werden nur gelesen, nie geaendert.

Einrichten: nur .env ausfuellen
-------------------------------
1. Vorlage kopieren und fuellen:

   cp .agents/.env.example .agents/.env

   Eine Quelle genuegt: AGENT_KEYS (Liste), AGENT_KEYS_FILE (Pfad zu einer
   Notizdatei mit NVIDIA-Tokens, Praefix nvapi) oder NVIDIA_API_KEY. Bestehende
   Umgebungsvariablen haben Vorrang, leere Werte werden ignoriert.

2. Umgebung pruefen:

   node .agents/ci/doctor.mjs
   node .agents/ci/doctor.mjs --ping

   Der Doctor zeigt Node-Version, .env-Status, Anzahl der Schluessel, Modell
   und Basis-URL. Er gibt nie einen Schluesselwert aus. --ping macht genau
   einen Aufruf und meldet nur den HTTP-Status.

3. Auftragsvorlagen anlegen (einmalig, ergaenzt fehlende Felder):

   node .agents/ci/run.mjs --init

.gitignore schliesst .agents/.env aus; eingecheckt wird nur .env.example.

Auftrag stellen
---------------
Jede Rolle hat eine Vorlage unter .agents/jobs/<rolle>.json mit leeren Feldern.
Felder fuellen, dann starten:

   node .agents/ci/run.mjs --role file-picker
   node .agents/ci/run.mjs --role basher --set befehl="ls scripts"

Ablauf: run.mjs schreibt prompt.txt und job.json in ein neues Laufverzeichnis,
startet llm.mjs, dieses ruft NVIDIA auf und legt run.log und exit.json ab.
Nach dem Start wird der Auftrag in der Vorlage automatisch geleert; der
naechste Auftrag beginnt ohne Altlast. Die gefuellten Felder stehen weiter
in artifacts/agents/runs/<id>/job.json.

Modi
----
- llm:  Standard. Agentenschleife gegen NVIDIA mit der Werkzeugliste der Rolle.
- dry:  Prompt rendern, nichts ausfuehren.
- check: festes Skript ausfuehren; braucht das Feld befehl (basher, preflight, gate).

Ergebnisse und Pollen
---------------------
Jeder erfolgreiche Lauf legt sein Ergebnis unter .agents/agent_result/<rolle>/
ab: ergebnis.md (Antwort), auftrag.json (Felder und Prompt), meta.json und
run.log. Ein erfolgreicher Lauf ersetzt das Ergebnis atomar; ein Fehllauf
laesst das letzte gute stehen. Ergebnisse anderer Rollen werden geloescht,
sobald ihre neueste Datei aelter als 24 Stunden ist; numerische Run-Ordner bleiben fuer die P0-Uebernahme stehen. Der Ordner ist
gitignored und gehoert nicht ins Repository. Check-Laeufe (basher, gate,
preflight) veroeffentlichen Exit-Code und Protokoll ebenfalls.

   node .agents/ci/run.mjs --role kontext --set auftrag="..." &
   node .agents/ci/poll.mjs                  # Tabelle aller Laeufe
   node .agents/ci/poll.mjs --id <id> --tail 60
   tail -f artifacts/agents/runs/<id>/run.log
   cat artifacts/agents/runs/<id>/exit.json

exit.json erscheint erst am Ende; sein Fehlen heisst: laeuft noch oder wurde
abgebrochen. run.mjs schreibt pid.json; ein Timeout beendet den Baum ueber
diese PID.

Context Factory (dynamische Kette)
----------------------------------
   node .agents/ci/factory.mjs --task "..." --size klein --wait
   node .agents/ci/factory.mjs --task "..." --stages 5 --wait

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
publish. Sie lesen nur und schreiben nichts in den Baum.

Pipeline (async, Inbox, zwei Worker)
------------------------------------
   node .agents/ci/pipeline.mjs --submit plan.json    # sofort zurueck
   node .agents/ci/pipeline.mjs --status
   node .agents/ci/pipeline.mjs --resume
   node .agents/ci/pipeline.mjs --plan plan.json      # manuell, wartet

--submit legt den Auftrag in .agents/inbox, startet bei Bedarf den Daemon und
kehrt sofort zurueck. Der Daemon haelt das Lock-Verzeichnis .agents/runtime.lock, verarbeitet die
Inbox nacheinander und startet hoechstens zwei Worker. Jeder Worker bekommt
eine exklusive Key-Lease (.agents/keys/key-<n>.lock, AGENT_KEY_INDEX); ohne
freie Lease wartet der Job.

Ein Plan ist JSON: {"name":"...","jobs":[{"rolle":"basher","modus":"check",
"felder":{"befehl":"..."}}]}. Jede Rolle mit Handoff-Recht darf eine Zeile
   HANDOFF {"rolle":"gate","modus":"check","felder":{...}}
schreiben. Die Runtime validiert Zielrolle, Modus, Tiefe
(max 3), Job-Obergrenze (20) und Duplikate, bevor sie den Folgeauftrag
einreiht. Agenten starten niemals selbst Prozesse.

Ergebnisse liegen unveraenderlich unter
.agents/agent_result/<run>/jobs/<nr>/{job.json,result.md,run.log,exit.json}.
Der Finalizer setzt Last run in AGENTS.md genau einmal, nachdem Queue, Worker
und Handoffs leer sind: success oder completed_with_errors. Ein Absturz oder
offener Worker ist kein Abschluss; --resume beendet alte Prozesse und setzt
laufende Jobs erneut in die Queue. Last run ist das Commit-Signal, kein
Fortschrittszaehler (P0 in AGENTS.md).

CI-Matrix (ueber die Runtime)
----------------------------
   node .agents/ci/ci.mjs --matrix ci/matrix.json --ci

ci.mjs startet keine Agenten mehr selbst: es schreibt die Matrix als Plan und
uebergibt sie der Runtime, die hoechstens zwei Worker startet. Je Matrixlauf
entstehen plan.json und summary.json unter artifacts/agents/ci/; die
Job-Ergebnisse liegen im Run unter .agents/agent_result/<run>/jobs/. Ein Run
hat eine feste Frist (AGENT_RUN_TIMEOUT, Default 3600s); danach werden offene
und laufende Jobs als Fehler 124 abgeschlossen. Run-Verzeichnisse werden
exklusiv angelegt und nie ueberschrieben; ein Daemon ohne Lock-Eigentum
schreibt nicht mehr.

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
- Schluessel stehen nur in .agents/.env oder in der Umgebung, nie im Baum.
- run.log zeigt Schluessel nur als key#1, key#2, ... . Umgebungsabfragen
  (env, printenv, $AGENT_KEYS, process.env) und Secret-Pfade blockt der Guard.
- Agenten koennen .agents/.env und .cloud-attachments nicht lesen: read_file,
  list_dir, search_code und der Befehlsschutz verweigern sie.
- .agents/.gitignore haelt .env und lokale Laeufe aus dem Repository.
- Vor dem Veroeffentlichen: node .agents/ci/pipeline.mjs --status und das
  Manifest des letzten Runs lesen.

Belege (01.12.2026)
-------------------
- Pipeline: RUN=3, drei Jobs, zwei Worker; Handoff basher->gate wurde als
  Job 003 mit herkunft=001 ausgefuehrt, Last run 1 -> 3.
- Fehlerfall: ungueltiger Key -> Job fehler Exit 3, keine Handoffs,
  Last run 4 -> 5, Protokoll mit ROUTE key#1 HTTP 403.
- basher: TOOL run_command "echo engine-ok" -> EXIT=0, Ausgabe engine-ok.
- code-searcher: "Kernbibliothek fehlt" -> scripts/parity_core.py:51.
- file-picker: "Ticklaenge" -> 10 Dateien mit Grund und Sicherheit.
- kontext: Einstieg Simulationskern -> Karte, drei Punkte als "ungeprueft".
- code-researcher: "Wo wird ticks_per_day gelesen?" -> Pfad:Zeile-Belege.
- thinker: "Risiken eines zweiten Tick-Pfads" -> Plan mit Abbruchkriterium.
- editor: "Exit-Code von preflight.py" -> Unified-Diff auf scripts/preflight.py:250.
- Ergebnisse 01.12.: file-picker, kontext, code-researcher, thinker, editor,
  code-searcher, basher je Exit 0; Antworten unter .agents/agent_result/<id>/,
  mit Pfad:Zeile belegt (code-researcher: world_core.c:270/273, world_commands.c:184).
- preflight: PASS am 01.12.2026, keine Blockaden.
- gate: verify_ssot alle PASS, Exit 0.
- Key-Routing real: key#1 401 -> key#2 200 in einem Lauf, Exit 0.

Grenzen
-------
- Die Werkbank ist read-only per Auftrag und Werkzeugliste, keine Sandbox.
  Der Guard blockt Schreibbefehle, Umleitungen und Programmtext-Flags; ein
  entschlossener Befehl kann ihn umgehen. Keine fremden Repos damit bespielen.
- Die Rollen sind Prompts, keine Garantie: Modellverhalten schwankt. Jede
  Behauptung braucht den Beleg aus run.log oder exit.json.
- Ohne Schluessel endet jeder llm-Lauf mit Exit 2 und klarer Meldung; die
  Gates laufen weiterhin ohne Netz.
- basher und code-searcher sind in dieser Freebuff-Sitzung nicht als
  Sub-Agent spawnbar (spawn_agents kennt nur researcher-web und
  freebuff-auditor). Genau dafuer existiert die Werkbank. Wer sie doch
  spawnen will, braucht eine Umgebung, die diese Agententypen registriert;
  alternativ lassen sich run_terminal_command und code_search direkt nutzen.
