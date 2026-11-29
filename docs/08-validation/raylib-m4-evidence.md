# M4-Beleg: Gelände, Stätten, Weltbild und HUD

Stand 28.11.2026. Der Beleg kommt aus dem echten Raylib-Host und aus
`simcore_cli`, nicht aus einer Vorschau oder einem Mock. Grundlage sind D-72,
D-74, D-75 und D-76 sowie der [Darstellungsvertrag](../07-engine/presentation-contract.md),
der [Assetvertrag](../07-engine/asset-contract.md) und
[Gelände und Stättenposition](../03-world/terrain-and-placement.md).

## Prüflauf

```bash
export PATH="$PWD/tools/w64devkit/bin:$PATH"
python scripts/build_asset_atlas.py
python scripts/gen_host_content.py
make -C cpp-core test
make -C host
./host/build/where-we-are-host.exe --assets
./host/build/where-we-are-host.exe --map
./host/build/where-we-are-host.exe --world
./host/build/where-we-are-host.exe --hud
python scripts/verify_sequence.py --repeat
python scripts/verify_m33.py --repeat
python scripts/verify_m34_visible.py --repeat
python scripts/verify_m34.py --repeat
python scripts/verify_m4.py
```

Der Kern meldet **314 bestanden, 0 fehlgeschlagen**: 304 Prüfungen aus M1–M3.4
plus zehn neue Geländeprüfungen. `verify_sequence.py`, `verify_m33.py`,
`verify_m34_visible.py`, `verify_m34.py` und `verify_m4.py` enden mit PASS; der
Preflight wird vor und nach der Änderung auf dem sauberen Baum ausgeführt.

## P1 — Atlas und C-Loader

`scripts/build_asset_atlas.py` liest 125 Zeichnungen, prüft Anker, Frames,
Dauer und Palette und schreibt:

- `build/assets/atlas.png` (512 × 462, Point-Filter beim Laden)
- `build/assets/atlas.bin` (fester Index, 160 Byte je Datensatz)
- `build/assets/manifest.json` (lesbare Prüfausgabe)

`host/assets.c` lädt den Index und die Textur einmal; `host_asset_frame` wählt
den Frame aus den Dauern. Es gibt kein JSON-Parsing zur Laufzeit und keine
Allokation je Bild. Der P1-Lauf zeichnet Baum, Menschenlauf, Raumkachel, Zelt,
Feuerstelle und Feld bei 2× und schreibt
[`raylib-p1-assets.png`](../09-planning/bilder/raylib-p1-assets.png) sowie
[`raylib-p1-assets.json`](../09-planning/bilder/raylib-p1-assets.json).

## P2 — Gelände im Kern

`simcore/src/world_terrain.c` erzeugt 128 × 80 Felder mit Version 1 aus
Festkomma-Rauschen, Fluss, Teich, Ufern, Klippen, Glättung, Streuung und
Anker-Constraints; `world_terrain_placement.c` prüft Footprints und stanzt sie,
`world_terrain.c` prüft die Baubarkeit, `world_terrain_views.c` liefert die
Lese-APIs. Die Karte ist `uint8`-Weltzustand, steht im Save v13
(10.264-Byte-Feldblock) und im Hash. Die View heißt
`simcore_get_field_terrain`; der Digest ist SHA-256 über die Felder.

- Karte mit gestempelten Stätten: `87f1e7fca9cd5a6ca70d9ec1034dc6482f5e442d2573b20b054b36d40f2c5981`
- P2 und P4 melden denselben Digest; beide lesen dieselbe M4-Welt.
- P2-Karte bei 20 %: [`raylib-p2-map.png`](../09-planning/bilder/raylib-p2-map.png),
  Daten: [`raylib-p2-map.json`](../09-planning/bilder/raylib-p2-map.json)
- Save-Größe mit Karte: 11.686 Byte, Version 13

Die Karte ist opt-in. `simcore_generate_terrain` erzeugt sie;
`simcore_enable_field_map` schaltet Footprint-Prüfung und Stempel vor dem
Anlegen der Stätten ein. Welten ohne Karte schreiben weiter Version 12 mit
1.422 Byte und behalten Bytefolge und Hash der M1–M3-Stände.

## P3 — Stättenposition aus Content

`content/site-instances.json` trägt je Stätte zwei Koordinaten: `x`/`y` für das
Raster der M3-Dev-Schale und `mapX`/`mapY` für die 128 × 80-Region. Beide stehen
in derselben Datei; der Host hat keine zweite Zahlenquelle. Die M4-Welt baut
ihre Stätten aus `mapX`/`mapY`, die M3-Sequenzen aus `x`/`y` und bleiben damit
byte-identisch zu ihren Belegen. Der Kern prüft Footprints und Überlappung auf
der Karte, stempelt den Hof und verbindet ihn mit dem Wasser.

| Stätte | Typ | Feld |
|---|---|---|
| 1 | Lagerzelt | 62/38 |
| 2 | Baum | 58/36 |
| 3 | Steinstreuung | 74/42 |
| 4 | Staude | 65/41 |
| 5 | Erz | 70/34 |
| 6 | Kohle | 72/34 |
| 7 | Freier Boden | 68/42 |
| 8 | Feuerstelle | 67/41 |
| 9 | Feld | 58/47 |

Die M4-Welt hat den Hash
`bea0b0df36133d2e54a9effa9a385405722c3ee456b652c90cbce71e086dbbd2`; Kamera,
Zoom, Auswahl und Licht ändern ihn nicht. Die M3-Sequenzen behalten ihre
eigenen Hashes: S1 `33a48ac0…`, S2 `9abc1f80…` (am 29.11. neu erzeugt),
S3 `c0f3e224…`, S4 `1a6d02ea…` → `c8416f86…` (historisch, Runner entfernt). `simcore_get_site_at` liefert zu einem Feld die
Stätte; der Klick in P4 nutzt ihn statt einer geratenen Zeichnung.

## P4 — Weltbild

`host/camera.c` hält Mittelpunkt und Zoom in Weltpunkten; `host/world_view.c`
sammelt Entitäten, `host/world_chunks.c` backt Felder und statische Streuung in
16 × 16-Feld-Chunks (512 × 512 Weltpunkte, 256 × 256 Texel), zeichnet sichtbare
Chunks, sammelt Stätten und Figuren und sortiert nach Fußlinie. Wasser und Gras
im Wind bleiben im dynamischen Pass. Figurenframes kommen aus
`simcore_citizen_view_t.action`, Figuren stehen am Feld ihres Arbeitsplatzes
(`workplace` → `simcore_get_site_info`); Stättenorte kommen aus
`simcore_get_site_info`, nicht aus dem Host. Schatten sind dieselbe Zeichnung,
getönt. Der Klickpfad fragt `simcore_get_site_at` und wählt die Kernstätte; die
Auswahl bleibt Anzeigezustand. Dieselbe Pipeline läuft interaktiv in
`--world-live` (Anker-Zoom, Pan, Stättenklick, HUD).

| Beleg | Pfad | Aussage |
|---|---|---|
| 20 % | [`raylib-p4-world-20.png`](../09-planning/bilder/raylib-p4-world-20.png) | ganze Region mit Rand |
| 100 % | [`raylib-p4-world-100.png`](../09-planning/bilder/raylib-p4-world-100.png) | Siedlung, Wege, Wasser, Figuren |
| 450 % | [`raylib-p4-world-450.png`](../09-planning/bilder/raylib-p4-world-450.png) | Zelthof und Figuren ohne Weichzeichnen |
| Auswahl | [`raylib-p4-select.png`](../09-planning/bilder/raylib-p4-select.png) | Klick auf Feld 63/39 markiert Stätte #1 |
| Abend | [`raylib-p4-dusk.png`](../09-planning/bilder/raylib-p4-dusk.png) | Lichtlage als Anzeigezustand |

Daten: [`raylib-p4-world.json`](../09-planning/bilder/raylib-p4-world.json).

Die Bilder sind Momentaufnahmen mit Wanduhr-Phase (`GetTime()` in
`host/world_demo.c`); zwei Läufe erzeugen verschiedene PNG-Bytes (gemessen:
0,35 % der Pixel, ausschließlich an den Figuren). Belegt sind Inhalt,
Geometrie und Kernzustand, nicht Byte-Gleichheit der Bilder.

Die fünf Bilder sind deshalb mit ihrem Pixel-SHA (dekodiertes RGBA) in
`scripts/verify_m4.py` (`P4_PIXEL_SHA`) festgenagelt: ein abweichendes oder
veraltetes Bild ist ein BLOCK, bis der Beleg bewusst erneuert wird.
Der Lauf bestätigt:

- Sichtleiter 0,20 / 1,00 / 4,50
- Klick auf Weltpunkt (2016, 1248), Feld 63/39 → Stätte #1; der CLI-Lauf über
  `simcore_get_site_at` liefert dieselbe Kennung
- Hash vor und nach Kamera, Auswahl und Licht:
  `bea0b0df36133d2e54a9effa9a385405722c3ee456b652c90cbce71e086dbbd2`
  Der Hash ist der Kernzustand (`simcore_hash`), nicht das Bild: PNG-Bytes
  und Frame-Phase deckt er nicht ab.
- Gelände-Digest `87f1e7fc…`, gleich dem Preview-Lauf mit Stätten
- Point-Filter für Atlas, Chunks und Renderziel; Chunk-Bake ohne Allokation je Bild
- Figuren-Frames kommen aus der Clip-Registry (`HOST_CLIPS`: idle, walk Süd/Nord,
  carry, eat, rest); die Phase liefert die Wanduhr, die Bilder sind deshalb
  nicht byte-reproduzierbar (siehe unten)

## P5 — HUD im Bildschirmraum

`host/hud.c` zeichnet nach `host_present` im Bildschirmraum. Die Welt bleibt im
480 × 270-Puffer; eine HUD-Einheit ist `layout.scale` Bildschirmpixel. Die
sichtbaren Texte stehen in `content/strings.json`, werden von
`scripts/gen_host_content.py` in `HOST_STRINGS` erzeugt und über
`host_string`/`fmt` gelesen. Die Schrift zeichnet die Raylib-Grundbuchstaben und
setzt über Ä/Ö/Ü/ä/ö/ü zwei Punkte; ß wird als `s` geführt. Die Spiel-UI zeigt
keinen Hash und keinen Tick; die M3-Schale bleibt die getrennte Dev-UI.

| Beleg | Pfad | Aussage |
|---|---|---|
| 2× | [`raylib-p5-hud-2x.png`](../09-planning/bilder/raylib-p5-hud-2x.png) | 1280×720, HUD in den Rändern, Welt 2× |
| 4× | [`raylib-p5-hud-4x.png`](../09-planning/bilder/raylib-p5-hud-4x.png) | 1920×1080, HUD in Bildschirmauflösung, Welt 4× |

Daten: [`raylib-p5-hud.json`](../09-planning/bilder/raylib-p5-hud.json). Gewählt
ist Stätte #1; der Hash ist vor und nach dem HUD-Lauf
`bea0b0df36133d2e54a9effa9a385405722c3ee456b652c90cbce71e086dbbd2`.
Das 4×-Fenster ist rahmenlos, damit die Clientfläche wirklich 1920 × 1080 ist;
mit Titelleiste wäre sie 1920 × 1071 und damit nur 3×.

## Bedienbare Weltansicht (`--world-live`)

Dieselbe Pipeline wie P4 läuft interaktiv: `host_world_view_input` zoomt mit dem
Mausrad zwischen 20 und 450 % um den Zeiger (`host_camera_zoom`), verschiebt die
Kamera mit WASD/Pfeiltasten zoomabhängig und wählt per Klick über
`simcore_get_site_at`. Das HUD zeigt Zoom und Auswahl; `view.hud` ist nur im
Live-Host gesetzt, die P4-Belegbilder bleiben ohne Overlay.

Die statische Streuung (Bäume, Büsche, Steine, Schilf) backt
`host/world_chunks.c` einmal je Chunk in die Textur; belegte Stättenfelder
liegen über `simcore_get_site_at` außerhalb. Wasser und Gras im Wind bleiben im
dynamischen Pass. Bürger stehen am Feld ihres Arbeitsplatzes
(`simcore_citizen_view_t.workplace`); ohne Arbeitsplatz am Siedlungsanker.

`host_build_world()` baut die Stätten auf den Kartenkoordinaten aus
`content/site-instances.json`; `host_build_world_m32()` behält die
Rasterkoordinaten der M3-Schale. `--map` nutzt denselben Aufbau wie `--world`,
damit P2 und P4 denselben Gelände-Digest melden.

## Grenzen

- P4 zeichnet Stätten, Figuren und gebackene Streuung; Räume aus
  `simcore_get_room` sind noch nicht im Weltbild zusammengesetzt. Arbeit,
  Bauen und Inspektor bleiben in der M3.3-Schale; das M4-Weltbild ist eine
  eigene Ansicht, keine zweite Spiel-UI. Das Hauptfenster bleibt die
  M3.3-Schale; die bedienbare Weltansicht ist `--world-live`.
- Klick auf eine Stätte setzt die Host-Auswahl und prüft die Kernkennung; eine
  Spielhandlung (Arbeiten, Bauen, Inspektor) ist damit noch nicht verbunden.
- Die Figuren stehen am Feld ihres Arbeitsplatzes aus der Kern-View; Laufwege
  liefert der Kern nicht, die genaue Position im Feld bleibt Anzeige. Sobald
  Transport oder Erreichbarkeit davon abhängen, muss die Position in den Kern.
- P5 ist ein Belegbild, keine vollständige bedienbare Spiel-UI. Die
  M3-Dev-Schale bleibt für Arbeit, Auswahl und Ereignisse zuständig.
- Kein SaveStore-Adapter, kein Android-/Browser-Build und keine
  Plattformabnahme in diesem Slice.
