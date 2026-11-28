# Plattform-Engine

Entschieden: eine gemeinsame Spiel- und Simulationscodebasis für Android, Browser und Desktop. Kein plattformspezifischer Simulationsfork.

| Teil | Wahl |
|---|---|
| Sprache | Java, JDK 21 als Build- und Desktop-Laufzeit |
| Gemeinsames Spiel-Framework | libGDX 1.14.x |
| Desktop | libGDX LWJGL3-Backend |
| Android | libGDX Android-Backend |
| Browser | libGDX HTML5/GWT-Backend |
| Grafik | libGDX 2D SpriteBatch; WebGL im Browser, OpenGL/GLES auf nativen Plattformen |
| Build | Gradle Wrapper, Android- und HTML5-Tasks |
| Tests | JUnit 5 für den headless Kern; plattformspezifische Integrationstests |
| Quelle der Simulation | gemeinsames Java-Core-Modul ohne libGDX-Abhängigkeit |

## Java-Kompatibilitätsgrenze

JDK 21 ist die Entwicklungs- und Desktop-Laufzeit, aber nicht die garantierte Sprach- oder API-Obergrenze aller Ziele. Der HTML5-Backend transpiliert Java mit GWT und unterstützt nur einen Teil der Java-Plattform. Gemeinsamer Simulationscode bleibt deshalb innerhalb des von der eingesetzten GWT-Version unterstützten Java-Sprach- und API-Subsets. Keine Java-21-exklusiven Sprachmerkmale oder nicht unterstützten JDK-APIs im gemeinsamen Kern.

Die genaue GWT-/libGDX-Version und die tatsächlich unterstützte Sprachstufe werden im ersten Build-Prototyp festgeschrieben. Ein erfolgreicher Desktop-Build allein beweist keine Browser-Kompatibilität.

## Modulgrenzen

- `core`: Simulation, Commands, Events, deterministische Regeln, Snapshot-Modell und plattformneutrale Spielzustände. Keine Fenster-, Dateisystem-, Netzwerk- oder Grafik-API.
- `assets`: gemeinsame Zeichnungen, Paletten, Karten- und UI-Ressourcen.
- `lwjgl3`: Desktop-Launcher und Desktop-Adapter.
- `android`: Android-Launcher, Lebenszyklus- und Speicheradapter.
- `html`: Browser-Launcher, Browser-Lebenszyklus und IndexedDB-Adapter.
- `tests`: headless Regel-, Replay-, Migrations- und Lasttests.

Die genaue Modulstruktur darf dem libGDX-Projektgenerator folgen, solange die Core-Grenze erhalten bleibt.

## Simulation und Darstellung

Die Simulation läuft headless in Tests und unabhängig vom Renderziel. Der Renderer liest ausschließlich einen unveränderlichen Snapshot nach COMMIT. Er ruft keine Systemphase auf und verändert keinen Simulationszustand.

Der Simulationstakt ist fest und unabhängig von Bildrate, Display-Refresh, Tab-Sichtbarkeit und Geräte-Lebenszyklus. Ein langsamer Frame darf keine Spielzeit überspringen. Bei Hintergrundwechsel oder pausiertem Browser-Tab wird die Simulation angehalten oder kontrolliert nachgeführt; sie darf nicht mit einem riesigen Delta nachholen.

Eingabe wird zu Commands mit Tick-Stempel des zuletzt abgeschlossenen Ticks plus eins, also wirksam im nächsten INTAKE. Touch, Maus und Tastatur erzeugen dieselben fachlichen Commands. Kamera und UI sind kein Simulationsinput.

## Plattformadapter

Alle plattformspezifischen Fähigkeiten liegen hinter kleinen Interfaces: SaveStore, Clock, Lifecycle, Haptics und optional CloudTransport. Core kennt weder Android-Klassen noch GWT-/Browser-Klassen.

Die HTML5-Variante ist ein echter Browser-Build aus JavaScript/WebGL, keine Java-Applet-Laufzeit. Der Browser-Build muss auf einem Webserver ausgeliefert werden; lokale Datei-URLs sind kein unterstützter Startweg.

## Browser-Grenzen

GWT ist kein vollständiges JVM-Abbild. Reflexion, Threads, Teile der JDK-APIs und einzelne Grafik-/Audiofunktionen sind eingeschränkt. Gemeinsamer Code verwendet keine Threads als Voraussetzung für Korrektheit. Plattformübergreifende Zahlen- und Hash-Ergebnisse werden mit Golden-Vector-Tests geprüft. SHA-256 und RNG dürfen nicht von einer nur auf einer Plattform verfügbaren API abhängen.

Browser-Performance, Speicherverbrauch und 100.000-Einwohner-Profile sind Messziele, keine zugesicherten Eigenschaften. HTML5 wird mit realen Browsern und Mobilgeräten profiliert.

## Zeit und Pause

Geschwindigkeit 0 ist Pause. Sie hält den Tick an. Auf Android wird beim Wechsel in den Hintergrund standardmäßig pausiert. Im Browser wird bei verborgenem Tab standardmäßig pausiert. Ein späteres Offline-Fortschreiten darf nur als explizite Spielregel eingeführt werden, nicht als Folge der Wanduhr.

## Abnahme

Ein Plattformziel gilt erst als vorhanden, wenn:
1. der gleiche Seed und dieselbe Command-Folge auf Desktop, Android und Browser denselben kanonischen Simulationshash ergeben;
2. Speichern und Laden auf jeder Plattform denselben Zustand wiederherstellen;
3. Eingabe und Pause auf Touch und Maus funktionieren;
4. ein echter Release-Build auf dem Zielgerät bzw. in einem echten Browser gestartet wurde;
5. die Skalierungsprofile separat gemessen und dokumentiert sind.
