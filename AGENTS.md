# AGENTS.md

Verbindliche Arbeitsregeln. Bei Konflikt gilt diese Reihenfolge:

1. diese Datei
2. `docs/00-governance/engineering-guardrails.md`
3. `docs/00-governance/preflight-contract.md`
4. der eine Vertrag des betroffenen Systems
5. die Taskbeschreibung

Zahlen, Rezepte, Pools und Takt stehen in `content/`. Widerspricht ein Satz dort den JSON-Dateien, ist der Satz falsch.

## Regel 1: Deutsch

Dokumentation, Kommentare und Berichte sind Deutsch. Bezeichner im Code dürfen Englisch sein. APIs werden nicht künstlich übersetzt.

## Regel 2: Preflight

Vor und nach jeder Änderung `scripts/preflight.ps1` ausführen. Das Skript startet `scripts/preflight.py` und tut sonst nichts. Fehlt ein Python-Interpreter, endet der Lauf mit Blockade. Ein nicht ausgeführter Lauf ist kein bestandener Lauf.

Der Lauf muss:

1. den Worktree erfassen, auch ohne Git (Bootstrap, dann Warnung statt Abbruch)
2. neue, geänderte und gelöschte Dateien nennen
3. nichtleere Zeilen gegen die Hotzone stellen; Schrumpfen über der Grenze ist kein Block
4. Arbeitsmarker nur als ganze Wörter finden
5. JSON, Markdown-Links und die Kanonprüfung wirklich ausführen
6. eine unlesbare Datei als Block melden, nicht als sauber
7. einen Bericht mit PASS, WARN oder BLOCK schreiben, außerhalb des Scans

**WARN sind BLOCK.** Eine Warnung hat keine Alternative außer sofortiger Behebung. Ein Lauf mit WARN ist kein bestandener Lauf. Vor jedem Commit muss Preflight PASS melden. Niemals mit WARN commiten, mergen oder pushen.

## Regel 3: Kein Selbstcommit

Preflight committet, pusht und merged nicht. `never_auto_commit` muss wahr sein. Ein Commit braucht eine menschliche Freigabe, außer die laufende Anweisung des Menschen sagt ausdrücklich, ein Repository anzulegen.

## Regel 4: Hotzone

500 nichtleere Zeilen je Datei, konfiguriert in `config/preflight.json`. Wächst eine Datei über die Grenze, wird sie geteilt, bevor Features dazukommen. Schrumpfen ist erlaubt. Eine Ausnahme braucht Grund, Owner und Ablaufdatum.

## Regel 5: Ein Owner

Jedes System hat einen Owner in `docs/04-architecture/system-inventory.md`. Andere lesen Snapshots, stellen Queries und schicken Commands. Sie schreiben fremden Zustand nicht.

## Regel 6: Eine Zustandsmaschine

Wiederholte Abläufe nutzen die Maschinen in `docs/05-simulation/state-machine-catalog.md`. Der Owner führt sie aus. Events, die doppelt ankommen, ändern den Zustand kein zweites Mal.

## Regel 7: Simulation ist die Wahrheit

Darstellung individualisiert niemanden. Es gibt keine zweite Person, kein Teleportieren von Gütern, kein Geld ohne Buchung, keine Erkenntnis ohne Pool und Experiment, keine Herstellung ohne Rezept, Ort, Werkzeug und Material.

## Regel 8: Kein Fertig ohne Beleg

Ein Satz, eine Prüfung sei gelaufen, gilt nur mit dem Bericht. Ein grüner Parser ist kein Spiel. Visuelle Änderungen brauchen ein Bild aus der Engine, sobald eine Engine existiert. Vorher wird das nicht behauptet.

## Regel 9: Kleine Pakete

Ein Task hat Owner, betroffene Zustände, Abhängigkeiten und ein Abnahmekriterium.

## Regel 10: Geschlossen bleibt geschlossen

Pre-0.1 hat keine offenen Produktentscheidungen. Eine neue Unklarheit wird ein Eintrag mit Status `VORGESCHLAGEN` und blockiert nur das Feature, das sie braucht. Geschlossene IDs werden ersetzt, nicht still umgedeutet.
