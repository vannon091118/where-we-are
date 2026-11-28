# where we are

Pre-0.1. Noch kein vollständiger Spielbuild. **Gate 0 und M1–M4 sind für den Desktop-Host belegt:** Ein eigener Raylib-Host baut die Welt aus `content/`, fährt Ticks über das C-ABI des C11-Kerns, rendert in 480×270 und zeigt seit M4 das Kern-Gelände, die Content-Stätten, Figuren aus dem Atlas und ein HUD im Bildschirmraum. Android und Browser sind später dran und nicht gebaut.

**Sandbox:** Es gibt keinen Sieg und kein Game over durch Eroberung. Die Siedlung endet nur, wenn kein Bewohner mehr lebt; Besatzung ist ein Zustand, kein Blocker (D-73).

Die Welt beginnt nicht mit dem Spieler: fünf Leute, 42,0 Einheiten Nahrung im Lager, eine Axt aus vorhandenen Gütern und ein Pflug, der erst entsteht, wenn Wissen, Schmied, Material und Arbeit vorhanden sind.

## Architektur

- **Host:** Raylib 5.5, statisch, OpenGL 2.1, Fenster und Darstellung. `host/sim_host.c` hält Fenster und Hauptloop, `host/session.c` führt Eingabe/Commands, `host/demo.c` schreibt die M3-Belege; `host/view.c` präsentiert 480×270, `host/camera.c`, `host/world_view.c` und `host/world_chunks.c` zeichnen das M4-Weltbild, `host/hud.c` das Spiel-HUD im Bildschirmraum, `host/ui.c` bleibt die M3-Dev-Schale, `host/world.c` baut die Welt. D-71, D-76.
- **Simulationskern:** engine-unabhängig, C11 mit C-ABI, deterministische Regeln, Commands, Events, RNG, Weltzustand und Snapshots. Der Host linkt ihn direkt; es gibt keine zweite Regelquelle.
- **Defold:** bleibt als Zwischenstand liegen, ist aber nicht der aktuelle Host. D-34 und D-49 sind durch D-71 ersetzt.
- **Weltmaßstab:** Individuen und Kohorten werden hybrid verarbeitet. Beobachtung darf keine Personen erschaffen.
- **Wissen:** gemeinsamer Siedlungspool ohne persönliche Obergrenze; Wissen allein erzeugt keine Produktionsfähigkeit.
- **Persistenz:** lokale Spielstände zuerst, plattformneutral und offline nutzbar. Cloud-Sync ist optional.
- **Cloud ist nicht die Simulation:** keine Tick- oder NPC-Aufrufe zum Server.

## Desktop-Beleg: Gate 0 bis M4

![Gate-0-Fenster](docs/09-planning/bilder/gate0-window.png)

Gate 0 beweist Fenster, Grafik und Kern-Link. M1 zeigt den ersten Spielstand aus dem Kern; M2 rendert 480×270 in ein 2×-Letterbox-Fenster und ist bedienbar; M3 ergänzt die Dev-Schale aus Status, Auswahl, Arbeit und Ereignissen. M4 holt Gelände, Stätten, Weltbild und HUD in den Host:

![M4-Weltbild bei 100 %](docs/09-planning/bilder/raylib-p4-world-100.png)

- `scripts/gen_host_content.py` erzeugt aus `content/` den C-Header, die UI-Strings sowie M1-/M2-/M3-Sequenzen; `host/world.c` baut die Welt über `simcore_*`. `host/main.c` ist durch den Host ersetzt.
- `host/Makefile` baut gegen `cpp-core/build/libsimcore.a` und die gepinnte `libraylib.a`.
- P1: `scripts/build_asset_atlas.py` schreibt `build/assets/atlas.png`, `atlas.bin` und `manifest.json`; `host/assets.c` lädt sie einmal mit Point-Filter. Bild: `raylib-p1-assets.png`.
- P2: Der Kern erzeugt die 128×80-Feldkarte und speichert sie in Save v13; CLI und Host liefern für Seed 20261128 den Digest `f471a9e4…`. Bild: `raylib-p2-map.png`.
- P3: Neun Stätten stehen auf absoluten Content-Feldern, der Kern stempelt Footprints; die Preview liest Kern-Gelände und `x/y`. Host und CLI liefern für die M3-Sequenz `de9fce07…` → `107e3228…` → `99138aeb…`. Bild: `raylib-p3-preview.png`.
- P4: `--world` schreibt 20-%-/100-%-/450-%-PNGs, backt Chunks, sortiert nach Fußlinie, zeichnet Figuren aus Kern-Handlungen und prüft den Klick auf Feld 63/39 gegen Stätte #1. Kamera und Auswahl ändern den Hash nicht (`de9fce07…`).
- P5: `--hud` zeigt dieselbe Welt im 480×270-Puffer und das HUD danach im Bildschirmraum; 2×/4×-PNGs, Umlaute, Texte aus `content/strings.json`, kein Hash/Tick in der Spiel-UI.
- M1/M2 bleiben historische Belege vor der M4-Geländekarte; ihre dort genannten Hashes sind nicht die aktuellen M3-/M4-Hashes.
- Details: [M1-Beleg](docs/08-validation/raylib-m1-evidence.md), [M2-Beleg](docs/08-validation/raylib-m2-evidence.md), [M3-Beleg](docs/08-validation/raylib-m3-evidence.md), [M4-Beleg](docs/08-validation/raylib-m4-evidence.md).
- Der Kern meldet **308 bestanden, 0 fehlgeschlagen**.
- Die M3-Schale bleibt Dev-UI; M4 ist das Weltbild mit Kamera, Karte und HUD. Touch, SaveStore und Android/Browser folgen in eigenen Gates.

## Bauen und prüfen

```bash
python scripts/fetch_raylib.py
python scripts/build_asset_atlas.py
make -C cpp-core all
make -C host
./host/build/where-we-are-host.exe --demo
./host/build/where-we-are-host.exe --world
./host/build/where-we-are-host.exe --hud
python scripts/verify_m3.py
python scripts/verify_m4.py
```

`./host/build/where-we-are-host.exe` öffnet den interaktiven M3-Lauf (Maus: `+1 Tick`/`+12 Ticks`, Bürger, Stätte und `OHNE ARBEIT`; Tastatur: `LEER`, `RECHTS`, `1`–`5`). `--assets`, `--map`, `--world` und `--hud` schreiben die jeweiligen Belege und beenden sich.

Auf Windows liegt die Toolchain in `tools/w64devkit` (nicht versioniert); vor dem Bauen `export PATH="$PWD/tools/w64devkit/bin:$PATH"`. Raylib wird einmalig mit `PLATFORM=PLATFORM_DESKTOP RAYLIB_LIBTYPE=STATIC GRAPHICS=GRAPHICS_API_OPENGL_21` gebaut; der Pin steht in `scripts/raylib-pin.json`.

`scripts/preflight.ps1 -Strict` delegiert an `scripts/preflight.py`. Zweimal hintereinander auf sauberem Baum ist das Minimum. Ein Lauf mit WARN ist kein bestandener Lauf.

## Was noch nicht existiert

Es gibt noch keinen vollständigen Spielbuild: keinen SaveStore-Adapter, keinen Android- oder Browser-Build und keine Plattformabnahme. M4 liefert Kamera, Kern-Karte, Chunk-Bake, Stätten, Figuren und ein HUD bei 2×/4×; die M3-Schale bleibt als Dev-UI daneben. Die Zehn-Tage-Scheibe läuft weiterhin über `preview/server.py` und den echten Kern; die Preview ist nach D-75 eingefroren und dient als Referenz, nicht als zweiter Client. Android- und Browser-Unterstützung sind Ziele, keine gemessenen Builds.

Der nächste Schritt ist die Spielbarkeit der M4-Karte (Arbeit/Bauen im Weltbild, Auswahl über Weltklick) sowie SaveStore und Touch in eigenen Gates.
