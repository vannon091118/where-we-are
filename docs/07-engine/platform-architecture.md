# Plattformarchitektur

## Ziel und Status

Android und Browser sind gleichberechtigt. Desktop bleibt als Entwicklungs- und Zusatzplattform. Der derzeitige Stack ist ein **Vorschlag in Prüfung**: Defold + engine-unabhängiger C++-Simulationskern + kleine native Anbindung.

## Architektur-Skizze

```
Android / Browser / Desktop
        Defold Engine
     Lua: Input / UI / Render glue
               |
       Native Extension ABI
               |
     shared C++ Simulation Core
  Tick / World / NPCs / RNG / Rules
               |
      canonical snapshots + saves
```

Der Simulationskern darf keine Defold-, Android-, Browser-, UI-, Grafik-, Netzwerk- oder Dateisystem-API importieren. Er wird unabhängig getestet und erzeugt Snapshots für die Darstellung.

## Verantwortlichkeiten

- **C++-Core:** Weltzustand, Simulation, Phasen, Commands, Events, RNG, Hash, Scheduler, Snapshot und save-format-nahe Logik.
- **Lua/Defold:** Engine-Lifecycle, Input, Darstellung, UI, Animation, Audio und Adapter. Keine konkurrierenden fachlichen Regeln.
- **Plattformadapter:** lokale SaveStore, Export/Import, Lifecycle, Input und optional CloudTransport.
- **Cloud:** Account-/Sync-/Community-API nur bei Bedarf. Cloud ist niemals Tick-Owner oder Simulationsautorität.

## Determinismus

- Framerate und Wanduhr sind keine Simulationsinputs.
- Touch und Maus werden in dieselben Commands übersetzt.
- Integer-/Fixed-Point-Vertrag für deterministische Entscheidungen.
- Golden-Vector-Tests für RNG, Hash und kanonische Bytes.
- Cross-platform Replay muss denselben Hash auf Android und Browser ergeben.

## Offline- und Lebenszyklus

New Life, Spielen, Speichern, Laden und Replay funktionieren ohne Konto oder Netz. Android Background und Browser-hidden-tab pausieren standardmäßig kontrolliert. Kein stilles Nachholen von Wanduhrzeit.

## Browser

HTML5 wird als statische Webausgabe bereitgestellt. Browser-Speicher zielt auf IndexedDB; Implementierung, Quota-Fehler, Export/Import und Wiederherstellung sind im frühen POC zu testen. Keine lokale Datei-URL als unterstützter Release-Start.

## Abnahme

Die Stack-Wahl wird erst nach realen Builds auf Android und Browser sowie einem identischen Replay-Hash festgelegt. Performance- und Speicherprofile werden pro Ziel protokolliert. 100.000 Einwohner sind ein Entwurfsziel, keine bestätigte Fähigkeit.
