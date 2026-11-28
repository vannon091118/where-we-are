# Plattformarchitektur

## Entscheidung

Zielplattformen sind Android und Browser gleichberechtigt. Desktop bleibt als Entwicklungs-, Debug- und zusätzliche Veröffentlichungsplattform erhalten.

Die Anwendung nutzt eine gemeinsame Java-/libGDX-Codebasis:
- Android über das Android-Backend
- Browser über das HTML5/GWT-Backend
- Desktop über das LWJGL3-Backend

Es gibt keinen separaten Simulationsfork pro Plattform. Die Simulation ist ein plattformneutraler Core und darf keine UI-, Grafik-, Netzwerk- oder Dateisystemklassen importieren.

## Gemeinsame Zuständigkeiten

Der Core besitzt Weltzustand, Tick, deterministische Zufallsströme, Commands, Events, Regeln, Snapshot-Erzeugung und Replay. Plattformmodule stellen nur Laufzeit, Darstellung, Eingabe, Lebenszyklus und Speicherzugriff bereit.

Touch, Maus und Tastatur werden auf dieselben Commands abgebildet. UI-Ansichten und Kamera dürfen den Simulationshash nicht beeinflussen.

## Browser- und Java-Grenze

Das offizielle libGDX-HTML5-Backend nutzt GWT und transpiliert Java-Quellcode nach JavaScript. Es unterstützt nicht die vollständige Java-21-Sprache und -API. Daher gilt:
- JDK 21 ist Build-/Desktop-Toolchain, nicht die gemeinsame API-Garantie.
- Gemeinsamer Core bleibt im unterstützten Java-Subset der fixierten GWT-Version.
- Keine Java-21-exklusiven Sprachkonstrukte, nicht unterstützten JDK-Klassen, Reflexionsannahmen oder zwingenden Threads im Core.
- Die konkrete GWT-Version, Java-Sprachstufe und API-Allowlist werden durch einen frühen Browser-Prototyp verifiziert und danach festgeschrieben.
- Kritische Ganzzahl-, RNG- und Hashoperationen erhalten plattformübergreifende Golden-Vector-Tests.

Der HTML5-Build wird als statische Website ausgeliefert. Er benötigt einen Webserver und eine Browserumgebung mit WebGL-Unterstützung.

## Laufzeit und Hintergrund

Simulationstakt und Rendering bleiben entkoppelt. Display-Refresh und Frame-Dauer beeinflussen keine Simulationsentscheidung. Wenn Android in den Hintergrund wechselt oder ein Browser-Tab verborgen wird, pausiert die Simulation standardmäßig. Kein ungefragtes Nachholen von Wandzeit.

## Plattformadapter

Der Core spricht ausschließlich Interfaces. Plattformmodule implementieren:
- `SaveStore`: lokales Speichern, Laden, Auflisten und Löschen von Spielständen
- `CloudTransport`: optionale Synchronisierung
- `Lifecycle`: Pause/Fortsetzen und kontrolliertes Herunterfahren
- `InputAdapter`: Touch, Maus und Tastatur zu Commands
- `Clock`: monotone Zeitquelle nur für Laufzeitmessung, nie als Simulationszufall

## Abnahmekriterien

Android und Browser sind keine bloßen späteren Portierungsversprechen. Beide müssen früh im Projekt gebaut werden. Ein gemeinsamer Seed und Command-Log müssen auf Desktop, Android und Browser denselben Simulationshash ergeben. Jede Plattform muss einen Save laden und fortsetzen können, der auf einer anderen Plattform erstellt wurde.
