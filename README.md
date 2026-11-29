# where we are

Pre-0.1. Noch kein vollständiger Spielbuild. **Gate 0, M1, M2, M3, M3.1, M3.2, M3.3, M3.4 und M4 sind für den Desktop-Host belegt:** Ein eigener Raylib-Host baut die Welt aus `content/`, fährt Ticks über das C-ABI des C11-Kerns, rendert in 480×270 und macht Figur, Site und Raum per Klick auswählbar. Seit M3.3 werden Arbeit und Bauen über dieselben Klickflächen als echte Kern-Commands ausgelöst. Seit M3.4 zeigt der Host Bedürfnisse, Mahlzeit und Wissen aus echten Kern-Views; S4 treibt die sichtbare Sequenz. S1, S2, S3 und S4 laufen durch die Verifier. Seit M4 zeigt ein eigenes Weltbild das Kern-Gelände der 128×80-Region, Stätten auf Kartenkoordinaten, Figuren aus dem Atlas und ein HUD im Bildschirmraum. Android und Browser sind später dran und nicht gebaut.

**Sandbox:** Es gibt keinen Sieg und kein Game over durch Eroberung. Die Siedlung endet nur, wenn kein Bewohner mehr lebt; Besatzung ist ein Zustand, kein Blocker (D-73).

Die Welt beginnt nicht mit dem Spieler: fünf Leute, 42,0 Einheiten Nahrung im Lager, eine Axt aus vorhandenen Gütern und ein Pflug, der erst entsteht, wenn Wissen, Schmied, Material und Arbeit vorhanden sind.

## Architektur

- **Host:** Raylib 5.5, statisch, OpenGL 2.1, Fenster und Darstellung. `host/sim_host.c` hält Fenster und Hauptloop, `host/session.c` rendert und hasht, `host/m32.c`/`host/m32_io.c` fahren S1/S2, `host/m33.c`/`host/m33_io.c` fahren S3, `host/m34.c`/`host/m34_io.c` S4 und schreiben die Belege; `host/view.c` präsentiert 480×270, `host/ui.c` zeichnet die UI mit `host/ui_inspector.c`, `host/ui_chrome.c`, `host/ui_build.c`, `host/ui_cards.c` und `host/ui_m34.c`; `host/actions.c` führt Arbeits- und Bauklicks über den Command-Pfad, `host/selection.c` hält das Trefferflächenmodell, `host/font.c` lädt Pixel Operator 8/16, `host/ui_dump.c` schreibt Rechtecke/Textbounds/Hitboxen/Auswahl, `host/state_dump.c` die Kern-Views, `host/world.c` baut die Welt. D-71.
- **Simulationskern:** engine-unabhängig, C11 mit C-ABI, deterministische Regeln, Commands, Events, RNG, Weltzustand und Snapshots. Der Host linkt ihn direkt; es gibt keine zweite Regelquelle.
- **Defold:** bleibt als Zwischenstand liegen, ist aber nicht der aktuelle Host. D-34 und D-49 sind durch D-71 ersetzt.
- **Weltmaßstab:** Individuen und Kohorten werden hybrid verarbeitet. Beobachtung darf keine Personen erschaffen.
- **Wissen:** gemeinsamer Siedlungspool ohne persönliche Obergrenze; Wissen allein erzeugt keine Produktionsfähigkeit.
- **Persistenz:** lokale Spielstände zuerst, plattformneutral und offline nutzbar. Cloud-Sync ist optional.
- **Cloud ist nicht die Simulation:** keine Tick- oder NPC-Aufrufe zum Server.

## Desktop-Beleg: Gate 0 bis M4

![Gate-0-Fenster](docs/09-planning/bilder/gate0-window.png)

Gate 0 beweist Fenster, Grafik und Kern-Link. M1 zeigt den ersten Spielstand aus dem Kern; M2 rendert 480×270 in ein 2×-Letterbox-Fenster und ist bedienbar; M3 ergänzt die historische Auswahl-/Arbeits-Schale; M3.1 setzt die commandfreie Grund-UI auf S0; M3.2 macht die Lage interaktiv und belegt S1/S2; M3.3 aktiviert Arbeit/Bauen und belegt S3; M3.4 zeigt Bedürfnisse/Wissen und belegt S4:

![M3.2 Auswahl/Lage 1280×720](docs/09-planning/bilder/raylib-m3.2-s2-site-1280x720.png)

![M3.4 Wissen 1280×720](docs/09-planning/bilder/raylib-m3.4-s4-wissen-1280x720.png)

![M4 Weltbild 1280×720](docs/09-planning/bilder/raylib-p4-world-100.png)

- `scripts/gen_host_content.py` erzeugt aus `content/` den C-Header sowie M1-/M2-/M3-/M3.1-/S1-/S2-/S3-/S4-Sequenzen; `host/world.c` baut die Welt über `simcore_*`. `host/main.c` ist durch den Host ersetzt.
- `host/Makefile` baut gegen `cpp-core/build/libsimcore.a` und die gepinnte `libraylib.a`.
- M1 fährt 144 Ticks und schreibt `raylib-m1-start.png`, `raylib-m1-end.png` und `raylib-m1-run.json`; Host und CLI liefern Start `528ecc79…`, Ende `19fdcd86…`.
- M2 schreibt `raylib-m2-scaled.png`, `raylib-m2-interaction.png` und `raylib-m2-run.json`: 480×270-Inhalt 2× in 1280×720 (Viewport 960×540, Letterbox 160/90), Klicks `+12`, `P2`, `+12`; Hash `528ecc79…` → `7c21bb56…` → `007ad46e…`.
- M3 schreibt `raylib-m3-shell.png`, `raylib-m3-interaction.png`, `raylib-m3-events.png` und `raylib-m3-run.json`: P2 auswählen, Arbeit #4 setzen, 24× `+12` = 288 Ticks/Tag 2; ein Kernereignis (`Zuflucht`, Region 1), drei gleiche Host-/CLI-Hashes `528ecc79…` → `aa34c30e…` → `e7cf2fa4…`.
- M3.1 bleibt als archivierter S0-Beleg erhalten: 75 UI-Widgets, Kernhash `528ecc79…`, keine Commands.
- M3.2 schreibt je Sequenz `raylib-m3.2-s1-run.json`, `-s1-state.json`, drei Ansichten × drei Auflösungen (9 PNGs, 9 UI-Dumps); S1 endet Tick 144/Tag 1 mit Tagesration 4.375 und Hash `85fca85f…`, S2 endet Tick 194/Tag 1 mit einem 100-Punkte-Arbeitszyklus, Transfer 1.000 und Mahlzeit 875 sowie Hash `88af5503…`. Start-Hash der M3.2-Welt: `6df07a3a…`.
- M3.3 öffnet den M3.2-Zustand und aktiviert die Werkzeuge „Arbeit“ und „Bauen“. Person 1 wird per Klick von Baum #2 an Staude #4 gesetzt (Arbeitsplatz 2→4); der ausgewiesene Bauplatz 7,0 wird als Weg #2 gebaut (Räume 1→2, Ast 59→58). S3 endet Tick 0 mit Hash `c0f3e224…`; neun PNGs/UI-Dumps (je Ansicht 960×540, 1280×720 und 1920×1080) belegen Werkzeugfokus, Bauplatz und Raum 2; die 1280×720-Belege bleiben byte-identisch.
- M3.4 spielt S4 auf einer frischen M3.4-Welt: fünf Personen arbeiten am Busch, an Baum und Stein, die Rezepte 19/15/10/12 erzeugen Feuerstein, Spitzhacke, Holz und Erz, drei Erzgräber erarbeiten den Extraktionspool. Bei Tick 4.490/Tag 31 sind 13.028 Pool, Erkenntnis id 4 und Rezept 14 frei; neun PNGs/UI-Dumps zeigen Bedarf, Mahlzeit und Wissen in 960×540, 1280×720 und 1920×1080. Start-Hash `1a6d02ea…`, Ende `c8416f86…`; M3.1–M3.3 bleiben unverändert.
- M4 portiert Gelände, Kamera, Weltbild und HUD auf den M3.4-Stand: P1 baut den Atlas mit 125 Zeichnungen, P2 zeigt die Feldkarte 128×80 mit Anker 64/40 und Digest `87f1e7fc…`, P4 das Weltbild in 20/100/450 % samt Abendlicht und Klick auf Stätte #1, P5 das HUD in 1280×720 und 1920×1080. Die Karte ist opt-in: `simcore_generate_terrain` erzeugt sie, `simcore_enable_field_map` schaltet Footprints vor dem Anlegen der Stätten ein. M1–M3.4 behalten Version 12 und ihre Hashes; nur die M4-Welt schreibt Version 13 mit 10.264-Byte-Feldblock.
- Details: [M1-Beleg](docs/08-validation/raylib-m1-evidence.md), [M2-Beleg](docs/08-validation/raylib-m2-evidence.md), [M3-Beleg](docs/08-validation/raylib-m3-evidence.md), [M3.1-Beleg](docs/08-validation/raylib-m3.1-evidence.md), [M3.2-Beleg](docs/08-validation/raylib-m3.2-evidence.md), [M3.3-Beleg](docs/08-validation/raylib-m3.3-evidence.md), [M3.4 sichtbar](docs/08-validation/m34-visible-evidence.md), [M3.4 headless](docs/08-validation/m34-headless-evidence.md), [M4-Beleg](docs/08-validation/raylib-m4-evidence.md).
- Der Kern meldet historisch **304 bestanden, 0 fehlgeschlagen**; der M3.2-Lauf baute den Host gegen denselben Kern, wiederholte den Kern-Testlauf aber nicht.
- M3.3 ist Arbeit/Bauen: Die Werkzeugleiste setzt Person 1 an eine Arbeitssite und baut den ausgewiesenen Weg; alle Zahlen kommen aus dem Kern.
- M3.4 ist Bedürfnisse/Wissen: S4 belegt die sichtbare Fläche mit echten Commands; S5 und S6 belegen Hunger → Essen → Ruhen sowie die physische Kette Holz/Stein/Eisen bis zum Barren zusätzlich headless. Die sichtbaren Werte in S4 stammen aus dem Kern, nicht aus einem Mock. Kamera, Karte, Typauswahl für Räume und Touch folgen in M3.5 ff.

## Abhängigkeiten

- **Python >= 3.12**, ausschließlich Standardbibliothek. `python -m pip install -r requirements.txt` ist der installierbare Einstieg und zieht keine Fremdpakete nach.
- **Windows-Toolchain:** `tools/w64devkit` liegt lokal und ist nicht versioniert; vor dem Bauen `export PATH="$PWD/tools/w64devkit/bin:$PATH"`.
- **Raylib 5.5:** wird über `python scripts/fetch_raylib.py` aus dem gepinnten Tarball nach `build/vendor/` geladen und vor dem Entpacken per SHA-256 geprüft.

## Bauen und prüfen

```bash
python -m pip install -r requirements.txt
python scripts/fetch_raylib.py
make -C cpp-core all
python scripts/build_asset_atlas.py
make -C host
./host/build/where-we-are-host.exe
./host/build/where-we-are-host.exe --sequence S1
./host/build/where-we-are-host.exe --sequence S2
./host/build/where-we-are-host.exe --sequence S3
./host/build/where-we-are-host.exe --sequence S4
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

`./host/build/where-we-are-host.exe` öffnet den interaktiven M3.3-Zustand; Klick auf Figur, Site, Raum oder Bauplatz füllt den Inspektor. „Arbeit“ weist die gewählte Person einer Site zu, „Bauen“ baut den Weg am Bauplatz 7,0. `--sequence S1`/`S2` schreiben die M3.2-Belege, `--sequence S3` die neun M3.3-Belege und `--sequence S4` die neun M3.4-Belege in drei Auflösungen. Der archivierte M3.1-`--demo` wird für neue Belege nicht mehr verwendet.

Auf Windows liegt die Toolchain in `tools/w64devkit` (nicht versioniert); vor dem Bauen `export PATH="$PWD/tools/w64devkit/bin:$PATH"`. Raylib wird einmalig mit `PLATFORM=PLATFORM_DESKTOP RAYLIB_LIBTYPE=STATIC GRAPHICS=GRAPHICS_API_OPENGL_21` gebaut; der Pin steht in `scripts/raylib-pin.json`.

`scripts/preflight.ps1 -Strict` delegiert an `scripts/preflight.py`. Zweimal hintereinander auf sauberem Baum ist das Minimum. Ein Lauf mit WARN ist kein bestandener Lauf.

## Was noch nicht existiert

Es gibt noch keine vollständige Spiel-UI im Raylib-Host: keine frei bedienbare Karte in der M3.3-Schale, keinen SaveStore-Adapter, keinen Android- oder Browser-Build und keine Plattformabnahme. Kamera, Chunks und Kartenansicht existieren nur im M4-Weltbild (P4), nicht als bedienbare Spielkarte. M3.3 bietet Auswahl/Lage sowie Arbeit und einen festen Bauplatz; M3.4 zeigt Bedürfnisse und Wissen aus echten Kern-Views, beide im 480×270-Puffer und in drei Auflösungen belegt. Die Welt ist noch keine frei bedienbare Karte, eine Raumtyp-Auswahl und eine frei bedienbare Rezeptauswahl fehlen. Die Zehn-Tage-Scheibe läuft weiterhin über `preview/server.py` und den echten Kern; das ist eine Spielscheibe über dem C-Kern, kein Engine-Build. Android- und Browser-Unterstützung sind Ziele, keine gemessenen Builds.

Der nächste Schnitt ist M3.5 (Karte/Kamera) gemäß der Aufgabenmatrix; M3.4 endet bei der sichtbaren Bedürfnis-/Wissensfläche (S4) und den headless Ketten S5/S6. Kamera, Karte und Touch bleiben offen.
