# Host und Engine

## Status

**D-71 und D-76 sind entschieden.** Raylib 5.5 ist der Desktop-Host für Gate 0 und M1–M4. Der C11-Kern wird direkt über sein C-ABI gelinkt. Gate 0 ist mit Fenster, Testframe, PNG und `run.json` belegt. M1 baut die Welt aus `content/`, fährt 144 Ticks und zeigt Start- und Endzustand aus Kern-Views. M2 rendert in 480×270, skaliert ganzzahlig mit Letterbox und macht Ticks sowie Bürgerauswahl bedienbar. M3 zeigt die Dev-Schale aus Status, Auswahl, Arbeit und Ereignissen. M4 liest die Kern-Geländekarte, backt Chunks, zeichnet Stätten und Figuren aus dem Atlas und setzt das HUD im Bildschirmraum. Bilder: [Gate 0](../09-planning/bilder/gate0-window.png), [M1-Start](../09-planning/bilder/raylib-m1-start.png), [M1-Ende](../09-planning/bilder/raylib-m1-end.png), [M2-Skalierung](../09-planning/bilder/raylib-m2-scaled.png), [M2-Interaktion](../09-planning/bilder/raylib-m2-interaction.png), [M3-Schale](../09-planning/bilder/raylib-m3-shell.png), [M3-Ereignisse](../09-planning/bilder/raylib-m3-events.png), [M4-Welt 100 %](../09-planning/bilder/raylib-p4-world-100.png), [M4-HUD 4×](../09-planning/bilder/raylib-p5-hud-4x.png).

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
python scripts/build_asset_atlas.py
make -C cpp-core build/libsimcore.a
make -C host
./host/build/where-we-are-host.exe --demo
./host/build/where-we-are-host.exe --world
./host/build/where-we-are-host.exe --hud
python scripts/verify_m3.py
python scripts/verify_m4.py
```

Ohne Argument öffnet der Host den interaktiven M3-Lauf: Maus auf `+1 Tick`, `+12 Ticks`, eine Bürgerzeile, eine Stätte oder `OHNE ARBEIT`; Tastatur `LEER`, `RECHTS`, `1`–`5`. `--world` und `--hud` schreiben die M4-Belege und beenden sich.

Auf Windows kommt die Toolchain aus `tools/w64devkit` (nicht versioniert). Der Host linkt `libsimcore.a` und `libraylib.a` statisch; Laufzeitbibliotheken der Engine gibt es nicht. OpenGL 2.1 ist die kleinste gemeinsame Grafikschnittstelle, die der Host verlangt.

## Gate-0-, M1-, M2- und M3-Beleg

| Beleg | Pfad | Inhalt |
|---|---|---|
| Gate-0-Fensterbild | `docs/09-planning/bilder/gate0-window.png` | 1280×720, Testframe, Kern gelinkt |
| Gate-0-Laufzeitdaten | [gate0-run.json](../09-planning/bilder/gate0-run.json) | Raylib 5.5, OpenGL 2.1, 1280×720, Kern `linked` |
| M1-Start/Ende | `docs/09-planning/bilder/raylib-m1-start.png`, `raylib-m1-end.png` | 1280×720, Tick 0 und 144 aus Kern-Views |
| M1-Laufzeitdaten | [raylib-m1-run.json](../09-planning/bilder/raylib-m1-run.json) | Hashes, Tick/Tag, Bürger, Stätten, Beeren, Ast, Status |
| M2-Skalierung/Interaktion | `docs/09-planning/bilder/raylib-m2-scaled.png`, `raylib-m2-interaction.png` | 480×270-Inhalt 2×, 160/90-Letterbox, Tick 24/P2 |
| M2-Laufzeitdaten | [raylib-m2-run.json](../09-planning/bilder/raylib-m2-run.json) | Scale, Offsets, Viewport, Klickkoordinaten, drei Hashes |
| M3-Schale/Interaktion/Ereignisse | `docs/09-planning/bilder/raylib-m3-shell.png`, `raylib-m3-interaction.png`, `raylib-m3-events.png` | Status, Auswahl, Arbeit #4, Kernereignis bei Tick 288 |
| M3-Laufzeitdaten | [raylib-m3-run.json](../09-planning/bilder/raylib-m3-run.json) | Drei Hashes, P2/#4, Ereignis, Layoutprüfungen, 24 Tick-Klicks |
| P1-Atlas | `raylib-p1-assets.png`, [raylib-p1-assets.json](../09-planning/bilder/raylib-p1-assets.json) | 125 Zeichnungen, 2×-Demo aus Atlas |
| P2-Karte | [raylib-p2-map.png](../09-planning/bilder/raylib-p2-map.png), [raylib-p2-map.json](../09-planning/bilder/raylib-p2-map.json) | 128×80, Digest `f471a9e4…` |
| P3-Preview | [raylib-p3-preview.png](../09-planning/bilder/raylib-p3-preview.png) | neun Kernpositionen, Preview liest Kern-Gelände |
| P4-Welt | [raylib-p4-world-20.png](../09-planning/bilder/raylib-p4-world-20.png), [100 %](../09-planning/bilder/raylib-p4-world-100.png), [450 %](../09-planning/bilder/raylib-p4-world-450.png), [Daten](../09-planning/bilder/raylib-p4-world.json) | Sichtleiter, Klick #1, Hash stabil |
| P5-HUD | [2×](../09-planning/bilder/raylib-p5-hud-2x.png), [4×](../09-planning/bilder/raylib-p5-hud-4x.png), [Daten](../09-planning/bilder/raylib-p5-hud.json) | HUD im Bildschirmraum, Strings aus Content |
| Testlauf | `cpp-core/build/test_simcore.exe` | 308 bestanden, 0 fehlgeschlagen |
| Quellstand | `host/sim_host.c`, `host/session.c`, `host/demo.c`, `host/world.c`, `host/view.c`, `host/ui.c`, `host/ui_events.c`, `host/generated_content.h`, `host/Makefile` | C-ABI-Welt, Renderpuffer, UI-Schale, Interaktion, Demo, Content-Generator |

Die PNGs entstehen mit `ExportImage(LoadImageFromScreen(), ...)`, nicht mit `TakeScreenshot`: Raylib verwirft bei `TakeScreenshot` Verzeichnisanteile und schrieb das Bild sonst ins Wurzelverzeichnis. Der Beleg liegt deshalb am vorgeschriebenen Pfad. `scripts/gen_host_content.py` erzeugt Header und M1-/M2-/M3-Sequenzen aus derselben `content/`-Quelle; `scripts/verify_m3.py` vergleicht die echten Host- und CLI-Hashes.

## Darstellung

Der Host zeichnet in einen 480×270-Renderpuffer und präsentiert ihn per Kern-View → ganzzahliger Skalierung (2× oder 4×) → Letterbox. 960×540 ist 2×, 1280×720 ist 2× mit Letterbox, 1920×1080 ist 4×. 640×360 ist keine Zielauflösung. Point-Filter ohne Weichzeichnen, keine Runtime-Zeichnung, Atlas als Build-Ausgabe. Die M3-Schale bleibt Dev-UI; die Spiel-UI sitzt seit P5 im Bildschirmraum. P4 liest Gelände aus dem Kern, Stätten aus Kern-Views, backt Chunks, sortiert nach Fußlinie und zeichnet Figuren aus dem Atlas. Kamera, Auswahl und Licht bleiben Anzeigezustand. Der Vertrag steht in [presentation-contract.md](presentation-contract.md).

## Preview als Referenz

`preview/` ist mit D-75 eingefroren. Sie ist die einzige vollständige Spieloberfläche des Zwischenstands und liest ab M4 Gelände, Stätten und Räume aus Kern-Views. Neue Features und neue Assets nur für die Preview sind untersagt; Löschung erst nach belegter Host-Parität.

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
5. der Kern-Testlauf 308/0 meldet,
6. die Sichtprüfung des Bildes erfolgt ist.

M1 gilt als bestanden, wenn der Content-Generator Header und Sequenz aus `content/` schreibt, der Host dieselbe Sequenz über das C-ABI fährt, Host- und CLI-Hash übereinstimmen, beide PNGs aus dem echten Fenster stammen und `scripts/verify_m1.py` PASS meldet. Details: [M1-Beleg](../08-validation/raylib-m1-evidence.md).

M2 gilt als bestanden, wenn der Host aus einem 480×270-Renderpuffer ganzzahlig skaliert, Klicks durch die Letterbox korrekt auf virtuelle Flächen abbildet, eine Klickfolge Ticks/Auswahl über das C-ABI ändert und `scripts/verify_m2.py` für 0/12/24 Ticks dieselben Host-/CLI-Hashes sowie die PNGs bestätigt. Details: [M2-Beleg](../08-validation/raylib-m2-evidence.md).

M3 gilt als bestanden, wenn Status, Auswahl, Arbeit und Ereignisse aus `simcore_*`-Views stammen, die Arbeitszuweisung über `SIMCORE_CMD_ASSIGN_WORK` läuft, die Layoutprüfungen für 960×540, 1280×720 und 1920×1080 den virtuellen Punkt zurückführen und `scripts/verify_m3.py` für die M3-Sequenz dieselben drei Host-/CLI-Hashes, 288 Ticks, P2/#4, ein Kernereignis und die drei PNGs bestätigt. Details: [M3-Beleg](../08-validation/raylib-m3-evidence.md).

M4 gilt als bestanden, wenn P1 den Atlas baut und der C-Loader ihn ohne Laufzeit-JSON zeichnet, P2 dieselbe Kernkarte in CLI und Host liefert, P3 neun Content-Stätten auf begehbaren Kernfeldern mit gleichem M3-Hash zeigt, P4 die Sichtleiter 20/100/450 mit Chunk-Bake, Fußsortierung, Figuren und Kern-Klick belegt und P5 Weltpuffer und HUD bei 2×/4× trennt. `scripts/verify_m4.py` prüft Bilder, Hashes, Digest, Klick und Strings. Details: [M4-Beleg](../08-validation/raylib-m4-evidence.md).

Für Android und Browser gilt weiterhin: kein Build, kein Beleg, keine Behauptung.
