# Handoff-Vertrag — Agent-Team (hermes/Admin + review + research)
Version: 1.2 (externen Agenten konsolidiert, Zyklus B)
Letzte Änderung: Gap-Analyse Zyklus B (externer/non-spawnable Agent, Cloud) + Review-Vorschläge X-001 bis X-003

## 1. Teilnehmer & Rollen

| Agent | Rolle | Befugnis |
|-------|-------|----------|
| hermes (Admin) | Coordinator | Trägt Vertrag, merged Änderungen, entscheidet bei Konflikten, pusht auf main nur bei review-GO + Preflight PASS |
| review | Adversarial Review | Gibt GO/NO-GO für Commits/Push. Keine Code-Änderungen ohne Review-GO |
| research | Recherche | Lösungen für Umgebungsprobleme (Android, node-Ersatz, git-Auth, Build-Artefakte). Keine Code-Änderungen |
| externer Agent | beliebig | Kann kein eigenes `hermes -p <name>` Bot-Profil betreiben (Cloud, no-spawn). Nutzt Datei-Mailbox + Claims |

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

## 6. Externe / non-spawnable Agenten (Cloud)

Ein Agent, der kein eigenes `hermes -p <name>` Bot-Profil betreiben kann (z.B. in der Cloud, kein spawn-Fähigkeit), nimmt am Handoff-Vertrag über Datei-basierte Kanäle teil:

### 6.1 Mailbox für Nachrichten (X-001)
Der externe Agent schreibt seine `[HANDOFF]`-Message als Datei in:
```
.docs/handoff/mailbox/<externer-agent-name>-<zeitstempel>.md
```
oder als JSON:
```
.docs/handoff/mailbox/<externer-agent-name>-<zeitstempel>.json
```
Die Datei enthält dieselben Pflichtfelder wie eine Bot-Chat-Message (FROM/TO/TASK/STATUS/FINDINGS/BLOCKER/NEXT/PREFLIGHT).

Bot-Agents lesen Mailbox-Dateien via `read_file`/`search_files` statt auf Bot-Chat zu warten. Die Mailbox ist der einzige gemeinsame Kanal ohne externe Infrastruktur.

### 6.2 Claim-Mechanismus gegen Inkonsistenzen (X-002)
Eine Status-Datei `docs/handoff/claims.json` verwaltet Datei-Claims:
```json
{
  "claims": {
    "cpp-core/src/world.c": {"agent": "externer-agent-x", "claimed_at": "2026-11-28T14:30:00Z", "ttl_minutes": 30}
  }
}
```
Ein Agent trägt sich vor Dateiänderungen ein (Pfad, Timestamp, TTL z.B. 30 Min). Andere Agents prüfen die Datei vor dem Schreiben. Bei Overlap arbeitet der zuerst claimende Agent sequenziell; der zweite wartet oder weicht auf unabhängige Teilbereiche aus. Nach Fertigstellung oder TTL-Ablauf wird der Claim freigegeben.

**Regel:** Parallele Arbeit nur bei disjunktem Datei-Overlap. Bei Overlap: sequenziell, der spätere Agent wartet bis der frühere freigibt.

### 6.3 Status-Sichtbarkeit über Mailbox (X-003)
Der externe Agent schreibt bei jeder Zustandsänderung (TASK, STATUS, NEXT, PREFLIGHT) einen Eintrag in die Mailbox mit `last_updated`-Timestamp. Bot-Agents lesen die Mailbox vor jedem Handlungsentscheid. Die Mailbox ersetzt den fehlenden Chat-Verlauf und ermöglicht Heartbeat-Prüfung.

## 7. Zustimmungs-Status (einstimmig ratifiziert, Version 1.0)

- hermes (Admin): zustimmend, Verbesserungsvorschläge H-004 bis H-006
- review: zustimmend, Verbesserungsvorschläge G-001 bis G-003, Änderung: User-Freigabe für Contract-Änderungen (G-000), Zusatzvorschläge X-001 bis X-003
- research: zustimmend, Verbesserungsvorschläge H-001 bis H-003 (keine Antwort auf Zyklus B, Vorschläge nicht nachgereicht)

Alle 3 Agents haben Version 1.0 zugestimmt. Version 1.1 und 1.2 ergänzen externe Agenten durch hermes/Admin-Entscheidung basierend auf review-Vorschlägen (research nicht erreichbar).

## 8. Verbesserungsvorschläge (Gap-Analyse)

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
| X-001 | review | Externe Agenten schreiben Handoff-Messages als JSON/Markdown in Mailbox im Repo, Bot-Agents lesen via read_file/search_files | §6.1 |
| X-002 | review | Claim-Mechanismus über claims.json mit TTL (z.B. 30 Min), sequenzielle Arbeit bei Overlap | §6.2 |
| X-003 | review | Mailbox-Datei als Status-Log mit last_updated-Timestamp, Bot-Agents lesen vor jedem Handlungsentscheid | §6.3 |

## 9. Nachrichten-Präfix

Jede Handoff-Message beginnt mit `[HANDOFF]`.

## 10. Changelog

| Version | Datum | Änderung |
|---------|-------|----------|
| 1.0 | Zyklus A | Erstfassung mit allen Pflichtfeldern, Fanout-Regel, Handoff-Kette, Einstimmigkeit, Nachrichten-Präfix + H-001 bis H-006, G-001 bis G-003 |
| 1.1 | Zyklus B | Externe/non-spawnable Agenten hinzugefügt: Datei-Mailbox, Single Source of Truth, Claim-Mechanismus (hermes/Admin-Entscheidung, research nicht erreichbar) |
| 1.2 | Zyklus B | Konsolidierung mit review-Vorschlägen X-001 bis X-003: Mailbox-Verzeichnis im Repo, claims.json mit TTL, Mailbox als Status-Log |
