---
name: user-profile
description: Wer der Nutzer ist, welche Rolle er im Projekt hat und wie er arbeiten möchte
metadata:
  type: user
---

# Benutzerprofil

**Name:** Vannon (Git-User `Vannon`, Gateway-Anmeldung `vanno`)
**Rolle:** Entwickler und Owner des Projekts „Where we are“ — ein Städtebau-/Gesellschaftssimulationsspiel in Pre-0.1, geschrieben in C unter `cpp-core/`, mit einer raylib-basierten Visualisierungs-Engine.
**Projektpfad:** `D:\Where we are`
**Aktueller Branch:** `integrate/m4-visual-systems` (fokusiert auf Zyklus 35, M4 Visual Systems)

## Arbeitsweise und Präferenzen

- **Sprache:** Dokumentation, Kommentare und Berichte sind auf Deutsch (`AGENTS.md` Regel 1). Code-Bezeichner und APIs bleiben auf Englisch und werden nicht künstlich übersetzt.
- **Preflight:** Vor und nach jeder Änderung `scripts/preflight.ps1` ausführen. Ein Lauf mit WARN gilt als BLOCK; niemals mit WARN commiten, mergen oder pushen. `never_auto_commit` ist wahr (`config/preflight.json`).
- **Commits:** Kein Selbstcommit. Ein Commit braucht menschliche Freigabe, es sei denn, der Mensch weist ausdrücklich an, ein Repository anzulegen.
- **Paketgröße:** Kleine Pakete — ein Task hat Owner, betroffene Zustände, Abhängigkeiten und ein Abnahmekriterium. Dateien über 500 nichtleere Zeilen (Hotzone) werden geteilt, bevor Features dazukommen.
- **Entscheidungen:** Pre-0.1 hat keine offenen Produktentscheidungen. Unklarheiten werden als Eintrag mit Status `VORGESCHLAGEN` erfasst und blockieren nur das betroffene Feature. Geschlossene IDs werden ersetzt, nicht still umgedeutet.
- **Werkzeugnutzung:** Nutzt Skills (z. B. `gamedev-raylib`, `run-raylib`), Plugins (Context7, Playwright, GitHub) und Subagenten für Recherche und Teilaufgaben. Fan-out parallel nur über das `Agent`-Tool, nicht über `start_session`.
- **Modellpräferenz:** Hat im Verlauf mehrmals das Modell gewechselt (Claude 5.5 Super-VL 120B, dann Claude 3.0 Flash) — offen für leistungsfähigere Modelle bei komplexen Aufgaben.
- **Drive-Layout (bekannte Inkonsistenz):** Skills, Plugins und globale `settings.json` liegen auf `C:\Users\vanno\.claude\`, das Projekt und die projektbezogene `settings.json` auf `D:\Where we are`. Der Read-Tool darf C:-Pfade nicht lesen (Admin-Workspace-Sperre), Bash schon. Projekt-Skills (`gamedev-raylib`, `run-raylib`) existieren als Kopie unter `D:\Where we are\.claude\skills\`.

## Projekt-Kontext (kurz)

- **Governance:** `docs/00-governance/` (Guardrails, Preflight-Kontrakt, Agent-Betriebsmodell, Definition of Done)
- **Architektur:** `docs/04-architecture/` (Systeminventar mit Ownern pro System: Kernel, World, Population, Labor, Logistics, Production, Economy, Knowledge, Society, Law, Relations, Security, Persistence, Presentation, Input)
- **Simulation:** `docs/05-simulation/` (Zustandsmaschinen-Katalog, Simulations-Modell, Bevölkerungs-Lebenszyklus)
- **Daten/Inhalte:** `content/` (JSON: Rezepte, Ressourcen, Räume, Traits, Bedürfnisse, Start-Zustand etc.)
- **Engine/Validierung:** `docs/07-engine/`, `docs/08-validation/` (raylib M1–M4 Evidenz), `cpp-core/acceptance/`

## Offene / anstehende Arbeit

- Unstaged Änderungen und neue Dateien liegen im Worktree (Skills `gamedev-raylib`, `run-raylib`, neue `docs/`-Dateien, `cpp-core/acceptance/state_json_rooms.c`, `config/preflight.json`).
- Preflight muss vor dem nächsten Commit PASS melden.
- `MEMORY.md` existiert als Index (verlinkt auf `memory/user-profile.md`).

---

**Why:** Das Profil fasst zusammen, wer der Nutzer ist und wie er arbeiten möchte, damit zukünftige Sessions auf Deutsch antworten, Preflight respektieren, keine Selbstcommits machen und das Owner-/Zustandsmaschinen-Modell einhalten.

**How to apply:** Bei jeder neuen Session dieses Memory laden (`MEMORY.md` liest den Index) und die aufgeführten Regeln als Arbeitsgrundlage behandeln. Verknüpft mit [[preflight-rules]], [[owner-model]], [[deutschsprachige-dokumentation]].