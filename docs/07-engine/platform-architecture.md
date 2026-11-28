# Plattformarchitektur

## Ziel und Status

Desktop ist der erste belegte Host. **D-71** legt Raylib 5.5 als Desktop-Host fest: Der C11-Kern wird direkt über sein C-ABI gelinkt, der Host besitzt Fenster, Eingabe, UI und Darstellung. Gate 0 ist mit Fenster, PNG und `run.json` belegt; M1 mit der 144-Tick-Sequenz und identischem Host-/CLI-Hash; M2 mit 480×270-Renderpuffer, Letterbox und bedienbaren Ticks/Auswahl; M3 mit der UI-Schale aus Status, Auswahl, Arbeit und Ereignissen.

Android und Browser sind spätere, eigene Gates. Sie sind weder gebaut noch abgenommen. Defold bleibt als Zwischenstand liegen; D-34 und D-49 sind ersetzt.

## Architektur

```text
Desktop (Windows, später Linux)
        Raylib-Host
  Fenster / Input / UI / Darstellung
              |
         simcore C-ABI
              |
      C11-Simulationskern
  Tick / Welt / Commands / RNG / Hash
              |
      Saves / Replays / Views

Später, getrennt:
Android / Browser -> eigenes Gate, eigener Beleg
Defold / Lua / C++-Extension -> Zwischenstand, nicht aktueller Host
```

Der Kern importiert keine Raylib-, Windows-, UI-, Grafik-, Netzwerk- oder Dateisystem-API. Er wird headless getestet und liefert Views, die der Host liest. Der Host schreibt keine Simulationswahrheit.

## Verantwortlichkeiten

- **C11-Kern:** Weltzustand, Simulation, Phasen, Commands, Events, RNG, Hash, Scheduler, Snapshot und plattformneutrale Save-/Replay-Daten.
- **Raylib-Host:** Fenster, Eingabe, UI, Darstellung, Animation, Audio und Lebenszyklus. Keine fachlichen Regeln.
- **Plattformadapter:** lokale SaveStore, Export/Import, Lifecycle und Input. Der Desktop-Adapter ist der erste.
- **Cloud:** Account-/Sync-/Community-API nur bei Bedarf. Cloud ist niemals Tick-Owner oder Simulationsautorität.

## Determinismus

- Framerate und Wanduhr sind keine Simulationsinputs.
- Tastatur und Maus werden in dieselben Commands übersetzt; Touch kommt erst mit einem mobilen Gate hinzu.
- Integer-/Festkomma-Vertrag für deterministische Entscheidungen.
- Golden-Vector-Tests für RNG, Hash und kanonische Bytes.
- Ein späteres Android-/Browser-Gate muss denselben Hash liefern; der Desktop-Beleg wird nicht auf sie übertragen.
- Der C11-Kern benötigt keine Threads. Optionales Multithreading darf nur eine gemessene Implementierungsoptimierung sein und keine andere Simulationsreihenfolge einführen.

## Darstellung und Auflösungen

Der Host zeichnet später in einen 480×270-Puffer und skaliert ganzzahlig: 960×540 mit 2×, 1280×720 mit 2× und Letterbox, 1920×1080 mit 4×. 640×360 ist keine Zielauflösung. Nearest-Neighbor, keine Runtime-Zeichnung, Atlas als Build-Ausgabe. Der aktuelle Testframe nutzt noch keine Spielassets.

## Offline und Lebenszyklus

New Life, Spielen, Speichern, Laden und Replay funktionieren ohne Konto oder Netz. Ein Fensterwechsel pausiert kontrolliert; es gibt kein stilles Nachholen von Wanduhrzeit. Cloud-Fehler dürfen lokale Weltzustände nicht zurückrollen.

## Abnahme

Desktop-Gate 0: Build aus dem Pin, Fenster, PNG, `run.json`, Kern 304/0, Sichtprüfung. M1: Content-Generator, 144 Ticks über das C-ABI, Start-/End-PNG, Host-/CLI-Hash gleich. M2: 480×270-Renderpuffer, 2×-Letterbox, Klickpfad über Bildschirm-→Virtuell-Koordinaten, 0/12/24-Hash gleich. M3: Status/Auswahl/Arbeit/Ereignisse aus Kern-Views, Arbeitszuweisung über das ABI, 288-Tick-Hash gleich, Layoutprüfungen für drei Fenstergrößen. Alles ist belegt.

Android/Browser: eigener Build, echtes Gerät bzw. echter Browser, identisches Replay, Save-Roundtrip und Touch-/Maus-Test. Dafür gibt es heute keinen Beleg. Performance- und Speicherprofile werden pro Ziel protokolliert; 100.000 Einwohner bleiben ein Entwurfsziel.
