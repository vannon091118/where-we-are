# Technik

Diese Datei ist die technische Beschreibung, die bewusst nicht in der
[README](../../README.md) steht. Sie beschreibt den gebauten Stand, nicht die
Vision. Für Spielidee, Gameplay und Stil ist die README zuständig.

**Stand:** 9aedced (Trockenheit als Regionszustand: `aridity` wandert jährlich, wirkt auf die Tragfähigkeit und steht als RGN4 im Save; Reparaturen A-84/A-85 im Folgecommit)

## Aufbau

| Pfad | Rolle |
|---|---|
| `simcore/` | C11-Kern und einziger Besitzer des Spielzustands: Welt, Personen, Arbeit, Rezepte, Wissen, Wege, Transport, Persistenz, Hash |
| `cpp-core/` | Build für Bibliothek, CLI, Testbinary, Benchmarks; kompiliert dieselben C-Dateien wie der Host |
| `host/` | Raylib-5.5-Präsentation für Windows: Fenster, Kamera, Zeichnung, Panels, Speichermenü |
| `preview/` | lokale Browser-Vorschau; liest Kern-Snapshots und schickt Commands, führt keine eigene Regel |
| `content/` | Quelle für Zahlen, Rezepte, Entdeckungen, Startzustand, Strings |
| `assets/` | Zeichnungen, Atlas-Kacheln, Palette, Pixelfont |
| `docs/` | Verträge, Belege, Entscheidungen, Planung; jede Datei steht im [Index](../INDEX.md) |
| `scripts/` | Generatoren, Verifier, Preflight; keine zweite Spielregel |
| `tools/` | Banner-Generator; Pillow nur für dieses Werkzeug, nicht für den Spiel-Build |

Der Kern kennt keine Fenstergröße und keine Plattform-API. Ein Tick läuft durch
die festen Phasen aus [simulation-kernel](../04-architecture/simulation-kernel.md).
Der Host liest Kern-Views und schickt Commands über `simcore_dispatch`; Auswahl,
Kamera und Layout sind reiner Anzeigezustand und stehen weder im Save noch im
Hash.

## Datenfluss

1. `content/*.json` und `content/recipes/*.json` sind die einzige Zahlenquelle.
2. `scripts/gen_host_content.py` erzeugt daraus `host/generated_content.h` und
   die Sequenzdateien. Keine Zahlen werden im Host nachgetragen.
3. Der Kern führt den Zustand; `simcore_save`/`simcore_load` schreiben und lesen
   ihn mit Hash-Roundtrip (Save-Version 16, Regionen- und Geschichtsblock RGN4).
4. Der Desktop-Host zeichnet in einen 480 × 270-Puffer und skaliert ganzzahlig.
5. `preview/server.py` ruft `cpp-core/build/simcore_cli` auf; die Seite bekommt
   Snapshots und zeigt sie an. Der Server rechnet nicht selbst.

## Patch-Workflow

Aenderungen laufen lokal als Patch: `make patch-check PATCH=<datei>` prueft
Schema, Basis, Dateihashes, Impact und Sprachvalidatoren ohne Schreibzugriff.
`make patch-check-vm` ergaenzt die native Referenz, `make patch-check-native`
baut den gepatchten Stand in einer Kopie und fuehrt C11-Build, Kerntests, Parity
und Golden aus. `make patch-apply` wendet nur bei PASS an, rollt bei Fehlern
zurueck und setzt den Run-Evidence-Stempel; es committet nicht.

Buendel, Erwartungsliste und Reihenfolge: [patch-protocol]
(../00-governance/patch-protocol.md#buendel-und-erwartungsliste).
`make gate` baut und ruft `scripts/ci_lokal.sh`; dessen erster Schritt prueft das
Buendel, danach folgen Preflight, Parity, Golden und die Suiten.

Der Suchindex liegt unter `.git/patch-search/` (`make patch-index`,
`make patch-search QUERY="..."`). `make patch-doctor` zeigt Werkzeuge, Basis und
Referenzstatus. Format und Statusmodell: [patch-protocol](../00-governance/patch-protocol.md).
`make gate` bleibt das vollstaendige lokale Gate.

## Bauen und starten

### Kern (Linux oder Windows)

```bash
make -C cpp-core all      # libsimcore, simcore_cli, Tests, Benchmarks
make -C cpp-core test     # 412 bestanden, 0 fehlgeschlagen (04.12.2026)
make -C cpp-core newworld-bench   # Lauf bis Jahr 300 und Laden, Median aus 5 Runden
```

Voraussetzung ist ein C11-Compiler; unter Windows die lokale Toolchain in den
Pfad laden:

```bash
export PATH="$PWD/tools/w64devkit/bin:$PATH"
```

### Desktop-Host (Windows, Raylib 5.5)

Der vollständige Pfad für einen frischen Checkout steht in
[Host und Engine](../07-engine/native-engine.md#build-und-pin); `CLAUDE.md`
verweist für Build und Prüfkommandos auf dieselbe Datei. Hier steht bewusst
keine zweite Kommandozeile, die auseinanderlaufen kann.

`--world-live` öffnet die bedienbare Karte (WASD/Pfeile, Mausrad-Zoom 20–450 %,
Stättenklick, HUD). Die statischen Belegmodi (`--assets`, `--map`, `--world`,
`--hud`) zeichnen mit dem festen Takt aus `host/evidence_time.h` und sind
byte-reproduzierbar.

### Neue Welt sichtbar starten

Der Einstieg in die Weltgeschichte läuft über den Kern, nicht über den Host:
`--new-world <zieljahr>` prüft die Startbedingungen (`simcore_check_start`),
startet bei Jahr 0 und läuft Jahr für Jahr über `simcore_longterm_run`, bis das
Zieljahr erreicht ist. `--new-world-frames <zieljahr>` benutzt denselben Pfad
und schreibt bei Jahr 0, 30 und am Zieljahr einen Frame samt Pixel-Hash nach
`docs/09-planning/bilder/raylib-newworld-frames.json`. Beide Modi zählen kein
Jahr im Host; die Anzeige liest `simcore_get_year`.

Die Chronik steht im Bild: `host/history_panel.c` zeichnet unten links
„CHRONIK Jahr … N Zeilen“ und die sechs jüngsten Einträge aus
`simcore_get_history`; dieselbe Funktion schreibt die Zeilen als JSON in den
Frame-Beleg. Kein zweiter Zähler, keine Attrappe — die Anzeige liest den
Kernzustand, den auch `newworld` ausgibt.

Frame-Belege (Seed 20261128, der `HOST_SEED` aus
`host/generated_content.h`, Zieljahr 300): Jahr 0 → 2211 Menschen, 32
Siedlungen, 29 Chronikzeilen, Pixel-Hash `fc4d4d94eb972a09`; Jahr 30 →
2997/39, 47 Zeilen, `a93d2ec531395924`; Jahr 300 → 2862/44, 218 Zeilen,
`ede6eb0a8334060c`. Dieselben Zahlen liefert `newworld 20261128 300` im Kern
(29/47/218 Geschichte); Seed 31 ist ein anderer Lauf (Jahr 0: 1888 Menschen, 28
Siedlungen) und traegt diese Belege nicht. Die Pixel-Hashes haben sich mit dem
Chronik-Panel geaendert; die alten Werte ohne Panel sind damit ungueltig. Die
Bilder liegen als `docs/09-planning/bilder/raylib-newworld-jahr-{0,30,300}.png`
im Baum.

Gerendert wurde ohne Bildschirm: Raylib 5.5 aus dem Quellbaum
(`RAYLIB_DIR=/tmp/raylib-5.5`), weston mit `headless-backend.so`, darin
Xwayland als X-Ersatz, GLX über Mesa-`swrast`/llvmpipe:

```bash
RAYLIB_DIR=/tmp/raylib-5.5 LIBRARY_PATH=/tmp/xroot/usr/lib/x86_64-linux-gnu \
  CPATH=/tmp/xroot/usr/include make -C host
DISPLAY=:109 LD_LIBRARY_PATH=/tmp/xroot/usr/lib/x86_64-linux-gnu \
  LIBGL_DRIVERS_PATH=/tmp/xroot/usr/lib/x86_64-linux-gnu/dri \
  LIBGL_ALWAYS_SOFTWARE=1 MESA_LOADER_DRIVER_OVERRIDE=swrast \
  ./host/build/where-we-are-host --new-world-frames 300
```

Ohne `LD_LIBRARY_PATH` scheitert GLFW mit „X11: Failed to load Xlib“; ohne
`LIBGL_DRIVERS_PATH` fehlt `swrast_dri.so` und die GLX-Kontext-Erzeugung bricht
ab. Beides steht im Lauf vom 2026-12-04 so.

`RAYLIB_DIR` zeigt auf den gebauten Raylib-Baum; ohne die Variable nimmt das
Host-Makefile `../build/vendor/raylib-5.5`. Ein Xvfb oder Xtigervnc liefert in
diesem Container kein GLX (`GLX extension not found`); nur der Weg über
Xwayland trägt die OpenGL-2.1-Anforderung des Hosts.

Zahlen zu Lauf- und Ladezeit, Save-Größe und Chronikumfang stehen in
[newworld-messung](../08-validation/newworld-messung.md).

### Browser-Vorschau (lokal, kein Build)

```bash
make -C cpp-core all
python3 preview/server.py
# http://127.0.0.1:3000
```

Die Vorschau ist mit D-75 eingefroren. Sie ist ein Werkzeug der Darstellung,
kein veröffentlichter Browser-Build und keine Plattformabnahme.

## Prüfen

Vor jeder Änderung und vor jedem Commit läuft der Preflight:

```bash
python scripts/preflight.py
```

Der Lauf kompiliert den Kern, führt die C-Tests aus, prüft JSON, Markdown-Links,
Kanon, genannte `host/`-Dateien, Arbeitsmarker und die LOC-Grenzen und schreibt
`artifacts/preflight-report.md`. `PASS` ist die Erwartung; `WARN` gilt als
Block. Details: [preflight-contract](../00-governance/preflight-contract.md).

Die belegten Verifier stehen im [Taskstatus](../09-planning/task-status.md):
`verify_m50.py`, `verify_m5.py`, `verify_roof_lod.py`,
`verify_roof_negative.py`, `verify_m6.py`, `verify_save_store.py` und seit
#86 `verify_ux.py`. Der M5-Beleg liegt in
[m5-evidence](../08-validation/m5-evidence.md), der M6-Beleg in
`docs/09-planning/bilder/m6-core.json` und `m6-live.json`.

Der UX-Playtest fährt dreizehn Reisen gegen die echten Host-Handler:

```bash
python scripts/verify_ux.py
```

Er prüft Abläufe und Zustandswechsel, aber keine echten Tastendrücke und keinen
Pixel-Vergleich. Dreizehn Reisen, 0 Fehler am 01.12.2026; die Grenze steht in
[ux-playtest](../08-validation/ux-playtest.md).

## Graph-Befund (Stand 373a1825)

Ein lokaler Graph liegt im Baum nicht: `graphify-out/` und `.agents/` fehlen.
Der zuletzt bekannte Lauf auf `373a1825` (4.846 Knoten, 10.925 Kanten, 81 %
extrahiert, 19 % inferiert) ist damit kein aktueller Befund. Die höchsten
Knotengrade trugen `simcore_world_t` (463 Kanten), `simcore_result_t` (119)
und `simcore_load()` (55); das bestätigt die Kern-/Host-Grenze, begründet sie
aber nicht neu. Vor einer Nutzung ist `graphify update .` nötig; die CLI ist
in dieser Umgebung nicht installiert. Ein Connector und ein Token sind nicht
konfiguriert.

## Banner

[Banner-Werkzeug](../../tools/README.md): `tools/make_banner.py` erzeugt
`docs/media/banner.png` aus dem Siedlungs-Screenshot und dem Projektfont.
Pillow ist die einzige Zusatzabhängigkeit (`tools/requirements-banner.txt`),
sonst braucht der Lauf nichts aus dem Spiel-Build.

## Determinismus und Speicher

Der Zustandshash läuft über ganze Zahlen (little-endian int64) und definierte
Festkommawerte, nicht über Gleitkomma. Es gibt keinen globalen Zufall und keinen
Wanduhr-Input im kanonischen Zustand. Derselbe Seed und dieselbe Command-Folge
ergeben denselben Hash.

Der Desktop-SaveStore schreibt drei Plätze über eine Temp-Datei mit
`fflush`/`fsync` und atomarem Ersatz. Ein Abbruch lässt den vorherigen Stand
unverändert; ein beschädigter Stand wird vom Kern abgewiesen.

## Ablage und Ignore-Regeln

Versioniert wird, was das Spiel, die Doku oder die Belege brauchen. Alles
andere steht in `.gitignore` mit einer Gruppe und einem Grund: Build- und
Laufzeitausgaben (`build/`, `artifacts/`, `saves/`), lokale Umgebungen und
Werkzeuge (`.venv*`, `tools/w64devkit/`), Agenten- und Provider-Ablagen
(`.agents/`, `.claude/`, `.codegraph/`, `graphify-out/`), generierte Belege
unter `docs/artifacts/` sowie Secrets (`.env`,
`scripts/lightrig_adapter.py`). `.agents_factory/.gitignore` regelt die
Laufdaten der Werkbank selbst (`runs/`, `agent_result/`, `inbox/`, `keys/`,
`runtime.lock*`); Workflow-Checkpoint (`Status.1`, `COMMIT.OK`) und
Review-State bleiben im Wurzel-Ignore. Ein getrackter Pfad, den eine Regel
verdecken würde, ist ein Fehler; `git ls-files -ci --exclude-standard` muss
leer bleiben.

## Grenzen

- Kein Release, kein Tag, keine Lizenzdatei, kein Installer.
- Kein Android- oder Browser-Build; die Vorschau läuft nur lokal über den
  Python-Server.
- M7 (Armee, Formation, Versorgung, Begegnung) ist nicht gebaut.
- Der Desktop-Host wird unter Windows gebaut; der Kern ist plattformunabhängig.
- Ein echter Desktop-Playtest mit der aktuellen Scheibe ist nicht belegt;
  der UX-Playtest ist ein Skript, keine menschliche Abnahme.

Was das für die Spielvision bedeutet, steht im
[Abgleich](../01-vision/vision-gap-analysis.md). Was zuerst kommt, steht in der
[Roadmap](roadmap.md).
