---
name: where-we-are user profile
description: Entwickler des Siedlungs-Simulationsspiels "Where We Are" (C11/raylib), hochautonom, governance-getrieben
type: user
---

## Role & Focus
- Baut ein deterministisches Siedlungs-Simulationsspiel ("Where We Are") mit C11-Kern und raylib 5.5 Desktop-Host
- Fokus: Simulationskorrektheit, deterministischer SHA-256-Hash, visuelle Darstellung (M3.4, M4, M5.0–M5.5, M6 und der Desktop-SaveStore sind belegt; M7, Android/Browser und Release offen)
- Arbeitet primär auf Windows (FX-6300, NVIDIA GTX 1050), Android-S10 als geplantes Testgerät
- Commit-Sprache: Deutsch; Commits erfolgen nach erfolgreichem Preflight (PASS oder WARN_ACCEPTED)

## Technical Strengths
- C11 mit C-ABI, deterministische Simulations-Engines, Fixed-Point-Arithmetik
- Raylib 5.5 (statisch, OpenGL 2.1, Point-Filter, Pixel-Art), GNU Make, CMake
- Python ≥ 3.12 (lokal 3.14; Skripte, Preflight, Content-Generierung, Standardbibliothek nur)
- Git-Workflows mit Worktrees, Merges auf main, Preflight-Gates vor jedem Commit

## Work Style
- Hochautonom: möchte nicht ständig gefragt werden, führt Aufgaben selbstständig aus
- "Ohne Rückfragen"-Präferenz: legt los mit sinnvollen Defaults, korrigiert bei Feedback
- Deliberate, nicht "ship fast": Governance-Dokumente, Belege, Hash-Verifikation sind zentral
- Tiefes Research: liest vollständige Doku vor Entscheidungen (AGENTS.md, alle docs/07-engine-Dateien)

## Communication Preferences
- Sprache: Deutsch für Dokumentation, Kommentare, Berichte; Englisch für Code-Bezeichner und APIs
- Präzise, technisch, keine Floskeln; bevorzugt Fakten und Belege über Meinungen
- Strukturiert: Pläne, Tabellen, Check-Status

## Current Interests (2026-12)
- M7 (Armee, Formation, Versorgung) als nächstes Gate; Android und Browser als eigene spätere Gates
- Android-APK auf Samsung S10 (Touch→virtuelle Koordinaten, Hash-Parität mit Desktop)
- Visuelle Darstellung vervollständigen (Screenshots aus echtem Host + run.json Beleg)
- Determinismus als Pflicht (kein Float im Zustand, kein globaler Zufall)
