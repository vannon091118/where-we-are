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
./host/build/where-we-are-host.exe --demo
./host/build/where-we-are-host.exe --world
./host/build/where-we-are-host.exe --hud
python scripts/verify_m3.py
python scripts/verify_m4.py
```

Der Kern meldet **308 bestanden, 0 fehlgeschlagen**. `verify_m3.py` und
`verify_m4.py` enden mit PASS; der Preflight wird zweimal auf dem sauberen Baum
ausgeführt.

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

- Basiskarte ohne Stätten: `f471a9e4b199e8c4af00066507668e492f2058d50d55d4e9f6f1983490d6289f`
- Karte mit gestempelten Stätten: `87f1e7fca9cd5a6ca70d9ec1034dc6482f5e442d2573b20b054b36d40f2c5981`
- P2-Karte bei 20 %: [`raylib-p2-map.png`](../09-planning/bilder/raylib-p2-map.png),
  Daten: [`raylib-p2-map.json`](../09-planning/bilder/raylib-p2-map.json)
- Save-Größe: 11.686 Byte, Version 13

Der Unterschied zwischen Basis- und Stättendigest ist beabsichtigt: Der
Stempel macht Footprints begehbar und ist eine Kernregel.

## P3 — Stättenposition und Preview-Übergabe

`content/site-instances.json` trägt den Anker 64/40 und neun absolute Felder.
Der Kern prüft Footprints und Überlappung, stempelt den Hof und verbindet ihn
mit dem Wasser. `preview/lib/state.js` führt kein `LAYOUT` mehr;
`preview/lib/terrain.js` liest `state.terrain.cells` und `site.x/y`.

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

Die M3-Sequenz liefert in Host und CLI dieselben drei Hashes:

- Start `de9fce0769bca8c01ccf04db59826dbe2a6d3432a56f28e8329c4d70d9ffc57c`
- Mitte `107e32289a684622bdba2235fbdd047935e82041ba945feb2a168e2ef6125206`
- Ende `99138aeb26d5190103e5fb00c2ba154e6d93a78381737ddd6cf727f830707232`

`verify_m3.py` bestätigt die 288 Ticks, P2/#4, das Kernereignis und die drei
1280×720-PNGs. Die Preview zeigt dieselben Positionen; das Bild
[`raylib-p3-preview.png`](../09-planning/bilder/raylib-p3-preview.png) stammt aus
dem laufenden Preview-Server über dem echten CLI. Der Preview-Digest ist
`87f1e7fc…`, weil sie den Kernzustand mit gestempelten Stätten liest.

## P4 — Weltbild

`host/camera.c` hält Mittelpunkt und Zoom in Weltpunkten; `host/world_view.c`
sammelt Entitäten, `host/world_chunks.c` backt 16 × 16-Feld-Chunks (512 × 512 Weltpunkte, 256 × 256 Texel), zeichnet
sichtbare Chunks, sammelt Stätten, Figuren und Streuung und sortiert nach
Fußlinie. Figurenframes kommen aus `simcore_citizen_view_t.action`; Stättenorte
kommen aus `simcore_get_site_info`, nicht aus dem Host. Schatten sind dieselbe
Zeichnung, getönt. Der Klickpfad fragt `simcore_get_site_at` und wählt die
Kernstätte; die Auswahl bleibt Anzeigezustand.

| Beleg | Pfad | Aussage |
|---|---|---|
| 20 % | [`raylib-p4-world-20.png`](../09-planning/bilder/raylib-p4-world-20.png) | ganze Region mit Rand |
| 100 % | [`raylib-p4-world-100.png`](../09-planning/bilder/raylib-p4-world-100.png) | Siedlung, Wege, Wasser, Figuren |
| 450 % | [`raylib-p4-world-450.png`](../09-planning/bilder/raylib-p4-world-450.png) | Zelthof und Figuren ohne Weichzeichnen |
| Auswahl | [`raylib-p4-select.png`](../09-planning/bilder/raylib-p4-select.png) | Klick auf Feld 63/39 markiert Stätte #1 |
| Abend | [`raylib-p4-dusk.png`](../09-planning/bilder/raylib-p4-dusk.png) | Lichtlage als Anzeigezustand |

Daten: [`raylib-p4-world.json`](../09-planning/bilder/raylib-p4-world.json).
Der Lauf bestätigt:

- Sichtleiter 0,20 / 1,00 / 4,50
- Klick auf Weltpunkt (2016, 1248), Feld 63/39 → Stätte #1; der CLI-Lauf über
  `simcore_get_site_at` liefert dieselbe Kennung
- Hash vor und nach Kamera, Auswahl und Licht:
  `de9fce0769bca8c01ccf04db59826dbe2a6d3432a56f28e8329c4d70d9ffc57c`
- Gelände-Digest `87f1e7fc…`, gleich dem Preview-Lauf mit Stätten
- Point-Filter für Atlas, Chunks und Renderziel; Chunk-Bake ohne Allokation je Bild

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
`de9fce0769bca8c01ccf04db59826dbe2a6d3432a56f28e8329c4d70d9ffc57c`.
Das 4×-Fenster ist rahmenlos, damit die Clientfläche wirklich 1920 × 1080 ist;
mit Titelleiste wäre sie 1920 × 1071 und damit nur 3×.

## Grenzen

- P4 zeichnet Stätten, Figuren und dekorative Streuung; Räume aus
  `simcore_get_room` sind noch nicht im Weltbild zusammengesetzt.
- Klick auf eine Stätte setzt die Host-Auswahl und prüft die Kernkennung; eine
  Spielhandlung (Arbeiten, Bauen, Inspektor) ist damit noch nicht verbunden.
- Die Figurenpositionen sind Anzeigezustand; der Kern liefert Handlung und
  Frame, keine Laufwege. Sobald Transport oder Erreichbarkeit davon abhängen,
  muss die Position in den Kern.
- P5 ist ein Belegbild, keine vollständige bedienbare Spiel-UI. Die
  M3-Dev-Schale bleibt für Arbeit, Auswahl und Ereignisse zuständig.
- Kein SaveStore-Adapter, kein Android-/Browser-Build und keine
  Plattformabnahme in diesem Slice.
