# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Arbeitsregeln (verbindlich)

Die Rangordnung steht ausschließlich in `AGENTS.md` (Abschnitt
„Pflichtdokumente“); diese Datei wiederholt sie nicht. Bei Konflikt gilt die
Tabelle dort.

Dokumentation, Kommentare und Berichte sind auf Deutsch. Code-Bezeichner dürfen Englisch sein; APIs werden nicht künstlich übersetzt. Zahlen, Rezepte, Pools und Takt stehen in `content/` — widerspricht ein Satz dort den JSON-Dateien, ist der Satz falsch.

## Entwicklungsumgebung & Befehle

Die kanonische Build- und Testkette (Linux-Pakete, Windows-Toolchain, Raylib-Pin,
Content/Atlas, Kern, Host, Startnamen und Prüfkommandos) steht ausschließlich in
[docs/07-engine/native-engine.md](docs/07-engine/native-engine.md#build-und-pin).
Keine zweite Kopie hier.

**Preflight** — läuft vor jeder Änderung und wird vom `pre-commit`-Hook erzwungen:

```bash
python3 scripts/preflight.py
```

`scripts/preflight.ps1` ist nur ein optionaler Windows-Wrapper um dasselbe
Skript, keine Vorschrift. Der Hook wirkt nur mit
`core.hooksPath=.agents_factory/hooks` (`node .agents_factory/ci/run.mjs --init`);
Preflight blockt, wenn der Wert fehlt. `commit-msg` prüft zusätzlich Autor,
Committer und Changelog gegen die Identität aus `AGENTS.md`.

Der Lauf kompiliert den Kern, führt die C-Tests aus, prüft
JSON/Markdown-Links/Kanon, genannte `host/`-Dateien, Arbeitsmarker, die Hotzone
(Code- und Kommentarzeilen je Kategorie gegen berechnete harte Grenzen und
Hotzones; harte Obergrenze 500 nichtleere Zeilen) und schreibt
`artifacts/preflight-report.md`. Dazu kommen die Pflichtstufen Hooks/Identität,
Werkbank (JSON und `node --check`), Stil, Pipeline (`Last run`), Belege,
Owner und Doc-IDs im Diff. Ergebnis muss `PASS` sein — `WARN` gilt als BLOCK,
nie mit WARN committen, mergen oder pushen. Das Skript committet nicht selbst.
Die versionierte Gesamtkette ist `make gate`.

## Architektur im Überblick

Vier Trennungen, die alles durchziehen:

1. **Simulation kennt keine Fenstergröße und keine Plattform-API.** Der C11-Kern (`simcore/`, gebaut via `cpp-core/`) ist engine-unabhängig mit einem stabilen C-ABI (`simcore/include/simcore.h`). Fenster, Eingabe, UI und Darstellung gehören dem Host (`host/`, Raylib 5.5, OpenGL 2.1), nicht dem Kern.
2. **Jeder Zustand hat einen Owner.** Inhaber der Wahrheit sind in `docs/04-architecture/system-inventory.md` festgelegt (Kernel, World, Population, Labor, Logistics, Production, Economy, Knowledge, Society, Law, Relations, Security, Persistence, Presentation, Input). Andere lesen Snapshots, stellen Queries und schicken Commands — sie schreiben keinen fremden Zustand.
3. **Commands bitten, Events berichten, Queries lesen.** Der Host schickt Commands über `simcore_dispatch` (z. B. `SIMCORE_CMD_SELECT`, `SIMCORE_CMD_ASSIGN_WORKPLACE`, `SIMCORE_CMD_ASSIGN_RECIPE`, `SIMCORE_CMD_CLAIM_REGION`, `SIMCORE_CMD_FIRE`). Ein Tick läuft durch die festen Phasen aus `docs/04-architecture/simulation-kernel.md`.
4. **Darstellung führt keine Regeln ein.** Sie rastert Zeichnungen und zeigt Strings aus Read-Views. Auswahl, Kamera und Layout sind reiner Anzeigezustand und stehen weder im Save noch im Hash.

**Determinismus:** SHA-256-Zustandshash über ganze Zahlen (little-endian int64), Festkomma (`simcore_fixed_t`, 1e6 je Kachel) statt Gleitkomma im kanonischen Zustand, kein globaler Zufall (per-Stream `nextU64` aus SHA-256). Derselbe Seed und dieselbe Command-Folge ergeben auf zwei Maschinen denselben Hash.

**Dateigrenze (Hotzone):** `hard_cap` in `config/loc-limits.json` ist die einzige harte Obergrenze: 500 nichtleere Zeilen pro Datei, unabhängig von der Kategorie. Darunter misst die LOC-Baseline Code- und Kommentarzeilen je Kategorie (Kern, Host, Tests, Skripte, Fassade, Zustandsmaschine, Doku). Die Grenzen stehen berechnet in `config/loc-limits.json`: `hart` ist der gemessene Maximalwert, bei Kategorien mit `cap` der kleinere Wert aus Messung und Cap; `hot` ist `ceil(min + (max - min) * Ratio)` je Metrik; Kommentare rechnen analog mit `comment_cap`. `enforce_limits` ist `true`; über `hart` blockiert, in der Hotzone darf eine Datei gegenüber ihrer eingefrorenen Baseline in `config/loc-limits.json` nicht wachsen, neue Dateien dürfen nicht in der Hotzone starten, Schrumpfen ist nur strikt unter dem eingefrorenen Wert erlaubt (Gleichstand zählt nicht), auch über einer Ausnahme-Grenze und ohne Git. Eine ungültige Grenzdatei blockiert einmal; die Dateivergleiche entfallen. `python scripts/loc_limits.py` kalibriert bewusst neu; `python scripts/loc_baseline.py` schreibt `artifacts/loc-baseline.md`. Über `hard_cap` blockiert auch Schrumpfen; `config/preflight.json` trägt keine globale Obergrenze mehr.

**Inhaltsdateien:** `content/*.json` und `content/recipes/*.json` sind die Quelle; sie werden durch `scripts/gen_host_content.py` in den C-Header `host/generated_content.h` übersetzt. Sätze in Dokumentation, die den JSON-Dateien widersprechen, sind falsch.

**Belege:** M1–M4, M5.0–M5.5 und M6 sind für den Desktop-Host belegt; M5.3 ist Teil des M5-Verifiers und zusätzlich in der Roof-LOD-Abnahme PASS. `--world-live` öffnet die native Weltansicht mit Echtzeit-Animation und bleibt an der Wanduhr. Die statischen Belege (`--assets`, `--map`, `--world`, `--hud`) zeichnen mit dem festen Takt aus `host/evidence_time.h` und sind byte-reproduzierbar; `scripts/verify_m4.py` bindet alle zehn Belegbilder per Pixel-SHA und prüft den Takt gegen den Header. `scripts/verify_m5.py` prüft Arbeit, Platzierung, Räume, Panels, die M5.3-Dachokklusion und die M5-Bildmatrix in 480×270, 960×540 und 1920×1080. `scripts/verify_roof_lod.py` prüft die Dachokklusion und die aktuellen M6-LOD-Stufen 20/45/100/450; `scripts/verify_m6.py` prüft Route, 20 Agenten, Wear, Transport, LOD und Save-Parität; `scripts/verify_save_store.py` prüft den Desktop-SaveStore mit drei Slots, atomarem Ersatz, Korruptions-/Abbruchtest und dem Menübild. Belege: [M5-Beleg](docs/08-validation/m5-evidence.md), [M6-Kern](docs/09-planning/bilder/m6-core.json), [M6-Live](docs/09-planning/bilder/m6-live.json), [SaveStore](docs/09-planning/bilder/save-store-check.json). Offen sind Android-/Browser-Save, Lizenz/Release und M7. Die Browser-Preview hat ein Asset-Lab unter `/asset-lab`, aber keinen abgenommenen Browser-Spielbuild. Visuelle Änderungen brauchen ein Bild aus der Engine — vorher wird das nicht behauptet. Jeder Anspruch, eine Prüfung sei gelaufen, braucht den Bericht (AGENTS.md Regel 8).

**State Machines:** Wiederholte Abläufe nutzen die Maschinen in `docs/05-simulation/state-machine-catalog.md`; der Owner führt sie aus, doppelt ankommende Events ändern den Zustand nicht zweimal. Die 50-Zeilen-Grenze gilt nur für Definition/Transitionstabelle; der gemeinsame Runner ist Kern-Code.

**Fassaden:** Kein Zustand, keine Regeln, keine I/O; nur Verdrahtung zum Owner. Der eigene LOC-Cap steht in `config/preflight.json` unter `facade` (120/20).

**Doc-IDs:** Eine neue oder geänderte Kommentarzeile, die eine Regel zitiert (`Regel`, `Vertrag`, `Invariante`, `Kanon`), nennt genau eine registrierte ID und einen Kurzsatz: `// DOC-001: Kurzsatz.` bzw. `// INV-001: Kurzsatz.` (Python `#`, Lua `--`). Reine Implementierungskommentare bleiben frei. Die Registry steht in `docs/00-governance/doc-id-contract.md`, nicht im Index; der Index verlinkt sie nur. Preflight prüft ID, Pfad, Anker, Owner und die neuen Regelzitate im Diff gegen `HEAD`.

**Kein Commit aus diesem Werkzeug heraus:** Preflight committet, pusht und merged nicht. Ein Commit braucht menschliche Freigabe.

## Was nicht existiert / noch offen ist

Keine vollständige Spiel-UI und kein Release im Raylib-Host (Desktop-SaveStore vorhanden, aber kein Android-/Browser-Adapter, kein Android- oder Browser-Build, keine Plattformabnahme). Das Hauptfenster baut die M3.2-Welt (`host_build_world_m32`) und zeigt Status, Auswahl, Inspektor und Werkzeugleiste; der historische M3.3-Pfad in `host/actions.c` bleibt ungebaut. Die Karte ist über `--world-live` bedienbar (WASD/Pfeile, Mausrad-Zoom 20–450 % um den Zeiger, Stättenklick, HUD); der Live-Host tickt den Kern seit M5.0 in fester Taktung. M5.1–M5.5 verbinden Arbeit am Weltklick (`host/live_actions.c`), freie Platzierung (`host/live_build.c`), sichtbare und anklickbare Räume (`host/world_rooms_view.c`, Dächer in `host/world_roof_view.c`), Panels und Rezeptauswahl (`host/live_panels.c`) sowie HUD und Inspektor (`host/world_hud.c`, `host/ui_inspector.c`); der Desktop-SaveStore liegt in `host/save_store.c` und `host/save_menu.c` (F5, Slots 1–3, atomarer Ersatz); der M5.3-Roof-LOD-Nachweis ist in `verify_m5.py` und zusätzlich in `verify_roof_lod.py` PASS; der Roof-Verifier prüft auch die First-/Traufenflächen, `verify_roof_negative.py` belegt das Fehlen fail-closed. M6 liefert Agentenposition, Route, Wear, Transport und LOD aus dem Kern; der Host interpoliert nur die Anzeige. Der M5.0-Beleg steht in `docs/09-planning/bilder/m5-live-tick.json`, der M5-Gesamtbeleg in `docs/08-validation/m5-evidence.md`, M6 in `docs/09-planning/bilder/m6-core.json` und `m6-live.json`. M3.4 zeigt Bedürfnisse und Wissen aus echten Kern-Views. Die Bildmatrix Arbeit/Bau/Dach liegt in 480×270, 960×540 und 1920×1080 vor; die Dachordnung ist actors→roofs mit ausgeblendeten Figuren im Fern-LOD. First und Traufe sind umgesetzt; offen sind Android-/Browser-Save, M7, Lizenz/Release und Playtest. Android und Browser sind spätere Gates ohne Build; den Browseraufwand bewertet `docs/07-engine/browser-gate.md`. Defold liegt als Archiv unter `legacy/defold/` (D-79). `legacy/` ist ein versioniertes Archiv, nicht im Scan und nicht im Build.
