# Plattform-Engine

## Vorschlag, noch nicht abgenommen

**Defold** als gemeinsames Engine-Projekt für Android, HTML5 und Desktop. Android und Browser sind gleichberechtigte Ziele; Desktop bleibt Entwicklungs- und Zusatzplattform. Diese Wahl ersetzt den bisherigen Java/libGDX/GWT-Vorschlag, ist aber bis zum erfolgreichen Plattform-Prototyp noch nicht endgültig.

| Bereich | Vorschlag |
|---|---|
| Engine | Defold |
| Simulation | engine-unabhängiger C++-Kern |
| Defold-Skripte | Lua für Präsentation, Eingabe, UI, Lifecycle und Adapter |
| Native Anbindung | kleine Native Extension mit schmaler C-kompatibler API |
| Android | Defold Android-Build + C++-Extension |
| Browser | Defold HTML5 + WebAssembly-Extension |
| Desktop | Defold Desktop für Entwicklung und Zusatzveröffentlichung |
| Rendering | Defold-Renderer; Simulation liefert renderbare Snapshots |
| Build | Defold-Projekt/Bob; für private Native-Quellen lokaler oder selbst betriebener Builder |
| Tests | C++-Headless-Tests, Golden Vectors, Replay-Tests, Plattform-Integrationstests |

## Grenze zwischen Simulation und Engine

C++ ist nicht an Defolds Engine-SDK gekoppelt. Die Simulation wird als eigenständige Bibliothek gebaut und nur über einen kleinen Schnittstellenvertrag in die Engine eingebunden.

Der Core besitzt Weltzustand, Tick, Simulationsphasen, Commands, Events, deterministische RNG-Ströme, kanonischen Hash, Bevölkerung, Kohorten, Produktion, Ressourcen, Wissen, Konflikt, Scheduler und Snapshot-/Replay-Verträge. Lua darf keine fachlichen Regeln duplizieren. Der Renderer liest Snapshots und darf den Simulationszustand nicht verändern.

Die Extension stellt eine kleine Lua-API bereit. Über die Grenze gehen einfache, versionierte Datenstrukturen und Bytebereiche oder opaque Handles. Keine STL-Container, `std::string`, Exceptions oder engine-eigenen Objekte als öffentliche ABI-Verträge. Fehler werden explizit als Status plus Fehlerdaten zurückgegeben. Dadurch bleibt der Simulationskern unabhängig testbar und austauschbar.

## Native-Extension-Vertrag

Defold unterstützt Native Extensions in C/C++ und dokumentiert Android- sowie WebAssembly-Zielarchitekturen. Die Extension ist die Engine-Brücke, nicht der Ort für die gesamte Simulation. Die Defold-Dokumentation empfiehlt eine einheitliche Lua-API und weist auf plattformabhängige Toolchains und mögliche ABI-Probleme bei Bibliotheken hin.

- Eine Lua-API, eine gemeinsame Implementierung und klar definierte plattformspezifische Teile.
- Konservative C++-Sprachmittel entsprechend der tatsächlichen Android- und Web-Toolchain.
- Keine Exceptions über Extension-/Core-Grenzen.
- Keine Thread-Abhängigkeit für Korrektheit. Erst einen deterministischen single-threaded Core beweisen.
- Externe Bibliotheken nur nach Prüfung von Plattform-Support, Wartung, Größe, Abhängigkeiten und Lizenz.

## WebAssembly und Threads

Defold dokumentiert zwei HTML5-Architekturen:

- `wasm-web`: nicht-threaded WebAssembly. Das ist der verpflichtende Basispfad.
- `wasm_pthread-web`: WebAssembly mit Threads. Dieser Pfad benötigt `SharedArrayBuffer` und eine cross-origin-isolierte Seite.

Für den Thread-Pfad sind HTTPS (oder localhost) und kompatible Header nötig, typischerweise `Cross-Origin-Opener-Policy: same-origin` und `Cross-Origin-Embedder-Policy: require-corp`. Cross-origin geladene Ressourcen müssen die CORS-/CORP-Anforderungen erfüllen. Das kann externe Einbettungen, Widgets oder Werbeplattformen stören. Daher darf die Simulation nicht davon abhängen. Wenn beide Architekturvarianten ausgeliefert werden, kann der Loader bei geeigneter Umgebung den Thread-Build und andernfalls den nicht-threaded Build wählen. Für Phase 0 reicht `wasm-web`.

## Build-Privacy

Der Defold-Cloud-Builder ist kostenlos und nimmt native Extension-Quellen für die Erstellung des Engine-Builds entgegen; die Dokumentation beschreibt den Dienst als in Europa gehostet. Damit wird Quellcode an einen externen Build-Dienst übertragen. Für private oder vertrauliche Entwicklung wird ein lokaler oder selbst betriebener Builder bevorzugt. Der tatsächliche Buildweg ist Gate-0-Nachweis und kein stiller Standard.

## Lizenz

Die Defold License ist von Apache 2.0 abgeleitet. Die kommerzielle Nutzung eines mit Defold erstellten Spiels ist erlaubt; die Engine oder den Editor selbst als Game-Engine-Produkt zu kommerzialisieren ist nicht erlaubt. Lizenz- und Copyright-Hinweise müssen mit dem Spiel/der Verteilung mitgeführt werden. Die Lizenz muss in Credits, einem Lizenzdialog oder einer mitgelieferten Textdatei auffindbar sein. Drittanbieter-Assets und Erweiterungen behalten ihre eigenen Lizenzbedingungen.

## Plattform- und Determinismusvertrag

Simulationstakt, RNG und Hash dürfen nicht von Framerate, Display-Refresh, Tab-Sichtbarkeit, Kamera, GPU oder Wanduhr abhängen. Gleicher Seed plus gleiche Command-Folge muss denselben kanonischen Zustand ergeben.

- Touch, Maus und Tastatur erzeugen identische fachliche Commands.
- Kanonische Entscheidungen verwenden definierte Integer-/Fixed-Point-Regeln, keine plattformabhängigen Floating-Point-Abzweigungen.
- RNG, Hash und kanonische Bytes werden anhand Golden Vectors auf Android und Browser verglichen.
- Kein plattformabhängiger Zufallszustand.
- Hintergrundwechsel pausiert standardmäßig kontrolliert. Kein unbounded Nachholen verpasster Ticks.

## Speicher- und Plattformadapter

Plattformabhängige APIs bleiben außerhalb des C++-Simulationskerns. Adapter werden für SaveStore, Lifecycle, Input und optional CloudTransport benötigt. Android-Dateispeicher und Browser-IndexedDB sind die Zieladapter; ihre tatsächliche Implementierung, Quota-Behandlung und atomare Schreibgarantie müssen im POC verifiziert werden.

## Abnahme vor Stack-Festlegung

1. Minimaler Defold-Build auf Android und HTML5.
2. Dieselbe C++-Simulationsquelle wird für beide Ziele gebaut und über die Extension aufgerufen.
3. Der Web-Build funktioniert ohne Threads als Voraussetzung.
4. Ein Seed und Command-Log liefern denselben Hash auf Android und Browser.
5. Lokal speichern, exportieren/importieren, laden und fortsetzen funktionieren offline.
6. Touch und Browser-Maus steuern dieselbe Testszene.
7. Debug-Snapshot und visuelle Belege stammen aus dem echten Engine-Build.
8. Build, Größen, Laufzeit, Speicher, Quellcodefluss und Fehlergrenzen sind protokolliert.

Erst nach diesen Nachweisen wird D-34 geschlossen. Ein Editor-Start oder Desktop-Build allein ist kein Plattformbeweis.

## Offizielle Referenzen

- [Defold Native Extensions](https://defold.com/manuals/extensions/)
- [Defold SDK](https://defold.com/manuals/extensions-defold-sdk/)
- [Defold Native Extension Best Practices](https://defold.com/manuals/extensions-best-practices/)
- [Defold HTML5](https://defold.com/manuals/html5/)
- [Defold License](https://defold.com/license/)
