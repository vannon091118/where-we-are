# where we are

Pre-0.1. Noch kein spielbarer Build. Android und Browser sind gleichberechtigte Zielplattformen; Desktop bleibt Entwicklungs- und Zusatzplattform. Die Simulation soll lokal und offline laufen, Online-Dienste sind optional.

Die Welt beginnt nicht mit dem Spieler: 48 Leute, Holz am Boden, eine Axt, die aus vorhandenen Gütern hergestellt werden kann, und ein Pflug, der erst entsteht, wenn Wissen, Schmied, Material und Arbeit vorhanden sind.

## Architekturvorschlag

- **Engine:** Defold für Android, HTML5 und Desktop.
- **Simulationskern:** engine-unabhängig, deterministische Regeln, Commands, Events, RNG, Weltzustand und Snapshots. Die aktuelle Host-Implementierung ist C11 mit C-ABI; die C++-Native-Extension ist nur die Engine-Brücke. D-34 bleibt offen, bis der Plattform-POC bestanden ist.
- **Engine-Anbindung:** Defold Native Extension; Lua bleibt für Eingabe, Darstellung, UI und Lifecycle-Glue.
- **Weltmaßstab:** Individuen und Kohorten werden hybrid verarbeitet. Beobachtung darf keine Personen erschaffen.
- **Wissen:** globaler Siedlungspool ohne persönliche Obergrenze; Wissen allein erzeugt keine Produktionsfähigkeit.
- **Persistenz:** lokale Spielstände zuerst, plattformneutral und offline nutzbar. Cloud-Sync optional.
- **Web-Auslieferung:** Cloudflare Pages als bevorzugter kostenloser Startpunkt. Workers nur für tatsächlich benötigte API-Aufgaben.
- **Cloud ist nicht die Simulation:** keine Tick- oder NPC-Aufrufe zum Server.

## Aktueller Gate-0-Stand

- `simcore/` ist als Defold-Native-Extension strukturiert. `ext.manifest` deklariert `SimCore`; dieselben C-Dateien werden vom Host-Test-Makefile und der Extension verwendet.
- `main/main.script` initialisiert den nativen Kern, führt feste 100-ms-Ticks mit maximal drei Catch-up-Schritten aus und leitet Touch-Eingaben an denselben Command-Einstieg.
- Der Kern ist noch ein technischer Smoke-Test: 23 stabile Ressourcen-IDs, bis zu 32 konkrete Site-Instanzen, site-lokale Mengen und atomare Transfers. Individuelle Lot-IDs, Rezepte, Personen und Produktionssimulation fehlen noch.
- Der Host speichert Ressourcenmengen site-lokal; die globale Summe ist nur ein Read-Model. Ein Transfer-Command verschiebt Mengen atomar zwischen Sites.
- Der Host-Testlauf prüft site-lokale Bestände, Transfer-Erhaltung, deterministische Saves/Hashes, Überläufe und Festkomma-Arithmetik.
- Ein tatsächlicher Defold-Build für Android oder HTML5 wurde noch nicht nachgewiesen. Die Zielplattformen sind weiterhin unbestätigt.

Die Stack-Entscheidung ist mit **D-34 entschieden**: Defold für Android und Browser, ein engine-unabhängiger Kern in C11 mit C-ABI, C++ nur als schmale Native-Extension-Brücke. Ein Beschluss ist keine Messung: Die Plattformabnahme aus D-34 und Gate 0 steht weiter aus. Java/libGDX/GWT ist der vorherige Vorschlag und durch D-33/D-34 abgelöst. Siehe [Engine](docs/07-engine/native-engine.md), [Plattformarchitektur](docs/07-engine/platform-architecture.md), [Online-Dienste](docs/07-engine/online-services.md) und [Entscheidungsregister](docs/09-planning/decision-register.md).

## Was diese Fassung festhält

- eine Phasenliste und ein Owner je Zustand
- Identität unabhängig von Kamera oder Darstellung
- Kohorten statt 100.000 leerer Personenschubladen
- Wissen als Siedlungspool; Herstellung als physischer Vorgang
- deterministische Zufallsströme und reproduzierbare Replays
- ein gemeinsamer Simulationskern für Android, Browser und Desktop
- lokale Saves ohne Konto und Netzwerk
- Online-Sync als optionale, konfliktbewusste Ergänzung

## Prüfung

`scripts/preflight.ps1` delegiert an `scripts/preflight.py`. Zweimal hintereinander auf sauberem Baum ist das Minimum. Der zweite Lauf darf sich nicht selbst als Baustelle melden.

Kernprüfungen und Messung: `make -C cpp-core` baut `build/test_simcore` und `build/bench_tick`; `./cpp-core/build/test_simcore` prüft, `./cpp-core/build/bench_tick 20000 3` misst die gesättigte Welt (192 Bürger, 32 Stätten). Zahlen und Bedingungen stehen in [Skalierung](docs/05-simulation/scaling-and-scheduling.md).

## Was noch nicht existiert

Es gibt keinen bestätigten Engine-Build, keine Bevölkerungs- oder Produktionssimulation, keine SaveStore-Adapter und keine Plattform-Launcher. Die Zehn-Tage-Scheibe des Kerns läuft im Browser über `preview/server.py`; das ist eine Spielscheibe über dem C-Kern, kein Engine-Build. Android- und Browser-Unterstützung sind Ziele, keine gemessenen Builds oder bestätigten Performancewerte. **Gate 0 muss zuerst bestanden werden, bevor Simulationsfeatures ausgebaut werden.** Der nächste Schritt ist der erfolgreiche Defold-Build auf Android und HTML5 mit dem engine-unabhängigen C11-Kern.
