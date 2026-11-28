# Plattform-Engine

## Vorschlag, noch nicht abgenommen

**Defold** als gemeinsames Engine-Projekt für Android, HTML5 und Desktop. Android und Browser sind gleichberechtigte Ziele; Desktop bleibt Entwicklungs- und Zusatzziel. Diese Wahl ersetzt den bisherigen Java/libGDX/GWT-Vorschlag, ist aber bis zum erfolgreichen Plattform-Prototyp noch nicht endgültig.

| Bereich | Vorschlag |
|---|---|
| Engine | Defold |
| Simulation | engine-unabhängiger C++-Kern |
| Defold-Skripte | Lua für Präsentation, Eingabe, UI, Lifecycle und Adapter |
| Native Anbindung | kleine Native Extension / ABI zum Simulationskern |
| Android | Defold Android-Build + C++-Extension |
| Browser | Defold HTML5 + WebAssembly-Extension |
| Desktop | Defold Desktop für Entwicklung und Zusatzveröffentlichung |
| Rendering | Defold-Renderer; Simulation liefert renderbare Snapshots |
| Build | Defold-Projekt/Bob; lokale oder private native Build-Infrastruktur, falls Source-Privacy wichtig ist |
| Tests | C++-Headless-Tests, Golden Vectors, Replay-Tests, Plattform-Integrationstests |

## C++-Core-Grenze

C++ ist nicht an Defolds internes SDK gekoppelt. Die Simulation soll als eigenständige Bibliothek gebaut werden und nur über einen kleinen, stabilen Schnittstellenvertrag in die Engine eingebunden sein.

Der Core besitzt:
- Weltzustand, Tick und Simulationsphasen
- Commands, Events und Regeln
- deterministische RNG-Ströme und kanonischen Hash
- Bevölkerung, Kohorten, Produktion, Ressourcen, Wissen, Konflikt und Scheduler
- Snapshot- und Replay-Verträge

Die Engine-Anbindung stellt keine zweite Simulation her. Lua darf keine fachlichen Regeln duplizieren. Der Renderer liest Snapshots und darf den Zustand nicht verändern.

**Keine zwingende Thread-Abhängigkeit.** Parallelisierung ist später eine Optimierung, keine Voraussetzung für Korrektheit. Ein deterministischer, single-threaded Kern muss zuerst auf beiden Zielplattformen laufen.

## Native-Extension-Risiko

Defold unterstützt native Erweiterungen für Android und Web, darunter WebAssembly-Targets. Die C++-API der Engine (dmSDK) ist jedoch nicht als vollständige, stabile C++-Spiel-API vorauszusetzen. Der Core bleibt daher Defold-unabhängig; die Extension enthält nur die Engine-Brücke und den ABI-Aufruf.

Die Cloud-Build-Infrastruktur von Defold kann native Extension-Quellcode erhalten. Für private oder vertrauliche Entwicklung wird ein lokaler/private Builder bevorzugt. Die POC-Abnahme muss den tatsächlichen Buildweg dokumentieren.

## Plattform- und Determinismusvertrag

Simulationstakt, RNG und Hash dürfen nicht von Framerate, Display-Refresh, Tab-Sichtbarkeit, Kamera, GPU oder Wanduhr abhängen. Gleicher Seed + gleiche Command-Folge muss denselben kanonischen Zustand ergeben.

- Touch, Maus und Tastatur erzeugen identische fachliche Commands.
- C++-Entscheidungen nutzen definierte Integer-/Fixed-Point-Regeln, keine plattformabhängigen Floating-Point-Abzweigungen.
- Hash und RNG werden anhand Golden Vectors auf Android und Browser verglichen.
- Kein plattformabhängiger zufälliger Zustand.
- Hintergrundwechsel pausiert standardmäßig kontrolliert. Kein unbounded Nachholen verpasster Ticks.

## Speicher- und Plattformadapter

Plattformabhängige APIs bleiben außerhalb des C++-Simulationskerns. Adapter werden für SaveStore, Lifecycle, Input und optional CloudTransport benötigt. Android-Dateispeicher und Browser-IndexedDB sind die Zieladapter; ihre tatsächliche Implementierung und atomare Schreibgarantie müssen im POC verifiziert werden.

## Abnahme vor Stack-Festlegung

1. Minimaler Defold-Build auf Android und HTML5.
2. Dieselbe C++-Simulationsquelle wird für beide Ziele gebaut und über die Extension aufgerufen.
3. Der Web-Build funktioniert ohne Threads als Voraussetzung.
4. Ein Seed und Command-Log liefern denselben Hash auf Android und Browser.
5. Lokal speichern, exportieren/importieren, laden und fortsetzen funktionieren offline.
6. Touch und Browser-Maus steuern dieselbe Testszene.
7. Debug-Snapshot und visuelle Belege stammen aus dem echten Engine-Build.
8. Build, Größen, Laufzeit, Speicher und Fehlergrenzen sind protokolliert.

Erst nach diesen Nachweisen wird D-34 geschlossen. Ein Editor-Start oder Desktop-Build allein ist kein Plattformbeweis.
