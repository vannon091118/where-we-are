# Host und Engine

## Status

**D-71 ist entschieden.** Raylib 5.5 ist der Desktop-Host für Gate 0, M1, M2, M3 und die Entwicklung. Der C11-Kern wird direkt über sein C-ABI gelinkt. Gate 0 ist mit Fenster, Testframe, PNG und `run.json` belegt. M1 baut die Welt aus `content/`, fährt 144 Ticks und zeigt Start- und Endzustand aus Kern-Views. M2 rendert in 480×270, skaliert ganzzahlig mit Letterbox und macht Ticks sowie Bürgerauswahl bedienbar. M3 zeigt die historische Auswahl-/Arbeits-Schale; die Arbeitszuweisung läuft über `SIMCORE_CMD_ASSIGN_WORK`. M3.1 zeigt die commandfreie Grund-UI aus Status, Welt, Inspektor und Werkzeugleiste mit Pixel Operator 8/16 px und Umlauten. M3.2 macht Figur, Site und Raum klickbar, liest den Inspektor aus Kern-Views und zeigt die Ursache am Objekt; S1/S2 sind belegt. M3.3 aktiviert „Arbeit“ und „Bauen“ über echte Commands; S3 ist in drei Auflösungen belegt. M3.4 ergänzt die sichtbare Bedürfnis-/Wissensfläche mit S4 in drei Auflösungen. M4 portiert Gelände, Kamera, Weltbild und HUD auf diesen Stand: `host/assets.c` lädt den gepackten Atlas, `host/camera.c` hält Mittelpunkt und Zoom, `host/world_view.c` und `host/world_chunks.c` zeichnen die 128×80-Region samt dynamischem Wasser-/Overlay-Pass, `host/hud.c` das HUD im Bildschirmraum; das Gelände selbst kommt aus `simcore/src/world_terrain.c`, `simcore/src/world_terrain_placement.c` und `simcore/src/world_terrain_views.c`. Bilder: [Gate 0](../09-planning/bilder/gate0-window.png), [M1-Start](../09-planning/bilder/raylib-m1-start.png), [M1-Ende](../09-planning/bilder/raylib-m1-end.png), [M2-Skalierung](../09-planning/bilder/raylib-m2-scaled.png), [M2-Interaktion](../09-planning/bilder/raylib-m2-interaction.png), [M3-Schale](../09-planning/bilder/raylib-m3-shell.png), [M3-Ereignisse](../09-planning/bilder/raylib-m3-events.png), [M3.1 1280×720](../09-planning/bilder/raylib-m3.1-s0-1280x720.png), [M3.2 S2 Site 1280×720](../09-planning/bilder/raylib-m3.2-s2-site-1280x720.png), [M3.3 Arbeit 960×540](../09-planning/bilder/raylib-m3.3-s3-arbeit-960x540.png), [M3.3 Arbeit 1280×720](../09-planning/bilder/raylib-m3.3-s3-arbeit-1280x720.png), [M3.3 Arbeit 1920×1080](../09-planning/bilder/raylib-m3.3-s3-arbeit-1920x1080.png), [M3.4 Wissen 1280×720](../09-planning/bilder/raylib-m3.4-s4-wissen-1280x720.png).

Android und ein vollständiger Browser-Spielbuild sind **nicht** gebaut und nicht abgenommen. Die Python-Preview stellt mit `/asset-lab` nur eine Browser-Galerie für denselben Asset-Katalog bereit; das ist keine Browser-Spielabnahme. Defold, Lua und die C++-Native-Extension liegen als Archiv unter `legacy/defold/` (D-79), sind kein Zwischenstand und keine Plattformoption; sie werden nicht gebaut und nicht gepflegt. D-34 und D-49 sind durch D-71 ersetzt. Der Browser ist ein eigenes, unbewiesenes Gate; Aufwand und Grenzen stehen in [browser-gate.md](browser-gate.md).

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

### Linux-Pakete

Mit root genügt die Paketliste, die der Quellbau wirklich braucht:

```bash
sudo apt-get update
sudo apt-get install -y build-essential pkg-config libx11-dev libxrandr-dev \
  libxi-dev libxcursor-dev libxinerama-dev libgl1-mesa-dev
```

Dieser Container läuft ohne root (`sudo`: `no new privileges`). Deshalb wurden
dieselben Pakete per `apt-get download` nach `/tmp/debs` geholt und mit
`dpkg-deb -x` nach `/tmp/sysroot` entpackt. Die Kette darunter lief mit:

```bash
export CPATH=/tmp/sysroot/usr/include
export LIBRARY_PATH=/tmp/sysroot/usr/lib/x86_64-linux-gnu
export PKG_CONFIG_PATH=/tmp/sysroot/usr/lib/x86_64-linux-gnu/pkgconfig:/tmp/sysroot/usr/share/pkgconfig
```

Mit root installierten Paketen sind diese drei Variablen nicht nötig. Wer den
Host aus dem lokalen Sysroot auch starten will, setzt zusätzlich
`LD_LIBRARY_PATH=/tmp/sysroot/usr/lib/x86_64-linux-gnu`.

### Bauen

Die Kette ist für Linux und Windows gleich. Windows setzt vorher die lokale
Toolchain in den PATH (`export PATH="$PWD/tools/w64devkit/bin:$PATH"`); Linux
braucht nur die Pakete oben.

```bash
python scripts/fetch_raylib.py
make -C build/vendor/raylib-5.5/src PLATFORM=PLATFORM_DESKTOP \
  RAYLIB_LIBTYPE=STATIC GRAPHICS=GRAPHICS_API_OPENGL_21
python scripts/gen_host_content.py
python scripts/build_gelaende_atlas.py
python scripts/build_asset_atlas.py
python scripts/verify_visual_assets.py
make -C cpp-core all
make -C cpp-core test
make -C host
```

`make -C cpp-core test` muss `0 failed` melden. Unter Linux heißt die Binary
ohne Endung:

```bash
./host/build/where-we-are-host --world-live
```

Unter Windows heißt dieselbe Datei `where-we-are-host.exe`; die übrigen
Belegmodi (`--sequence S1`, `--sequence S2`, `--assets`, `--world`) stehen
unten. Die `.exe`-Zeile ist kein Linux-Aufruf.

### Verifikation dieses Laufs

Am 01.12.2026 wurde die Kette in diesem Linux-Container ausgeführt, nachdem
`build/vendor/raylib-5.5`, `build/raylib-5.5.tar.gz`, `cpp-core/build` und
`host/build` gelöscht waren:

| Schritt | Ergebnis |
|---|---|
| `scripts/fetch_raylib.py` | Exit 0, Tarball-SHA geprüft |
| Raylib-Quellbau | Exit 0, `libraylib.a` 2.769.772 Bytes |
| Content, Gelände-/Asset-Atlas | Exit 0, 226 Zeichnungen |
| `verify_visual_assets.py` | PASS |
| `make -C cpp-core all` | Exit 0 |
| `make -C cpp-core test` | Exit 0, `380 passed, 0 failed` |
| `make -C host` | Exit 0, ELF 64-bit, 1.701.872 Bytes |

Der Host wurde gebaut, aber nicht gestartet: In diesem Container gibt es keinen
X-Server. Windows wurde hier nicht gebaut; die Windows-Kette bleibt Zielpfad,
nicht Beleg dieses Laufs.

Ohne Argument öffnet der Host den interaktiven M3.3-Zustand; Figur, Site,
Raum und Bauplatz sind per Klick wählbar. `--sequence S1`/`S2` schreiben die
M3.2-Belege. Die M3.3-/M3.4-Belege (S3/S4) sind archiviert; ihre Runner
wurden bei der Repo-Hygiene entfernt, `scripts/verify_m33.py` und
`scripts/verify_m34_visible.py` prüfen die Belege. `--assets` rendert den gemeinsamen Atlas samt Animations-Samples; `--world-live` öffnet die native P4-Weltansicht mit fortlaufender Animationszeit: WASD oder Pfeiltasten verschieben die Kamera zoomabhängig, das Mausrad zoomt zwischen 20 und 450 % um den Zeiger, ein Klick wählt die Stätte unter dem Cursor, das HUD zeigt Zoom und Auswahl, Escape schließt. `--world` schreibt weiterhin P4-Screenshots. Die statischen Belegmodi
(`--assets`, `--map`, `--world`, `--hud`) zeichnen mit dem festen Takt aus
`host/evidence_time.h` und sind byte-reproduzierbar; nur `--world-live` nutzt
bewusst die Wanduhr. `host/world_evidence.c/h` schreibt den passenden JSON-Metakatalog
(`docs/09-planning/bilder/raylib-p4-world.json`) getrennt vom Zeichenpfad — die
Projektion zeichnet, der Schreiber dokumentiert nur, was gezeichnet wurde. Der
M3.1-`--demo`-Lauf ist ein archivierter historischer Beleg und wird nicht neu
erzeugt.

### Neue Welt sichtbar starten

**Stand:** Wüstenphysik-Commit (Trockenheit als Regionszustand, Save-Version 16). `--new-world <zieljahr>` ist der sichtbare Einstieg: Vorprüfung der
Startbedingungen, Start bei Jahr 0, dann ein Jahreslauf je Jahr bis zum
gewählten Ziel (0–1000), danach Übergabe an den Spielbetrieb. Der Host zählt
kein Jahr selbst; HUD und Übergabe lesen das Jahr aus dem Kern
(`simcore_get_year`).

`--new-world-frames <zieljahr>` läuft denselben Pfad und schreibt bei Jahr 0,
30 und am Zieljahr einen Frame plus Pixel-Hash aus `LoadImageFromScreen` nach
`docs/09-planning/bilder/raylib-newworld-frames.json`. Beleg (Seed 20261128,
der `HOST_SEED`): Jahr 0 → 1997 Menschen, 30 Siedlungen, 30 Chronikzeilen; Jahr 30 → 2724/35, 48 Zeilen; Jahr 300 → 2598/44, 260 Zeilen, `hashBefore` `8688a138b39fd37777e98595197b5fa406b1d770f6589392aefec96331652833`, `hashAfter` `f28192da1c81a58af6421bd003cca20e18f5bc8dfe89907330dffbc87aa9ac10`.

Im Bild steht seit dem 2026-12-04 das Chronik-Panel: `host/history_panel.c`
zeigt „CHRONIK Jahr 300  260 Zeilen“ und die sechs jüngsten Einträge mit Jahr,
Art, Region und Fraktion aus `simcore_get_history`. Die Zeilen sind dieselben,
die der JSON-Beleg unter `chronik` führt, und die Zahl stimmt mit
`newworld 20261128 300` überein (260). Die Pixel-Hashes in
`raylib-newworld-frames.json` stammen vom Lauf vor der Trockenheit und wurden
hier nicht neu erhoben: der Frame-Lauf scheitert in dieser Umgebung an Weston
(A-76/A-77). Die Zahlen oben kommen aus `newworld 20261128 300`, nicht aus Pixeln.

Ohne Bildschirm braucht der Lauf drei Dinge: Raylib aus dem Quellbaum
(`RAYLIB_DIR`), einen Wayland-Compositor mit Headless-Backend und Xwayland als
X-Ersatz, dazu Mesa-`swrast` für GLX. Xvfb und Xtigervnc scheiden hier aus
(`GLX: GLX extension not found`).

```bash
RAYLIB_DIR=/tmp/raylib-5.5 LIBRARY_PATH=/tmp/xroot/usr/lib/x86_64-linux-gnu \
  CPATH=/tmp/xroot/usr/include make -C host
DISPLAY=:109 LD_LIBRARY_PATH=/tmp/xroot/usr/lib/x86_64-linux-gnu \
  LIBGL_DRIVERS_PATH=/tmp/xroot/usr/lib/x86_64-linux-gnu/dri \
  LIBGL_ALWAYS_SOFTWARE=1 MESA_LOADER_DRIVER_OVERRIDE=swrast \
  ./host/build/where-we-are-host --new-world-frames 300
```

Die Chronik des Laufs (was ein Jahr an Siedlungen, Herrschaft und Bevölkerung
wirklich verändert hat) steht in
[world-history-and-factions](../03-world/world-history-and-factions.md); Lauf-,
Ladezeit und Save-Größe in
[newworld-messung](../08-validation/newworld-messung.md).

Auf Windows kommt die Toolchain aus `tools/w64devkit` (nicht versioniert). Der Host linkt `cpp-core/build/libsimcore.a` und `build/vendor/raylib-5.5/src/libraylib.a` statisch; Laufzeitbibliotheken der Engine gibt es nicht. OpenGL 2.1 ist die kleinste gemeinsame Grafikschnittstelle, die der Host verlangt.

## Gate-0-, M1-, M2-, M3-, M3.1-, M3.2-, M3.3- und M3.4-Beleg

| Beleg | Pfad | Inhalt |
|---|---|---|
| Gate-0-Fensterbild | `docs/09-planning/bilder/gate0-window.png` | 1280×720, Testframe, Kern gelinkt |
| Gate-0-Laufzeitdaten | [gate0-run.json](../09-planning/bilder/gate0-run.json) | Raylib 5.5, OpenGL 2.1, 1280×720, Kern `linked` |
| M1-Start/Ende | `docs/09-planning/bilder/raylib-m1-start.png`, `docs/09-planning/bilder/raylib-m1-end.png` | 1280×720, Tick 0 und 144 aus Kern-Views |
| M1-Laufzeitdaten | [raylib-m1-run.json](../09-planning/bilder/raylib-m1-run.json) | Hashes, Tick/Tag, Bürger, Stätten, Beeren, Ast, Status |
| M2-Skalierung/Interaktion | `docs/09-planning/bilder/raylib-m2-scaled.png`, `docs/09-planning/bilder/raylib-m2-interaction.png` | 480×270-Inhalt 2×, 160/90-Letterbox, Tick 24/P2 |
| M2-Laufzeitdaten | [raylib-m2-run.json](../09-planning/bilder/raylib-m2-run.json) | Scale, Offsets, Viewport, Klickkoordinaten, drei Hashes |
| M3-Schale/Interaktion/Ereignisse | `docs/09-planning/bilder/raylib-m3-shell.png`, `docs/09-planning/bilder/raylib-m3-interaction.png`, `docs/09-planning/bilder/raylib-m3-events.png` | Status, Auswahl, Arbeit #4, Kernereignis bei Tick 288 |
| M3-Laufzeitdaten | [raylib-m3-run.json](../09-planning/bilder/raylib-m3-run.json) | Drei Hashes, P2/#4, Ereignis, Layoutprüfungen, 24 Tick-Klicks |
| M3.1-PNGs/UI | drei PNGs unter `docs/09-planning/bilder/` (`raylib-m3.1-s0-960x540.png`, `raylib-m3.1-s0-1280x720.png`, `raylib-m3.1-s0-1920x1080.png`) plus drei UI-Dumps | S0/Tick 0, 480×270-Puffer, Pixel Operator 8/16, 75 Widgets |
| M3.1-Laufzeitdaten | [raylib-m3.1-s0-run.json](../09-planning/bilder/raylib-m3.1-s0-run.json), [state.json](../09-planning/bilder/raylib-m3.1-s0-state.json) | Kernhash, leere Commands, 5/9/23/12 Views, Pixel-SHA |
| M3.2-PNGs/UI | 18 PNGs und UI-Dumps unter `docs/09-planning/bilder/` (S1/S2, Figur/Site/Raum in drei Auflösungen) | Figur/Site/Raum in 960×540, 1280×720, 1920×1080; 18 PNGs plus UI-Dumps |
| M3.2-Laufzeitdaten | [s1-run.json](../09-planning/bilder/raylib-m3.2-s1-run.json), [s1-state.json](../09-planning/bilder/raylib-m3.2-s1-state.json), [s2-run.json](../09-planning/bilder/raylib-m3.2-s2-run.json), [s2-state.json](../09-planning/bilder/raylib-m3.2-s2-state.json) | S1/S2, Start-/End-Hashes, Tagesration, Transfer, Mahlzeit, Auswahl, Pixel-SHA |
| M3.3-PNGs/UI | neun PNGs und UI-Dumps unter `docs/09-planning/bilder/` (arbeit/bau/raum × 960×540/1280×720/1920×1080) | Arbeit, Bauplatz, Raum 2 in drei Auflösungen; Werkzeugfokus, Disabled/Grund, Pixel-SHA |
| M3.3-Laufzeitdaten | [run.json](../09-planning/bilder/raylib-m3.3-s3-run.json), [state.json](../09-planning/bilder/raylib-m3.3-s3-state.json) | S3, Start-/End-Hash, sechs Klickpfade, Arbeitsplatz 2→4, Räume 1→2, Ast 59→58 |
| Testlauf | `cpp-core/build/test_simcore` | aktuell grün, 0 fehlgeschlagen (Zahl und Stand: [task-status](../09-planning/task-status.md)); M1–M3.4 historisch 304 (Changelog 2026-11-28) |
| M3.4 headless | [m34-s5-headless.json](../09-planning/bilder/m34-s5-headless.json), [m34-s6-headless.json](../09-planning/bilder/m34-s6-headless.json) | Bedürfnisse/Wissen und physische Kette Holz/Stein/Eisen |
| M3.4-PNGs/UI | neun PNGs und UI-Dumps unter `docs/09-planning/bilder/` (bedarf/mahlzeit/wissen × 960×540/1280×720/1920×1080) | Bedarf, Mahlzeit, Wissen in drei Auflösungen; fünf Bedürfniszeilen, Wissenspanel, Fokus, Pixel-SHA |
| M3.4-Laufzeitdaten | [run.json](../09-planning/bilder/raylib-m3.4-s4-run.json), [state.json](../09-planning/bilder/raylib-m3.4-s4-state.json) | S4, Start-/End-Hash, Tick 4.490, Rezepte 19/15/10/12, Erkenntnis id 4, Rezept 14 |
| Quellstand | `host/sim_host.c`, `host/session.c`, `host/world.c`, `host/world_view.c`, `host/world_entities.c`, `host/world_actors.c`, `host/world_chunks.c`, `host/world_rooms_view.c`, `host/world_roof_view.c`, `host/world_hud.c`, `host/world_demo.c`, `host/live_actions.c`, `host/live_build.c`, `host/live_draw.c`, `host/live_panels.c`, `host/m5_capture.c`, `host/m5_live.c`, `host/m51_live.c`, `host/m52_live.c`, `host/m6_live.c`, `host/save_store.c`, `host/save_menu.c`, `host/save_check.c`, `host/map_demo.c`, `host/hud.c`, `host/hud_demo.c`, `host/camera.c`, `host/assets.c`, `host/selection.c`, `host/ui.c`, `host/ui_inspector.c`, `host/ui_chrome.c`, `host/m32.c`, `host/m32_io.c`, `host/demo.c`, `host/view.c`, `host/font.c`, `host/ui_dump.c`, `host/state_dump.c`, `host/draw_dump.c`, `host/hash.c`, `host/generated_content.h`, `host/Makefile` | C-ABI-Welt, Renderpuffer, Auswahl/Lage, Weltbild, HUD, Belege. `host/actions.c` (239 Zeilen) bleibt der historische M3.3-Pfad und steht nicht im Makefile; der Live-Pfad liegt in `host/live_actions.c`. Der Live-Host tickt seit M5.0 in fester Taktung; M5.1–M5.5 verbinden Arbeit, freie Platzierung, Räume, Panels, Dachordnung und Inspektor. M5.3 ist Teil von `verify_m5.py` und zusätzlich als eigene `verify_roof_lod.py`-Abnahme (Dach plus M6-LOD) PASS; M6 ergänzt Wege, Agenten, Transport und LOD. Belege: [M5-Beleg](../08-validation/m5-evidence.md), [M6-Kern](../09-planning/bilder/m6-core.json), [SaveStore](../09-planning/bilder/save-store-check.json). Der Desktop-SaveStore schreibt drei Slots atomar und bietet ein Menü mit F5; Android/Browser bleiben eigene Gates. |

Die Testzahl stammt aus `make -C cpp-core test`, die LOC-Zahl aus `config/loc-limits.json`; Bildzahlen und Views sind gegen die verlinkten Laufzeitdaten geprüft.

Die M1-/M2-/M3-PNGs entstanden mit `ExportImage(LoadImageFromScreen(), ...)`; Raylib verwirft bei `TakeScreenshot` Verzeichnisanteile und schrieb das Bild sonst ins Wurzelverzeichnis. M3.1 bis M3.4 rendern den 480×270-Puffer und setzen ihn für die Belege exakt auf 960×540, 1280×720 oder 1920×1080 (Nearest-Neighbor, Letterbox) — unabhängig von der aktuellen Fensterfläche. `scripts/gen_host_content.py` erzeugt Header und M1-/M2-/M3-/M3.1-/S1-/S2-/S3-Sequenzen aus derselben `content/`-Quelle; S4 liegt als eigene, geprüfte Command-Datei daneben; `scripts/verify_sequence.py` prüft S1/S2, `scripts/verify_m33.py` prüft S3 mit State, Klickpfad, UI, PNGs und Wiederholung, `scripts/verify_m34_visible.py` prüft S4 mit drei Ansichten und neun Belegen. `scripts/verify_mutation.py` fährt die Rot/Grün-Matrix: je Prüfung wird ein Goldwert verfälscht (muss BLOCK liefern), danach zurückgeschrieben (muss PASS liefern); `--list` zeigt die Fälle, `--only 0,3-5` beschränkt den Lauf.

## Darstellung

Der Host zeichnet seit M2 in einen 480×270-Renderpuffer und präsentiert ihn per Kern-View → ganzzahliger Skalierung (2× oder 4×) → Letterbox. 960×540 ist 2×, 1280×720 ist 2× mit Letterbox, 1920×1080 ist 4×. 640×360 ist keine Zielauflösung. Nearest-Neighbor, keine Runtime-Zeichnung, Atlas als Build-Ausgabe. M3.1 ergänzt die commandfreie Grund-UI mit Pixel Operator; M3.2 macht Figur, Site und Raum klickbar und zeigt die Ursache am Objekt; M3.3 belegte Arbeit und Bauen am festen Bauplatz 7,0; der S3-Runner ist archiviert, `host/actions.c` steht nicht im Build. M3.4 zeigt Bedürfnisse/Wissen in S4 und belegt die physische Kette zusätzlich headless in S5/S6. Kamera und Karte sind in `--world-live` bedienbar; Arbeit und Bauen am Kartenklick, Räume im Weltbild, Panels und die Dachordnung sind seit M5 belegt. M6 liefert Agentenposition, Route, Wear, Transport und LOD aus dem Kern; der Host interpoliert nur. Die Bildmatrix liegt in 480×270, 960×540 und 1920×1080 vor. Die First-/Traufenkonstruktion ist in `host/world_roof_view.c` umgesetzt und im Dachbild samt negativer Probe belegt. Offen bleiben Android-/Browser-Save, M7 und Touch; der Desktop-SaveStore ist belegt.

## Weltkarte: Planet-Wrap und Oval (T2)

Die Region ist topologisch ein Planet: `x` läuft am Rand um, `y` ist an den
Polen geklemmt. Der Sampler (`simcore/include/simcore_field.h`,
`simcore/src/world_field.c`) ist der Owner der Naht im Kern (CLI, Tests); der
Host hält dieselbe Karte als periodisches Feld und wendet dieselbe Regel über
`host/field_geometry.c` an, Kamera und Anzeige rechnen nicht selbst. Weltmaße und Oval-Stauchung
`sqrt(1-lat²)` liegen in `host/field_geometry.c`, die Streifenprojektion in
`host/world_projection.c`. Feldversion 2 (`SIMCORE_FIELD_VERSION`); ein Save mit
Feldversion 1 wird abgewiesen. Referenzläufe (Parität, Golden, Belege) behalten
den Referenzseed 20261128, Spiel-Läufe ziehen einen eigenen Seed. Beleg:
[T2](../08-validation/t2-planet-wrap.md).

## Defold ist Archiv

Die sieben Defold-Dateien (`legacy/defold/game.project`, `legacy/defold/main/main.collection`, `legacy/defold/main/main.go`, `legacy/defold/main/main.script`, `legacy/defold/simcore/ext.manifest`, `legacy/defold/simcore/ext.properties`, `legacy/defold/simcore/src/simcore_extension.cpp`) liegen seit 30.11.2026 unter `legacy/defold/` (D-79). `legacy/` ist versioniert, steht aber nicht im Scan und nicht im Build. Sie sind ein früher Strukturversuch und werden nicht als aktueller Host ausgegeben. Eine Reaktivierung wäre eine neue Entscheidung mit eigenem Gate; sie erbt keinen Desktop-Beleg. Der Schritt ist in [defold-archive.md](../08-validation/defold-archive.md) belegt.

## Lizenz und Risiken

Raylib steht unter der zlib-Lizenz; Hinweise und der gepinnte SHA stehen in [third-party.md](third-party.md). Der Tarball wird vor dem Entpacken geprüft. Ein abweichender SHA ist ein Buildfehler. Die statische Bindung bedeutet: Eine Raylib-Schwachstelle wird erst durch ein neues Pin sichtbar; deshalb wird der Pin bei jedem Engine-Slice geprüft, nicht still aktualisiert.

## Abnahme

Gate 0 Desktop gilt als bestanden, wenn:

1. der Host aus dem gepinnten Raylib und dem aktuellen Kern baut,
2. das Fenster 1280×720 öffnet und einen Frame zeichnet,
3. ein PNG mit 1280×720 am vereinbarten Pfad liegt,
4. die `run.json` Raylib-Version, Grafikschnittstelle und Kern-Link nennt,
5. die Sichtprüfung des Bildes erfolgt ist.

M1 gilt als bestanden, wenn der Content-Generator Header und Sequenz aus `content/` schreibt, der Host dieselbe Sequenz über das C-ABI fährt, Host- und CLI-Hash übereinstimmen, beide PNGs aus dem echten Fenster stammen und `scripts/verify_m1.py` PASS meldet. Details: [M1-Beleg](../08-validation/raylib-m1-evidence.md).

M2 gilt als bestanden, wenn der Host aus einem 480×270-Renderpuffer ganzzahlig skaliert, Klicks durch die Letterbox korrekt auf virtuelle Flächen abbildet, eine Klickfolge Ticks/Auswahl über das C-ABI ändert und `scripts/verify_m2.py` für 0/12/24 Ticks dieselben Host-/CLI-Hashes sowie die PNGs bestätigt. Details: [M2-Beleg](../08-validation/raylib-m2-evidence.md).

M3 gilt als bestanden, wenn Status, Auswahl, Arbeit und Ereignisse aus `simcore_*`-Views stammen, die Arbeitszuweisung über `SIMCORE_CMD_ASSIGN_WORK` läuft, die Layoutprüfungen für 960×540, 1280×720 und 1920×1080 den virtuellen Punkt zurückführen und `scripts/verify_m3.py` für die M3-Sequenz dieselben drei Host-/CLI-Hashes, 288 Ticks, P2/#4, ein Kernereignis und die drei PNGs bestätigt. Details: [M3-Beleg](../08-validation/raylib-m3-evidence.md).

M3.1 gilt als bestanden, wenn die Grund-UI ausschließlich aus Kern-Views zeichnet, S0 keinen Command sendet, alle Texte in ihren Rechtecken liegen, die drei Zielauflösungen und UI-Dumps stimmen und der damalige S0-Verifier PASS meldet. Der S0-Beleg bleibt archiviert. Details: [M3.1-Beleg](../08-validation/raylib-m3.1-evidence.md).

M3.2 gilt als bestanden, wenn Figur, Site und Raum per Klick durch dieselbe Letterbox-Abbildung auswählbar sind, der Inspektor die Kern-Views zeigt, die Ursache direkt am Objekt liegt, S1 und S2 Seed/Allowlist/Diffs erfüllen, alle 18 Zielbilder und UI-Dumps geometrisch sauber sind und `scripts/verify_sequence.py --repeat` byte-identische Belege liefert. Details: [M3.2-Beleg](../08-validation/raylib-m3.2-evidence.md).

M3.3 gilt als bestanden, wenn „Arbeit“ die gewählte Person über `SIMCORE_CMD_ASSIGN_WORK` an eine Arbeits-Site bindet, „Bauen“ den Bauplatz 7,0 über `SIMCORE_CMD_BUILD_ROOM` als Weg baut, S3 Start-/End-Hash und Ressourcen korrekt hält, die neun Zielbilder und UI-Dumps in 960×540, 1280×720 und 1920×1080 sauber sind und `scripts/verify_m33.py --repeat` byte-identische Belege liefert. Details: [M3.3-Beleg](../08-validation/raylib-m3.3-evidence.md).

M3.4 gilt als bestanden, wenn die S4-Fläche Bedürfnisse, Mahlzeit und Wissen aus echten Kern-Views zeigt, die Rezepte 19/15/10/12 nur über Commands laufen, der Endzustand Erkenntnis id 4 und Rezept 14 frei hält, alle neun Zielbilder und UI-Dumps in 960×540, 1280×720 und 1920×1080 sauber sind und `scripts/verify_m34_visible.py --repeat` byte-identische Belege liefert. Details: [M3.4-Beleg sichtbar](../08-validation/m34-visible-evidence.md).

Für Android und Browser gilt weiterhin: kein Build, kein Beleg, keine Behauptung.
