# M4-Beleg: Gelände, Stätten, Weltbild und HUD

Stand 03.12.2026. Der Beleg kommt aus dem echten Raylib-Host und aus
`simcore_cli`, nicht aus einer Vorschau oder einem Mock. Grundlage sind D-72,
D-74, D-75, D-76 und D-81 sowie der [Darstellungsvertrag](../07-engine/presentation-contract.md),
der [Assetvertrag](../07-engine/asset-contract.md) und
[Gelände und Stättenposition](../03-world/terrain-and-placement.md).

Alle Kernwerte, Digests und Pixel-SHAs sind am 03.12.2026 nach der
T2-Umstellung neu erzeugt (x-periodisches Feld, Feldversion 2,
Ovalprojektion). Sie ersetzen die Bindung vom 29.11.; Bilder und Zahlen aus
beiden Ständen zu mischen wäre ein Beleg auf halb umgestellter Geometrie.

## Prüflauf

```bash
export PATH="$PWD/tools/w64devkit/bin:$PATH"
python scripts/build_gelaende_atlas.py
python scripts/build_asset_atlas.py
python scripts/gen_host_content.py
make -C cpp-core test
make -C host
./host/build/where-we-are-host.exe --assets
./host/build/where-we-are-host.exe --map
./host/build/where-we-are-host.exe --world
./host/build/where-we-are-host.exe --hud
python scripts/verify_sequence.py --repeat
python scripts/verify_m33.py
python scripts/verify_m34_visible.py
python scripts/verify_m34.py --repeat
python scripts/verify_m4.py
```

S3/S4 haben seit der Repo-Hygiene keinen Runner mehr; ihre Verifier prüfen die
committeten Artefakte, und `--repeat` meldet die fehlende Reproduktion
deshalb ausdrücklich als BLOCK statt sie vorzutäuschen.

Der Kern meldete im M4-Stand **335 bestanden, 0 fehlgeschlagen**; der aktuelle Lauf ist grün (Zahl und Stand: [task-status](../09-planning/task-status.md)). `verify_sequence.py`, `verify_m33.py`,
`verify_m34_visible.py`, `verify_m34.py` und `verify_m4.py` enden mit PASS; der
Preflight wird vor und nach der Änderung auf dem sauberen Baum ausgeführt.

## P1 — Atlas und C-Loader

`scripts/build_asset_atlas.py` liest 226 Zeichnungen (124 Katalogzeichnungen,
sechs Clip-Zeichnungen und 96 Figuren-Assets: sechs Aktionen in vier
Richtungen, je vier Outfits), prüft Anker, Frames, Dauer und Palette und
schreibt:

- `build/assets/atlas.png` (512 × 687, Point-Filter beim Laden)
- `build/assets/atlas.bin` (fester Index, 160 Byte je Datensatz)
- `build/assets/manifest.json` (lesbare Prüfausgabe)

`host/assets.c` lädt den Index und die Textur einmal; `host_asset_frame` wählt
den Frame aus den Dauern. Es gibt kein JSON-Parsing zur Laufzeit und keine
Allokation je Bild. Der P1-Lauf zeichnet Baum, Menschenlauf, Raumkachel, Zelt,
Feuerstelle und Feld bei 2× und schreibt
[`raylib-p1-assets.png`](../09-planning/bilder/raylib-p1-assets.png) sowie
[`raylib-p1-assets.json`](../09-planning/bilder/raylib-p1-assets.json). Der
zweite Durchlauf schreibt den Animationsvergleich
[`raylib-visual-foundation-anim.png`](../09-planning/bilder/raylib-visual-foundation-anim.png)
mit einer zweiten festen Phase (1,03 s). Beide Bilder entstehen mit dem festen
Beleg-Takt und hängen am Pixel-SHA (siehe unten).

## P2 — Gelände im Kern

`simcore/src/world_terrain.c` erzeugt 128 × 80 Felder mit Feldversion 2 aus
Festkomma-Rauschen, Fluss, Teich, Ufern, Klippen, Glättung, Streuung und
Anker-Constraints; `world_terrain_placement.c` prüft Footprints und stanzt sie,
`world_terrain.c` prüft die Baubarkeit, `world_terrain_views.c` liefert die
Lese-APIs. Seit T2 (D-81) ist das Feld in x periodisch: rechts der letzten
Spalte liegt Spalte 0, das Rauschen läuft über die Kante um, und wer über den
Rand sampelt, bekommt die Gegenseite samt Höhe und Material. In y gibt es
keinen Umlauf; über den Pol hinaus klemmt der Sampler auf die Randzeile, dort
liegen die Eis- und Schneegürtel. Die Karte ist `uint8`-Weltzustand, steht im
Save v13 (10.264-Byte-Feldblock) und im Hash. Die View heißt
`simcore_get_field_terrain`; der Digest ist SHA-256 über die Felder.

- Karte mit gestempelten Stätten: `eebc8aa3fcb757abcaa8266a2d14581b393a442b867ac8ee892b686b330a760b`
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
`5fe004eeddaf8afe035058135c977d74bd67a61c9b70d3a1961d3f37cb9cc421`; Kamera,
Zoom, Auswahl und Licht ändern ihn nicht. Die M3-Sequenzen behalten ihre
eigenen Hashes: S1 `b399511c…`, S2 `aaaac9dc…` (am 29.11. neu erzeugt),
S3 `c0f3e224…`, S4 `1a6d02ea…` → `c8416f86…` (historisch, Runner entfernt). `simcore_get_site_at` liefert zu einem Feld die
Stätte; der Klick in P4 nutzt ihn statt einer geratenen Zeichnung.

## P4 — Weltbild

`host/camera.c` hält Mittelpunkt und Zoom in Weltpunkten; `host/world_view.c`
sammelt Entitäten, `host/world_chunks.c` backt Felder und statische Streuung in
16 × 16-Feld-Chunks (512 × 512 Weltpunkte, 256 × 256 Texel), zeichnet sichtbare
Chunks, sammelt Stätten und Figuren und sortiert nach Fußlinie. Wasser und Gras
im Wind bleiben im dynamischen Pass. Figurenframes kommen aus
`simcore_citizen_view_t.action`, Figuren folgen seit M6 der
`simcore_get_agent`-Position; Stättenorte kommen aus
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

Die Bilder entstehen mit dem festen Beleg-Takt (`HOST_EVIDENCE_SECONDS` aus
`host/evidence_time.h`, nicht `GetTime()`): zwei Läufe erzeugen byte-gleiche
PNGs. `--world-live` behält bewusst die Wanduhr, ist also nicht
byte-reproduzierbar und schreibt keine Belege; der Live-Modus wird nicht
"fixiert".

Die sechs Bilder (fünf Ansichten plus Naht) hängen mit ihrem Pixel-SHA (dekodiertes RGBA) in
`scripts/verify_m4.py` (`PIXEL_SHA`): ein abweichendes oder veraltetes Bild ist
ein BLOCK, bis der Beleg bewusst erneuert wird. Der Lauf bestätigt:

- Sichtleiter 0,20 / 1,00 / 4,50
- Klick auf Weltpunkt (2016, 1248), Feld 63/39 → Stätte #1; der CLI-Lauf über
  `simcore_get_site_at` liefert dieselbe Kennung
- Hash vor und nach Kamera, Auswahl und Licht:
  `5fe004eeddaf8afe035058135c977d74bd67a61c9b70d3a1961d3f37cb9cc421`
  Der Hash ist der Kernzustand (`simcore_hash`), nicht das Bild: PNG-Bytes
  und Frame-Phase deckt er nicht ab.
- Gelände-Digest `eebc8aa3…`, gleich dem Preview-Lauf mit Stätten
- Point-Filter für Atlas, Chunks und Renderziel; Chunk-Bake ohne Allokation je Bild
- Figuren-Frames kommen aus der Clip-Registry (`HOST_CLIPS`: idle, walk Süd/Nord,
  carry, eat, rest); die Phase liefert der feste Beleg-Takt, die Bilder sind
  deshalb byte-reproduzierbar (siehe unten)

### Oval und Naht (T2)

Die Karte wird nicht als Rechteck gezeichnet: `host/world_projection.c` legt je
Feldzeile einen Streifen an, dessen Breite mit `sqrt(1-lat²)` um die Mitte
gestaucht wird. Am Äquator bleibt sie voll, zu den Polen läuft sie auf einen
Punkt zu (`host_map_squeeze` aus `host/field_geometry.c`). Die Kamera rechnet in
Weltkoordinaten und wickelt x um (`host_field_wrap_delta`, `host_field_wrap_x`),
ein Zug über den rechten Rand kommt links wieder herein; in y klemmt
`host_field_clamp_y` am Pol. Unter 45 % Zoom zeichnet der Host Kopien links und
rechts, damit das Oval nicht an der Naht abbricht; die 20-%-Übersicht zeigt den
Planeten genau einmal und bleibt lesbar.

Der Beleg [`raylib-t2-seam.png`](../09-planning/bilder/raylib-t2-seam.png) ist
die Kamera genau auf der Naht (Feldspalte 127 neben 0): beide Schnittkanten
zeigen dieselbe Höhe und dasselbe Material, kein Sprung. `--field-check` prüft
das ohne Fenster: Sampler-Kontinuität über die Kante, Kamera-Umlauf (eine volle
Breite bewegt nichts, ein Feld darüber landet auf der Gegenseite), Klemmung an
Nord- und Südpol und die Projektion (beide Schnittkanten fallen auf denselben
Punkt, der Äquator wird nicht gestaucht). Die Kernsicht dazu ist
`cpp-core/tests/test_field.c`.

## Sichtprüfung nach der Clip-Umstellung

Am 29.11.2026 am echten Host-Bild geprüft, nicht am Asset-Katalog. Grundlage
sind `raylib-p4-world-450.png` (Figur am Zelthof), die Figurenausschnitte aus
`raylib-p4-world-100.png` (Baum und Zelt) und der HUD-Ausschnitt aus
`raylib-p5-hud-4x.png`; vergrößert wurde 6× bis 12× nearest-neighbor, ohne
Glättung.

- **Bürger rendern korrekt:** Bürger 1 hat einen Arbeitsplatz (Baumstätte) und
  steht dort mit `human-worker-carry`, dunklem Sack und versetztem Schatten.
  Die übrigen vier haben keinen Arbeitsplatz, stehen am Siedlungsanker und
  überlagern sich dort zu einer Figur; ihre Kern-Aktion ist `WORK` (Default),
  deshalb zeichnet auch sie der Carry-Clip. Beide Figuren zeigen den Frame,
  den die Kern-Aktion vorgibt; kein leerer oder falscher Frame, keine
  verschobene Fußlinie. Die Anker-Überlagerung ist bestehende Darstellung und
  gegenüber dem Beleg vor der Clip-Umstellung unverändert.
- **Figurenframes: ein belegter Clip-Frame-Wechsel.** Gegenüber dem Beleg vor
  der Clip-Umstellung (Commit `3c60ee0`, damals noch Wanduhr) unterscheidet
  sich im 450-%-Bild nur ein 8×8-Bildschirmpixel-Block an der Anker-Figur
  (64 Pixel) am Zeichnungspixel (10,15) der 16×24-Figur, kein 2×2-Raster.
  Neu steht dort Grün `#3e4c3a` (Carry-Frame 0), alt Braun `#4a3428`
  (Frame 1). Die übrigen 29 Pixel, in denen sich die Frames unterscheiden,
  sind in beiden Bildern gleich, weil die drei darunterliegenden Anker-Bürger
  die Transparenzlücken mit dem jeweils anderen Frame füllen; nur an (10,15)
  sind beide Frames deckend und verschiedenfarbig.
- **Der Weltpfad wählt über den Clip, nicht über die Wanduhr.** `--world`
  zeichnet mit `HOST_EVIDENCE_SECONDS` 0,55 s (`host/world_demo.c`, `capture`;
  `host/evidence_time.h`); `add_citizens` holt den Frame mit
  `host_clip_frame(clip, elapsed + (float)i * 0.23f)` (`host/world_view.c`);
  `host_clip_frame` akkumuliert die Clip-Dauern (`host/assets.c`). Eine
  Instrumentierung genau dieser Zeile im Lauf `--world` misst:

  | i | Phase (s) | Clip-Frame |
  |---|-----------|------------|
  | 0 (Baumstätte) | 0,550 | 0 |
  | 1 | 0,780 | 1 |
  | 2 | 1,010 | 0 |
  | 3 | 1,240 | 1 |
  | 4 | 1,470 | 0 |

  Die Zeichenreihenfolge am Anker ist 0,1,1,0 — die oberste Figur ist Frame 0
  und liefert das grüne Pixel. Der alte Beleg entstand mit `GetTime()`
  (`e11b93d`, `host/world_demo.c`) und zeigt an derselben Stelle Frame 1; der
  Unterschied ist der Zeitpunkt, nicht der Clip. Asset- und Clip-Pfad lesen
  dieselben 2×220 ms und dieselben Frame-Indizes [0,1]. `--world-live` behält
  `GetTime()` bewusst.
- **Belege neu aufgenommen (03.12.2026):** Mit den 96 Figuren-Assets aus dem
  Visual-Paket zeichnen P4 und P5 sichtbar anders; die Bilder wurden mit dem
  festen Beleg-Takt neu erzeugt, zwei Läufe waren byte-gleich, und die neuen
  Pixel-SHAs stehen unten und in `scripts/verify_m4.py`. Die vier M4-Run-JSONs
  schreiben binär (`"wb"`), damit Windows und Linux dieselben Bytes erzeugen
  und ein Beleglauf den Arbeitsbaum nicht über CRLF verändert.

## Reproduzierbarkeit und Pixel-Hashes

Alle statischen Belegmodi zeichnen mit dem festen Takt aus
`host/evidence_time.h` (`HOST_EVIDENCE_SECONDS` 0,55 s; der
Animationsvergleich in `--assets` nutzt zusätzlich 1,03 s). Zwei
direkt aufeinanderfolgende Läufe von `--assets`, `--map`, `--world`, `--hud`
und `--sequence S1/S2` erzeugen byte-identische PNGs und Run-JSONs (34 Dateien
verglichen). Der Takt ist reine Anzeige und geht weder in den Kern noch in den
Hash ein; der Kernzustand bleibt `5fe004ee…`.

`scripts/verify_m4.py` bindet jedes Belegbild dieser Suite über den SHA-256 des
dekodierten RGBA (`PIXEL_SHA`) und prüft die Taktwerte in den Run-JSONs gegen
den Header. Fail-closed: ein anderes Bild oder ein anderer Takt ist BLOCK; ein
Bild mit weniger als drei Farben gilt als leer und blockiert ebenfalls.

| Beleg | Datei | Maße | Pixel-SHA-256 |
|---|---|---|---|
| P1 Atlas | `raylib-p1-assets.png` | 960×540 | `ebe6fcc4…` |
| P1 Animation | `raylib-visual-foundation-anim.png` | 960×540 | `09678f3d…` |
| P2 Karte | `raylib-p2-map.png` | 960×540 | `3fbb3bc8…` |
| P4 20 % | `raylib-p4-world-20.png` | 1280×720 | `14628233…` |
| P4 100 % | `raylib-p4-world-100.png` | 1280×720 | `882cef83…` |
| P4 450 % | `raylib-p4-world-450.png` | 1280×720 | `eb481219…` |
| P4 Auswahl | `raylib-p4-select.png` | 1280×720 | `338fb3f5…` |
| P4 Abend | `raylib-p4-dusk.png` | 1280×720 | `dcb6d49e…` |
| T2 Naht | `raylib-t2-seam.png` | 1280×720 | `9942e2be…` |
| P5 HUD 2× | `raylib-p5-hud-2x.png` | 1280×720 | `eb295dc6…` |
| P5 HUD 4× | `raylib-p5-hud-4x.png` | 1920×1080 | `2cf8ec63…` |

`verify_m4.py` prüft zusätzlich, dass jedes in P1, P2 und P5 genannte Belegbild
einen Eintrag in `PIXEL_SHA` hat. Die Mutationsmatrix in
`scripts/verify_mutation.py` verfälscht je einen Goldwert aus P1, P2, P4 und P5;
jeder Fall muss rot werden und nach Wiederherstellung wieder grün.

Erneuerung ist ein bewusster, eigener Schritt: Belege mit dem festen Takt neu
erzeugen, zwei Läufe byte-gleich prüfen, dann die neuen Werte in `PIXEL_SHA`
eintragen und den Beleg im selben Commit nachziehen. Ein Hash wird nie
abgeschwächt und die Prüfung nie übersprungen; die S1/S2-Run-JSONs tragen ihr
`pixelSha` nach demselben Muster und werden von `verify_sequence.py` geprüft.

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

Daten: [`raylib-p5-hud.json`](../09-planning/bilder/raylib-p5-hud.json). Beide
Bilder entstehen mit dem festen Beleg-Takt 0,55 s und hängen am Pixel-SHA.
Gewählt ist Stätte #1; der Hash ist vor und nach dem HUD-Lauf
`5fe004eeddaf8afe035058135c977d74bd67a61c9b70d3a1961d3f37cb9cc421`.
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
dynamischen Pass. Bürger folgen seit M6 der `simcore_get_agent`-Position; die M4-Bilder
bleiben der archivierte Stand.

`host_build_world()` baut die Stätten auf den Kartenkoordinaten aus
`content/site-instances.json`; `host_build_world_m32()` behält die
Rasterkoordinaten der M3-Schale. `--map` nutzt denselben Aufbau wie `--world`,
damit P2 und P4 denselben Gelände-Digest melden.

## Grenzen

> Dieser Abschnitt beschreibt den datierten M4-Stand. M5.1–M5.5 schließen
> Arbeit, freie Platzierung, Räume, Panels und die Dachordnung im Live-Host an;
> M5.3 ist im M5-Verifier und zusätzlich als eigene Roof-LOD-Abnahme PASS; M6 ergänzt Wege/Agenten/Transport/LOD.
> Der aktuelle Stand und die offenen Punkte stehen im [M5-Beleg](m5-evidence.md)
> und [Taskstatus](../09-planning/task-status.md).

- P4 zeichnet Stätten, Figuren und gebackene Streuung; Räume aus
  `simcore_get_room` sind noch nicht im M4-Weltbild zusammengesetzt. Arbeit,
  Bauen und Inspektor bleiben in der M3.3-Schale; das M4-Weltbild ist eine
  eigene Ansicht, keine zweite Spiel-UI. Das Hauptfenster bleibt die
  M3.3-Schale; die bedienbare Weltansicht ist `--world-live`.
- Klick auf eine Stätte setzt die Host-Auswahl und prüft die Kernkennung; eine
  Spielhandlung (Arbeiten, Bauen, Inspektor) ist damit noch nicht verbunden.
- Die Figuren folgen seit M6 der `simcore_get_agent`-Position; der Kern
  liefert Route und Position, der Host interpoliert nur die Anzeige. Die
  M4-P4-Bilder bleiben der datierte Stand.
- P5 ist ein Belegbild, keine vollständige bedienbare Spiel-UI. Die
  M3-Dev-Schale bleibt für Arbeit, Auswahl und Ereignisse zuständig.
- Kein SaveStore-Adapter in diesem M4-Slice, kein Android-/Browser-Build und
  keine Plattformabnahme. Der Desktop-SaveStore ist separat in Phase 6 belegt.
