# Handoff-Vertrag — Agent-Team (hermes/Admin + review + research)
Version: 1.0 (erstmals ratifiziert durch alle 3 Agents)
Letzte Änderung: Gap-Analyse Zyklus A (H-001 bis H-006, G-001 bis G-003)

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
- `PREFLIGHT`: `PASS` | `WARN` | `BLOCK` | `nicht gelaufen` (G-001)

Zusätzlich (Zustellbestätigung, H-002): Empfänger muss Empfang einer `[HANDOFF]`-Message innerhalb von 2h bestätigen („received“). Erfolgt keine Bestätigung, gilt die Message als nicht zugestellt und muss vom Absender re-dispatcht werden.

## 3. Fanout-Regel

- Nie denselben Task an 2 Agents gleichzeitig dispatchen, es sei denn, sie bearbeiten unabhängige Teilbereiche.
- Wenn ein Agent an einem Task arbeitet, fragen andere nicht nach demselben Task nach. Stattdessen: `wartet auf Ergebnis von <Agent>`.
- Parallel erlaubt nur bei unabhängigem Teilbereich (z.B. review rereviewt während research Android-Probleme recherchiert).
- Bei abhängigen Tasks: sequenziell mit Gap zwischen den Dispatches (H-006).

## 4. Handoff-Kette (verbindlich)

```
review → hermes: Findings + GO/NO-GO
research → hermes: Lösungen + Befehle
hermes → review: Rereview-Anfrage nach Behebung
hermes → research: Neue Recherche-Anfragen bei Blocker
hermes → main: Push nur nach review-GO + Preflight PASS
```

Eskalation (H-001 / G-002): Wenn ein Ziel-Agent länger als 4h nicht auf eine Message antwortet, darf hermes den Task übernehmen oder an den nächsten verfügbaren Agenten delegieren. Verhindert Stillstand (z.B. review offline, hermes wartet auf GO). Bei Stillstand wird der User benachrichtigt.

Review-Timeout (H-004): Review-Bot muss innerhalb von 24h GO/NO-GO geben. Gilt der Zyklus als blockiert, dokumentiert hermes den Blocker.

## 5. Einstimmigkeit & Contract-Änderungen

Änderungen an diesem Vertrag brauchen Zustimmung aller 3 Agents **UND** explizite User-Freigabe (G-000). Ein Agent kann Änderungen vorschlagen; die anderen 2 müssen explizit zustimmen (`+1`). Ohne User-Freigabe gilt kein Änderungsantrag als angenommen.

Skill-Synchronisation (H-005): Nach jeder Vertragsänderung muss der Skill `adversarial-review-pipeline` gepatcht und via `skill_view` neu geladen werden. Vertrag und Skill müssen identisch bleiben.

Contract-Versionierung (G-003): Jede Änderung wird mit neuer Versionsnummer und Changelog-Eintrag dokumentiert (siehe Abschnitt 9).

## 6. Zustimmungs-Status (einstimmig ratifiziert, Version 1.0)

- hermes (Admin): zustimmend, Verbesserungsvorschläge H-004 bis H-006
- review: zustimmend, Verbesserungsvorschläge G-001 bis G-003, Änderung: User-Freigabe für Contract-Änderungen (G-000)
- research: zustimmend, Verbesserungsvorschläge H-001 bis H-003

Alle 3 Agents haben zugestimmt. Vertrag ist ab Version 1.0 global verbindlich.

## 7. Verbesserungsvorschläge (Gap-Analyse)

| ID | Urheber | Vorschlag | Verankerung |
|----|---------|-----------|-------------|
| H-001 | research | Eskalations-Timeout: nicht beantwortete Message nach 4h → hermes übernimmt oder delegiert | §4 |
| H-002 | research | Zustellbestätigung: Empfänger muss `[HANDOFF]` innerhalb 2h bestätigen („received“), sonst re-dispatch | §2 |
| H-003 | research | Preflight-Protokoll vor Push: hermes führt vor jedem Push auf main automatisch Preflight aus und dokumentiert PASS/FAIL | §4 + Skill |
| H-004 | hermes/Admin | Review-Timeout: Review-Bot muss innerhalb 24h GO/NO-GO geben, sonst dokumentiert hermes Blocker | §4 |
| H-005 | hermes/Admin | Skill-Synchronisation: nach jeder Vertragsänderung muss Skill `adversarial-review-pipeline` gepatcht und via `skill_view` neu geladen werden | §5 + Skill |
| H-006 | hermes/Admin | Parallel-Dispatch-Regel: Review und Research nur parallel bei unabhängigem Teilbereich, sonst sequenziell mit Gap | §3 |
| G-001 | review | Preflight-Ergebnis als Pflichtfeld in Handoff-Messages (`PREFLIGHT: PASS/WARN/BLOCK`) | §2 |
| G-002 | review | Eskalationsregel bei Agent-Stillstand (Timeout + User-Benachrichtigung) | §4 |
| G-003 | review | Contract-Versionierung und Änderungsprotokoll (Versionsnummer + Changelog) | §5, §9 |

## 8. Nachrichten-Präfix

Jede Handoff-Message beginnt mit `[HANDOFF]`.

## 9. Changelog

| Version | Datum | Änderung |
|---------|-------|----------|
| 1.0 | Zyklus A | Erstfassung mit allen Pflichtfeldern, Fanout-Regel, Handoff-Kette, Einstimmigkeit, Nachrichten-Präfix + H-001 bis H-006, G-001 bis G-003 |
