# AGENTS.md

Last run: 33
## Regel 0: Pipeline-Ergebnisse uebernehmen (P0)

`Last run` ist kein Fortschrittszaehler, sondern das Commit-Signal fuer einen abgeschlossenen Arbeitszyklus. Bei jeder Aenderung der ID im Git-Diff gilt:

1. Alten und neuen Stand vergleichen und alle fehlenden Runs zwischen beiden IDs lesen, nicht nur den neuesten.
2. Je Run das Manifest und jeden urspruenglichen wie dynamischen Job lesen: Auftrag, Ergebnis, Log, Exit-Code, Fehler und Handoff-Kette.
3. Fehlende oder beschaedigte Resultate als Blockade melden, nicht als gelesen.
4. Nichts als geprueft betrachten, bevor es tatsaechlich geprueft wurde.
5. `completed_with_errors` ist ein abgeschlossener Run mit bekannten Fehlern; `running` ist kein Abschluss.
6. Die Ergebnisse sind gitignored: es gilt dasselbe lokale Arbeitsverzeichnis, ein Diff allein uebertraegt sie nicht.

Die `.agents`-Runtime setzt die ID genau einmal, nachdem Queue, Worker und Handoffs leer sind und jedes Ergebnis gespeichert ist. Laeufe zwischen alter und neuer ID gehoeren dazu, auch fehlgeschlagene.

Abgeschlossene Pipeline-Runs verschiebt die Rotation nach `.agents/agent_result/jobs/<run>/`; dort bleiben hoechstens fuenf Runs (`AGENT_RESULT_KEEP`). Ein laufender Run bleibt unter `.agents/agent_result/<run>`.

Verbindliche Arbeitsregeln. Bei Konflikt gilt diese Reihenfolge:

- Graphyfi AKTIV NUTZEN MEMORyS Aktuell halten [https://api.graphify.com/v1/mcp](https://api.graphify.com/v1/mcp)

- Co-Authored-By, Generated with Codebuff, 🤖, Generated with, ABSOLUT VERBOTEN ALS COMMIT ODER PR BODY IDENTITÄT IMMER VANNON091118 !

1. diese Datei
2. `docs/00-governance/engineering-guardrails.md`
3. `docs/00-governance/preflight-contract.md`
4. der eine Vertrag des betroffenen Systems
5. die Taskbeschreibung

Zahlen, Rezepte, Pools und Takt stehen in `content/`. Widerspricht ein Satz dort den JSON-Dateien, ist der Satz falsch.

## Regel 1: Deutsch

Dokumentation, Kommentare und Berichte sind Deutsch. Bezeichner im Code dürfen Englisch sein. APIs werden nicht künstlich übersetzt.

## Regel 2: Preflight NUR VOM FREEBUFF AGENT oder main agent NIEMALS VOM SUBAGENT

Vor und nach jeder Änderung `scripts/preflight.ps1` ausführen. Das Skript startet `scripts/preflight.py` und tut sonst nichts. Fehlt ein Python-Interpreter, endet der Lauf mit Blockade. Ein nicht ausgeführter Lauf ist kein bestandener Lauf.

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

## Regel 4: Hotzone

`hard_cap` in `config/loc-limits.json` ist die einzige harte Obergrenze: 500 nichtleere Zeilen je Datei, unabhängig von der Kategorie. Darunter werden Code- und Kommentarzeilen je Kategorie (Kern, Host, Tests, Skripte, Fassade, Zustandsmaschine, Doku) gemessen. Die Kategorie-Grenzen stehen berechnet in `config/loc-limits.json`: `hart` ist der gemessene Maximalwert, bei Kategorien mit `cap` der kleinere Wert aus Messung und Cap; `hot` ist `ceil(min + (max - min) * Ratio)` je Metrik; Kommentare rechnen analog mit `comment_cap`. Für leere Kategorien gelten die Fallback-Werte aus `config/preflight.json`; die harte Obergrenze steht nicht mehr dort. `enforce_limits` ist `true`. Über `hart` blockiert; eine Datei in der Hotzone darf gegenüber ihrer eingefrorenen Baseline in `config/loc-limits.json` nicht wachsen, eine neue Datei darf nicht in der Hotzone starten. Schrumpfen ist nur strikt unter dem eingefrorenen Wert erlaubt (Gleichstand zählt nicht), auch über einer Ausnahme-Grenze und ohne Git. Eine ungültige Grenzdatei blockiert einmal; die Dateivergleiche entfallen. Eine Kalibrierung ist ein eigener Schritt (`python scripts/loc_limits.py`) und wird im Diff geprüft; normales Arbeiten verschiebt keine Grenze. Über `hard_cap` blockiert auch Schrumpfen. Eine Ausnahme braucht Owner, Grund und Ablaufdatum; abgelaufene Ausnahmen blockieren.

## Regel 5: Ein Owner

Jedes System hat einen Owner in `docs/04-architecture/system-inventory.md`. Andere lesen Snapshots, stellen Queries und schicken Commands. Sie schreiben fremden Zustand nicht. Fassaden halten keinen Zustand, führen keine Regeln aus und machen keine I/O; sie verdrahten nur zum Owner.

## Regel 6: Eine Zustandsmaschine

Wiederholte Abläufe nutzen die Maschinen in `docs/05-simulation/state-machine-catalog.md`. Der Owner führt sie aus. Die 50-Zeilen-Grenze gilt nur für Definition und Transitionstabelle; der gemeinsame Runner ist Kern-Code. Events, die doppelt ankommen, ändern den Zustand kein zweites Mal.

## Regel 7: Simulation ist die Wahrheit

Darstellung individualisiert niemanden. Es gibt keine zweite Person, kein Teleportieren von Gütern, kein Geld ohne Buchung, keine Erkenntnis ohne Pool und Experiment, keine Herstellung ohne Rezept, Ort, Werkzeug und Material.

## Regel 8: Kein Fertig ohne Beleg

Ein Satz, eine Prüfung sei gelaufen, gilt nur mit dem Bericht. Ein grüner Parser ist kein Spiel. Visuelle Änderungen brauchen ein Bild aus der Engine, sobald eine Engine existiert. Vorher wird das nicht behauptet.

## Regel 9: Kleine Pakete

Ein Task hat Owner, betroffene Zustände, Abhängigkeiten und ein Abnahmekriterium.

## Regel 10: Geschlossen bleibt geschlossen

Pre-0.1 hat keine offenen Produktentscheidungen. Eine neue Unklarheit wird ein Eintrag mit Status `VORGESCHLAGEN` und blockiert nur das Feature, das sie braucht. Geschlossene IDs werden ersetzt, nicht still umgedeutet.

## Regel 11: Doc-IDs

Neue oder geänderte Erklärkommentare nennen genau eine registrierte ID und einen Kurzsatz: `// DOC-001: Kurzsatz.` für Erklärungen, `// INV-001: Kurzsatz.` für lokale Invarianten (Python `#`, Lua `--`). Die Registry steht in `docs/00-governance/doc-id-contract.md`; Preflight prüft ID, Pfad, Anker und Owner. Bestehende Kommentare bleiben vorerst unangetastet.
