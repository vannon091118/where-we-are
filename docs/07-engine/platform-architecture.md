# Plattformarchitektur

## Ziel und Status

Desktop ist der erste belegte Host. **D-71 und D-76** legen Raylib 5.5 als Desktop-Host fest: Der C11-Kern wird direkt über sein C-ABI gelinkt, der Host besitzt Fenster, Eingabe, UI und Darstellung. Gate 0 ist mit Fenster, PNG und `run.json` belegt; M1 mit der 144-Tick-Sequenz und identischem Host-/CLI-Hash; M2 mit 480×270-Renderpuffer, Letterbox und bedienbaren Ticks/Auswahl; M3 mit der Dev-Schale aus Status, Auswahl, Arbeit und Ereignissen; M4 mit Kern-Gelände, Content-Stätten, Chunk-Weltbild und HUD im Bildschirmraum.

Android und Browser sind spätere, eigene Gates. Sie sind weder gebaut noch abgenommen. Defold liegt unter `legacy/defold/` (D-79); D-34 und D-49 sind ersetzt. Den Browseraufwand bewertet [browser-gate.md](browser-gate.md).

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
Defold / Lua / C++-Extension -> legacy/defold/ (D-79), nicht im Build
```

Der Kern importiert keine Raylib-, Windows-, UI-, Grafik-, Netzwerk- oder Dateisystem-API. Er wird headless getestet und liefert Views, die der Host liest. Der Host schreibt keine Simulationswahrheit.

## Verantwortlichkeiten

- **C11-Kern:** Weltzustand, Simulation, Phasen, Commands, Events, RNG, Hash, Scheduler, Snapshot und plattformneutrale Save-/Replay-Daten.
- **Raylib-Host:** Fenster, Eingabe, UI, Darstellung, Animation, Audio und Lebenszyklus. Keine fachlichen Regeln.
- **Plattformadapter:** lokale SaveStore, Export/Import, Lifecycle und Input. Der Desktop-Adapter ist belegt; Android und Browser folgen mit ihren Gates.
- **Cloud:** Account-/Sync-/Community-API nur bei Bedarf. Cloud ist niemals Tick-Owner oder Simulationsautorität.

## Determinismus

- Framerate und Wanduhr sind keine Simulationsinputs.
- Tastatur und Maus werden in dieselben Commands übersetzt; Touch kommt erst mit einem mobilen Gate hinzu.
- Integer-/Festkomma-Vertrag für deterministische Entscheidungen.
- Golden-Vector-Tests für RNG, Hash und kanonische Bytes.
- Ein späteres Android-/Browser-Gate muss denselben Hash liefern; der Desktop-Beleg wird nicht auf sie übertragen.
- Der C11-Kern benötigt keine Threads. Optionales Multithreading darf nur eine gemessene Implementierungsoptimierung sein und keine andere Simulationsreihenfolge einführen.

## Darstellung und Auflösungen

Der Host zeichnet in einen 480×270-Puffer und skaliert ganzzahlig: 960×540 mit 2×, 1280×720 mit 2× und Letterbox, 1920×1080 mit 4×. 640×360 ist keine Zielauflösung. Point-Filter, keine Runtime-Zeichnung, Atlas als Build-Ausgabe. Die Welt liegt im Puffer, die UI folgt im Bildschirmraum. Gelände, Stätten und Figuren kommen aus Kern-Views und dem Atlas; der Vertrag steht in [presentation-contract.md](presentation-contract.md).

## Offline und Lebenszyklus

New Life, Spielen, Speichern, Laden und Replay funktionieren ohne Konto oder Netz. Ein Fensterwechsel pausiert kontrolliert; es gibt kein stilles Nachholen von Wanduhrzeit. Cloud-Fehler dürfen lokale Weltzustände nicht zurückrollen.

## Abnahme

Desktop-Gate 0: Build aus dem Pin, Fenster, PNG, `run.json`, Sichtprüfung. M1: Content-Generator, 144 Ticks über das C-ABI, Start-/End-PNG, Host-/CLI-Hash gleich. M2: 480×270-Renderpuffer, 2×-Letterbox, Klickpfad über Bildschirm-→Virtuell-Koordinaten, 0/12/24-Hash gleich. M3: Status/Auswahl/Arbeit/Ereignisse aus Kern-Views, Arbeitszuweisung über das ABI, 288-Tick-Hash gleich, Layoutprüfungen für drei Fenstergrößen. M4: Atlas 130 Zeichnungen, Kernkarte mit Digest, neun Stätten, Sichtleiter 20/100/450, Kern-Klick, HUD 2×/4×, Kamera ohne Hashwirkung. Alles ist belegt; Details im [M4-Beleg](../08-validation/raylib-m4-evidence.md).

Android/Browser: eigener Build, echtes Gerät bzw. echter Browser, identisches Replay, Save-Roundtrip und Touch-/Maus-Test. Dafür gibt es heute keinen Beleg. Performance- und Speicherprofile werden pro Ziel protokolliert; 100.000 Einwohner bleiben ein Entwurfsziel.
