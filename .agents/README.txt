WERKBANK .agents
===============

Rollen, die Freebuff nicht als Sub-Agent anbietet, laufen hier unabhaengig:
lokal, im Hintergrund oder als CI-Matrix. Echter NVIDIA-Endpunkt, kein Mock.
Die Rollen aendern keine Dateien: sie lesen, suchen, pruefen und berichten.
Basher, Preflight und Gate fuehren genau einen Befehl aus; der darf bauen
(make), aber keine Schreibbefehle, Umleitungen oder Secret-Pfade.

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
| file-picker   | ordnet eine Aufgabe Dateien zu, mit Grund und Sicherheit     | list_dir, search_code, read_file   |
| code-searcher | findet Stellen zu einem Muster, ohne Bewertung               | search_code, read_file             |
| kontext       | liefert die Karte eines Bereichs samt bindenden Vertraegen   | list_dir, read_file, search_code   |
| code-researcher | beantwortet eine Code-Frage mit Pfad:Zeile als Beleg       | search_code, read_file             |
| thinker       | zerlegt eine Frage, nennt Belege und Abbruchkriterien        | keine                              |
| editor        | schlaegt einen Unified-Diff vor, schreibt ihn nicht          | read_file, search_code, list_dir   |
| basher        | fuehrt genau einen Befehl aus, rohe Ausgabe, echter Exit     | run_command                        |
| preflight     | fuehrt eine Repository-Pruefung aus und berichtet das Urteil | run_command                        |
| gate          | fuehrt eine benannte Abnahme aus und berichtet PASS/FAIL     | run_command                        |

Zu jeder Rolle liegt ein Freebuff-Manifest .agents/<rolle>.mjs mit id,
model, toolNames und inputSchema. run.mjs laedt diese Dateien nicht; sie
dienen der Registrierung als Sub-Agent in einer Freebuff-Umgebung und
beschreiben dieselbe Rolle noch einmal in der dortigen Form.

Einrichten: nur .env ausfuellen
-------------------------------
1. Vorlage kopieren und fuellen:

   cp .agents/.env.example .agents/.env

   Eine Quelle genuegt: AGENT_KEYS (Liste), AGENT_KEYS_FILE (Pfad zu einer
   Notizdatei mit NVIDIA-Tokens, Praefix nvapi) oder NVIDIA_API_KEY. Bestehende
   Umgebungsvariablen haben Vorrang, leere Werte werden ignoriert.

2. Umgebung pruefen:

   node .agents/doctor.mjs
   node .agents/doctor.mjs --ping

   Der Doctor zeigt Node-Version, .env-Status, Anzahl der Schluessel, Modell
   und Basis-URL. Er gibt nie einen Schluesselwert aus. --ping macht genau
   einen Aufruf und meldet nur den HTTP-Status.

3. Auftragsvorlagen anlegen (einmalig, ergaenzt fehlende Felder):

   node .agents/run.mjs --init

.gitignore schliesst .agents/.env aus; eingecheckt wird nur .env.example.

Auftrag stellen
---------------
Jede Rolle hat eine Vorlage unter .agents/jobs/<rolle>.json mit leeren Feldern.
Felder fuellen, dann starten:

   node .agents/run.mjs --role file-picker
   node .agents/run.mjs --role basher --set befehl="ls scripts"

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

Hintergrund und Pollen
----------------------
Ergebnisse
----------
Jeder erfolgreiche Lauf legt sein Ergebnis unter .agents/agent_result/<rolle>/
ab: ergebnis.md (Antwort), auftrag.json (Felder und Prompt), meta.json und
run.log. Beim Start wird das alte Ergebnis der gestarteten Rolle entfernt,
damit Freebuff nie die Antwort auf den vorigen Auftrag liest; Ergebnisse
anderer Rollen werden geloescht, sobald ihre neueste Datei aelter als
24 Stunden ist. Der Ordner ist gitignored und gehoert nicht ins Repository.

   node .agents/run.mjs --role kontext --set auftrag="..." &
   node .agents/poll.mjs                  # Tabelle aller Laeufe
   node .agents/poll.mjs --id <id> --tail 60
   tail -f artifacts/agents/runs/<id>/run.log
   cat artifacts/agents/runs/<id>/exit.json

exit.json erscheint erst am Ende; sein Fehlen heisst: laeuft noch oder wurde
abgebrochen. run.mjs schreibt pid.json; ein Timeout beendet den Baum ueber
diese PID.

CI-Matrix (parallel, ohne Freebuff)
-----------------------------------
   node .agents/ci.mjs --matrix ci/matrix.json --ci      # parallel
   node .agents/ci.mjs --matrix ci/matrix.json --sequenziell

Die Matrix startet alle Jobs gleichzeitig, sammelt je Job ein Verzeichnis mit
run.log, exit.json, prompt.txt und job.json unter
artifacts/agents/ci/<zeit>-<matrix>/ und schreibt summary.json. Der
Gesamt-Exit ist 1, sobald ein Job scheitert. ci/matrix.json enthaelt neun
Jobs: drei Gates (Preflight, SSOT, Doc-IDs) und sechs Agentenlaeufe. Ein Job
mit "allein": true laeuft vor der Parallelwelle; so baut der Preflight, ohne
dass gleichzeitige Laeufe den Linker blockieren.
CI laeuft ueber ci.mjs; Workflow-Dateien gehoeren nicht zum Baum. Wer die
Matrix in eine eigene Pipeline haengt, gibt AGENT_KEYS als Secret mit
(kommagetrennt). Ohne Schluessel enden die llm-Jobs mit Exit 2, die Gates
bleiben gruen.

Schluessel, Drosselung, Routing
-------------------------------
- Modell: nvidia/nemotron-3.5-super-vl-120b-a12b, Endpunkt
  https://integrate.api.nvidia.com/v1 (per /v1/models geprueft).
- Bis zu 32k Ausgabetokens, bei abgeschnittener Antwort waechst das Budget
  schrittweise bis 65k. AGENT_STEPS begrenzt die Werkzeugschritte (Standard 64); nach der Grenze folgt eine Zusammenfassung ohne Werkzeuge. Dateien werden vollstaendig gelesen (bis 2 MB je Datei), Suchausgaben bis 200k Zeichen; das Modell verdichtet selbst auf Pfad:Zeile.
- 401/403: sofort der naechste Schluessel.
- 429: ohne Wartezeit der naechste Schluessel (Key-Routing).
- Netzfehler und 5xx: kurze Pause, dann naechster Schluessel, zwei Runden.
- 200 ohne content (nur reasoning): gilt als Fehlversuch und routet weiter.
- Sind alle Schluessel gescheitert: Exit 3 mit dem letzten Fehler, nie mit
  einem Schluesselwert.

Secrets
-------
- Schluessel stehen nur in .agents/.env oder in der Umgebung, nie im Baum.
- run.log zeigt Schluessel nur als key#1, key#2, ... . Umgebungsabfragen
  (env, printenv, $AGENT_KEYS, process.env) und Secret-Pfade blockt der Guard;
  der Selbsttest prueft alle Laufprotokolle auf NVIDIA-Tokens.
- Agenten koennen .agents/.env und .cloud-attachments nicht lesen: read_file,
  list_dir, search_code und der Befehlsschutz verweigern sie.
- Der Selbsttest prueft den ganzen .agents-Baum auf NVIDIA-/sk-Tokens.
- .agents/.gitignore haelt .env und lokale Laeufe aus dem Repository.
- Vor dem Veroeffentlichen: node .agents/run.mjs --self-test.

Belege (01.12.2026)
-------------------
- Selbsttest: SELFTEST PASS (20 PASS, 0 SKIP, 0 FAIL).
- CI-Matrix: MATRIX=repo JOBS=9, GESAMT=0, DAUER_MS=121458 (Preflight allein
  41 s, dann Parallelwelle), Jobdauern 0,3 s bis 77,9 s.
- Sequenziell: DAUER_MS=8750 auf ci/timing.json.
- basher: TOOL run_command "echo engine-ok" -> EXIT=0, Ausgabe engine-ok.
- code-searcher: "Kernbibliothek fehlt" -> scripts/parity_core.py:51.
- file-picker: "Ticklaenge" -> 10 Dateien mit Grund und Sicherheit.
- kontext: Einstieg Simulationskern -> Karte, drei Punkte als "ungeprueft".
- code-researcher: "Wo wird ticks_per_day gelesen?" -> Pfad:Zeile-Belege.
- thinker: "Risiken eines zweiten Tick-Pfads" -> Plan mit Abbruchkriterium.
- editor: "Exit-Code von preflight.py" -> Unified-Diff auf scripts/preflight.py:250.
- Ergebnisse 01.12.: file-picker, kontext, code-researcher, thinker, editor,
  code-searcher, basher je Exit 0; Antworten unter .agents/agent_result/<rolle>/,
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
