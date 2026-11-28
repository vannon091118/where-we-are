# Host und Engine

## Status

**D-71 ist entschieden.** Raylib 5.5 ist der Desktop-Host für Gate 0 und die Entwicklung. Der C11-Kern wird direkt über sein C-ABI gelinkt. Gate 0 ist für den Desktop belegt: Der Host öffnet ein Fenster mit 1280×720, zeichnet einen Testframe, schreibt ein PNG und eine `run.json`. Bild: [gate0-window.png](../09-planning/bilder/gate0-window.png).

Android und Browser sind **nicht** gebaut und nicht abgenommen. Defold, Lua und die C++-Native-Extension bleiben als Zwischenstand im Repository; sie sind weder gelöscht noch der aktuelle Host. D-34 und D-49 sind durch D-71 ersetzt.

## Warum Raylib

- Der Host spricht denselben C11-Kern wie Tests, CLI und spätere Clients. Keine Brücke, keine zweite Regelquelle.
- Raylib ist klein, statisch linkbar und für 2D-Kacheln ausreichend. Kein Engine-SDK im Kern.
- Der Desktop-Pfad lässt sich lokal und ohne Cloud-Builder vollständig prüfen. Genau das war Gate 0.
- Der Host bleibt austauschbar: Der Kern kennt weder Fenster noch Raylib.

## Grenze zwischen Simulation und Host

Der Kern besitzt Weltzustand, Tick, Commands, Events, RNG, Hash, Bevölkerung, Arbeit, Wissen, Gebäude und Persistenz. Der Host besitzt Fenster, Eingabe, UI, Darstellung und Lebenszyklus. Er liest Views und schickt Commands; er schreibt keinen Simulationszustand und würfelt nicht.

Der Host darf Auswahl, Kamera, Zoom und Layout als Anzeigezustand halten. Diese Werte gehen nicht in den kanonischen Hash. Sobald der Host eine fachliche Entscheidung trifft, ist das ein Fehler, kein Feature.

## Build und Pin

Raylib 5.5 ist über Tag, Commit und Tarball-SHA gepinnt: `scripts/raylib-pin.json`, Abruf über `scripts/fetch_raylib.py`. Die Quelle liegt unter `build/vendor/` und ist Build-Material, nicht Git-Inhalt.

```bash
python scripts/fetch_raylib.py
make -C build/vendor/raylib-5.5/src PLATFORM=PLATFORM_DESKTOP \
  RAYLIB_LIBTYPE=STATIC GRAPHICS=GRAPHICS_API_OPENGL_21
make -C cpp-core build/libsimcore.a
make -C host
./host/build/where-we-are-host.exe
```

Auf Windows kommt die Toolchain aus `tools/w64devkit` (nicht versioniert). Der Host linkt `libsimcore.a` und `libraylib.a` statisch; Laufzeitbibliotheken der Engine gibt es nicht. OpenGL 2.1 ist die kleinste gemeinsame Grafikschnittstelle, die der Host verlangt.

## Gate-0-Beleg

| Beleg | Pfad | Inhalt |
|---|---|---|
| Fensterbild | `docs/09-planning/bilder/gate0-window.png` | 1280×720, Testframe, Kern gelinkt |
| Laufzeitdaten | [gate0-run.json](../09-planning/bilder/gate0-run.json) | Raylib 5.5, OpenGL 2.1, 1280×720, Kern `linked` |
| Testlauf | `cpp-core/build/test_simcore.exe` | 304 bestanden, 0 fehlgeschlagen |
| Quellstand | `host/main.c`, `host/Makefile` | Fenster, Frame, Export, Kern-Link |

Das PNG entsteht mit `ExportImage(LoadImageFromScreen(), ...)`, nicht mit `TakeScreenshot`: Raylib verwirft bei `TakeScreenshot` Verzeichnisanteile und schrieb das Bild sonst ins Wurzelverzeichnis. Der Beleg liegt deshalb am vorgeschriebenen Pfad.

## Darstellung

Der Host zeichnet noch keinen Spielstand, sondern einen Testframe. Die spätere Kette ist: Kern-View → 480×270-Renderpuffer → ganzzahlige Skalierung (2× oder 4×) → Letterbox. 960×540 ist 2×, 1280×720 ist 2× mit Letterbox, 1920×1080 ist 4×. 640×360 ist keine Zielauflösung. Nearest-Neighbor, keine Runtime-Zeichnung, Atlas als Build-Ausgabe.

## Defold als Zwischenstand

Die Defold-Dateien (`game.project`, `main/`, `simcore/ext.manifest`) bleiben liegen. Sie sind ein früher Strukturversuch und werden nicht als aktueller Build ausgegeben. Ein Defold-Build für Android oder HTML5 ist in dieser Umgebung nicht nachgewiesen. Wenn Android oder Browser später wieder ein Ziel werden, brauchen sie ein eigenes Gate mit echtem Gerät, echtem Browser und identischem Replay-Hash; sie erben keinen Desktop-Beleg.

## Lizenz und Risiken

Raylib steht unter der zlib-Lizenz; Hinweise und der gepinnte SHA stehen in [third-party.md](third-party.md). Der Tarball wird vor dem Entpacken geprüft. Ein abweichender SHA ist ein Buildfehler. Die statische Bindung bedeutet: Eine Raylib-Schwachstelle wird erst durch ein neues Pin sichtbar; deshalb wird der Pin bei jedem Engine-Slice geprüft, nicht still aktualisiert.

## Abnahme

Gate 0 Desktop gilt als bestanden, wenn:

1. der Host aus dem gepinnten Raylib und dem aktuellen Kern baut,
2. das Fenster 1280×720 öffnet und einen Frame zeichnet,
3. ein PNG mit 1280×720 am vereinbarten Pfad liegt,
4. die `run.json` Raylib-Version, Grafikschnittstelle und Kern-Link nennt,
5. der Kern-Testlauf 304/0 meldet,
6. die Sichtprüfung des Bildes erfolgt ist.

Für Android und Browser gilt weiterhin: kein Build, kein Beleg, keine Behauptung.
