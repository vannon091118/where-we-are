# Plattformarchitektur

## Ziel und Status

Android und Browser sind gleichberechtigt. Desktop bleibt Entwicklungs- und Zusatzplattform. Der derzeitige Stack ist ein **Vorschlag in Prüfung**: Defold + engine-unabhängiger C++-Simulationskern + kleine Native Extension. D-34 bleibt VORGESCHLAGEN, bis Gate 0 mit echten Builds und Replay-Belegen bestanden ist.

## Architektur

```
Android / Browser / Desktop
          Defold
      Lua: Input / UI / Render glue
                 |
          Native Extension API
                 |
       shared C++ Simulation Core
   Tick / World / NPCs / RNG / Rules
                 |
       canonical snapshots / commands
                 |
       platform-specific SaveStore

Optional, nicht im Simulationspfad:
Cloudflare Pages -> Workers API -> D1 / R2 / KV
```

Der Simulationskern importiert keine Defold-, Android-, Browser-, UI-, Grafik-, Netzwerk- oder Dateisystem-API. Er wird unabhängig getestet und erzeugt Snapshots für die Darstellung.

## Verantwortlichkeiten

- **C++-Core:** Weltzustand, Simulation, Phasen, Commands, Events, RNG, Hash, Scheduler, Snapshot und plattformneutrale Save-/Replay-Daten.
- **Lua/Defold:** Engine-Lifecycle, Input, Darstellung, UI, Animation, Audio und Adapter. Keine konkurrierenden fachlichen Regeln.
- **Plattformadapter:** lokale SaveStore, Export/Import, Lifecycle, Input und optional CloudTransport.
- **Cloud:** Account-/Sync-/Community-API nur bei Bedarf. Cloud ist niemals Tick-Owner oder Simulationsautorität.

## Determinismus

- Framerate und Wanduhr sind keine Simulationsinputs.
- Touch und Maus werden in dieselben Commands übersetzt.
- Integer-/Fixed-Point-Vertrag für deterministische Entscheidungen.
- Golden-Vector-Tests für RNG, Hash und kanonische Bytes.
- Cross-platform Replay muss denselben Hash auf Android und Browser ergeben.
- Der C++-Kern benötigt zuerst keine Threads. Optionales Multithreading darf nur eine gemessene Implementierungsoptimierung sein und keine andere Simulationsreihenfolge einführen.

## Browser und Threading

Der Basispfad ist Defolds `wasm-web` (nicht-threaded). `wasm_pthread-web` ist optional und darf nicht Voraussetzung für den Browser-Build sein. Dieser Thread-Pfad benötigt `SharedArrayBuffer` und Cross-Origin-Isolation über HTTPS und passende COOP-/COEP-Header. Fremde Ressourcen müssen die CORS-/CORP-Regeln erfüllen; externe Einbettungen können dadurch blockiert werden. Wenn beide Varianten ausgeliefert werden, muss die nicht-threaded Variante als Fallback enthalten sein.

HTML5 wird als statische Webausgabe bereitgestellt. Browser-Speicher zielt auf IndexedDB; Implementierung, Quota-Fehler, Export/Import und Wiederherstellung sind im frühen POC zu testen. Keine lokale Datei-URL als unterstützter Release-Start.

## Offline- und Lebenszyklus

New Life, Spielen, Speichern, Laden und Replay funktionieren ohne Konto oder Netz. Android Background und Browser-hidden-tab pausieren standardmäßig kontrolliert. Kein stilles Nachholen von Wanduhrzeit. Cloud-Fehler dürfen lokale Weltzustände nicht zurückrollen.

## Abnahme

Die Stack-Wahl wird erst nach realen Builds auf Android und Browser, identischem Replay-Hash, Save-Roundtrip und Touch-/Maus-Test festgelegt. Performance- und Speicherprofile werden pro Ziel protokolliert. 100.000 Einwohner sind ein Entwurfsziel, keine bestätigte Fähigkeit.
