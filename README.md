# where we are

Pre-0.1. Kein spielbarer Build. Die technische Grundlage wird vor dem ersten Engine-Projekt anhand eines kleinen Plattform-Prototyps überprüft.

Zielplattformen sind **Android und Browser gleichberechtigt**. Desktop bleibt Entwicklungs- und Zusatzplattform. Die Simulation soll lokal und offline laufen; Online-Dienste sind optional.

Die Welt beginnt nicht mit dem Spieler: 48 Leute, Holz am Boden, eine Axt, die aus vorhandenen Gütern hergestellt werden kann, und ein Pflug, der erst entsteht, wenn Wissen, Schmied, Material und Arbeit vorhanden sind.

## Aktueller Architekturvorschlag

- **Engine:** Defold für Android, HTML5 und Desktop.
- **Simulation:** gemeinsamer, engine-unabhängiger C++-Kern; deterministische Regeln, Commands, Events, RNG, Weltzustand und Snapshots.
- **Engine-Anbindung:** kleine Native-Extension-Schnittstelle für den C++-Kern; Lua bleibt für Defold-Eingabe, Darstellung, UI und Lifecycle-Glue.
- **Weltmaßstab:** Individuen und Kohorten werden hybrid verarbeitet. Beobachtung darf keine Personen erschaffen.
- **Wissen:** globaler Siedlungspool ohne persönliche Obergrenze; Wissen allein erzeugt keine Produktionsfähigkeit.
- **Persistenz:** lokale Spielstände zuerst, plattformneutral und offline nutzbar. Cloud-Sync optional.
- **Web-Auslieferung:** Cloudflare Pages als bevorzugter kostenloser Startpunkt. Workers nur für tatsächlich benötigte API-Aufgaben.
- **Cloud ist nicht die Simulation:** keine Tick- oder NPC-Aufrufe zum Server.

Die Stack-Entscheidung ist **VORGESCHLAGEN**, nicht technisch bestätigt. Java/libGDX/GWT ist der vorherige Vorschlag und wird durch D-34 ersetzt, sobald die POC-Abnahme bestanden und die Entscheidung geschlossen wurde. Siehe [Engine](docs/07-engine/native-engine.md), [Plattformarchitektur](docs/07-engine/platform-architecture.md), [Online-Dienste](docs/07-engine/online-services.md) und [Entscheidungsregister](docs/09-planning/decision-register.md).

## Was diese Fassung festhält

- eine Phasenliste und ein Owner je Zustand
- Identität unabhängig von Kamera oder Darstellung
- Kohorten, statt 100.000 leere Personenschubladen
- Wissen als Siedlungspool; Herstellung als physischer Vorgang
- deterministische Zufallsströme und reproduzierbare Replays
- ein gemeinsamer Simulationskern für Android, Browser und Desktop
- lokale Saves ohne Konto und Netzwerk
- Online-Sync als optionale, konfliktbewusste Ergänzung

## Prüfung

`scripts/preflight.ps1` delegiert an `scripts/preflight.py`. Zweimal hintereinander auf sauberem Baum ist das Minimum. Der zweite Lauf darf sich nicht selbst als Baustelle melden.

## Was noch nicht existiert

Es gibt keinen Engine-Build, keine Simulation und keine Plattform-Launcher. Android- und Browser-Unterstützung sind Ziele, keine gemessenen Builds oder bestätigten Performancewerte. Defold, C++ Native Extension, Save-Adapter und Cloudflare-Deployment müssen zuerst in einem kleinen Proof of Concept verifiziert werden.
