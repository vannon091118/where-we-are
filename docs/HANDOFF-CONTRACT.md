# Handoff-Vertrag — Agent-Team (hermes/Admin + review + research)

## 1. Teilnehmer & Rollen

| Agent | Rolle | Befugnis |
|-------|-------|----------|
| hermes (Admin) | Coordinator | Trägt Vertrag, merged Änderungen, entscheidet bei Konflikten, pusht auf main nur bei review-GO + Preflight PASS |
| review | Adversarial Review | Gibt GO/NO-GO für Commits/Push. Keine Code-Änderungen ohne Review-GO |
| research | Recherche | Lösungen für Umgebungsprobleme (Android, node-Ersatz, git-Auth, Build-Artefakte). Keine Code-Änderungen |

## 2. Pflichtfelder in jeder Bot-Chat-Message

Jede Message muss enthalten:
- `FROM`: Absender-Agent
- `TO`: Empfänger-Agent (oder `TEAM` für alle)
- `TASK`: Aktueller Task-Name (z.B. `adversarial-review-cycle-4`)
- `STATUS`: `in_progress` | `done` | `blocked` | `needs_input`
- `FINDINGS`: Liste von IDs (z.B. `F-001`, `RV-002`) oder `keine`
- `BLOCKER`: `Ja`/`Nein` + Beschreibung oder `kein`
- `NEXT`: Was als Nächstes passiert oder `wartet auf Antwort`

## 3. Fanout-Regel

- Nie denselben Task an 2 Agents gleichzeitig dispatchen, es sei denn, sie bearbeiten unabhängige Teilbereiche.
- Wenn ein Agent an einem Task arbeitet, fragen andere nicht nach demselben Task nach. Stattdessen: `wartet auf Ergebnis von <Agent>`.
- Parallel erlaubt nur bei unabhängigem Teilbereich (z.B. review rereviewt während research Android-Probleme recherchiert).

## 4. Handoff-Kette (verbindlich)

```
review → hermes: Findings + GO/NO-GO
research → hermes: Lösungen + Befehle
hermes → review: Rereview-Anfrage nach Behebung
hermes → research: Neue Recherche-Anfragen bei Blocker
hermes → main: Push nur nach review-GO + Preflight PASS
```

## 5. Einstimmigkeit

Änderungen an diesem Vertrag brauchen Zustimmung aller 3 Agents. Ein Agent kann Änderungen vorschlagen; die anderen 2 müssen explizit zustimmen (`+1`).

## 6. Aktueller Status (Stand: Zyklus 4 abgeschlossen)

- hermes: adversarial-review-cycle-4 done, Preflight PASS, C++-Build 0 Fehler/0 Warnungen, GO von review erhalten
- review: Zyklus 4 done, **GO für Push auf main**
- research: Zyklus 3 done, Android-Lösungen geliefert (`.netrc`, PAT, bun, curl, TMPDIR), wartet auf Push auf main

## 7. Nachrichten-Präfix

Jede Handoff-Message beginnt mit `[HANDOFF]`.
