# Änderungsprotokoll

## Architekturprüfung, 28.11.2026

- Bisherige Java/libGDX/GWT-Plattformwahl durch D-34 als Vorschlag zur Prüfung ersetzt: Defold, engine-unabhängiger C++-Simulationskern, dünne Native Extension und Lua als Engine-/UI-/Input-Schicht.
- Android und Browser bleiben gleichberechtigt; Desktop ist ergänzend. Kein Stack gilt vor dem Android-/HTML5-Prototyp als bestätigt.
- WebAssembly-Threading als optionale Variante dokumentiert; `wasm-web` bleibt Basispfad und benötigt keine Cross-Origin-Isolation.
- Cloudflare Pages als statische Web-Auslieferung eingeordnet. Workers/D1/R2/KV und Auth sind keine Phase-0-Abhängigkeit.
- Offline-first und revisionsbasierte Save-Synchronisierung ohne stilles Merge explizit festgehalten.
- Preflight an die tatsächlichen Governance-Anforderungen angepasst: Git-Änderungen werden gelistet, Scratch-Dateien blockieren, Validator-Konfiguration wird ausgewertet, Hotzone blockiert Wachstum statt erlaubte Reduktion.

Diese Änderung dokumentiert einen Architekturvorschlag und eine Preflight-Korrektur. Es existiert weiterhin kein spielbarer Build. Plattform-Builds, Laufzeitprofile und visuelle Nachweise stehen noch aus.

## Pre-0.1

Die Planungsbasis v2 ist auf eine Fassung ohne widersprüchliche Verträge gezogen.

- Ein Phasenmodell mit zwölf benannten Schritten, Wirtschaft eingeschlossen, Ereignisse mit einer Tick Latenz, wenn die Zielphase schon vorbei ist.
- Kamera individualisiert nicht. Auswahl ist ein Command.
- Zwei Repräsentationsmodi, Kohortenschlüssel mit drei Feldern, stabile Ids ab Geburt.
- Wissenspool je Siedlung, versteckte Kette, Pflug nur mit Schmied. Trait-Drift in milli-Punkten.
- Lots inklusive Verlust, Plünderung und Beschädigung. Geld als Konto und Münze.
- Startrezepte und Ressourcen mit Masse, Volumen und Verderb.
- Zeichnungen als Daten, Palette zentral.
- Preflight liest seine Konfiguration, kennt Wortgrenzen und scannt den eigenen Bericht nicht.

## 0.1.0-planning-basis

Ausgangsmaterial. Enthielt zwei Phasenlisten, einen blickabhängigen Detailwechsel und einen Preflight, der ohne Git abbrach.
