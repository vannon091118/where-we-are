# M5 — Spielbarkeit im Weltbild

Stand 30.11.2026. Dieses Dokument macht aus der Migrationsempfehlung einen
umsetzbaren Schnitt. Es ändert keinen Code und enthält keine Zusage über Zeit.
Grundlage sind D-71, D-75, D-76 und D-79 sowie die M5-Definition im
[Abgleich](../01-vision/vision-gap-analysis.md).

## Ziel

Der Spieler bedient die echte 128×80-Welt: Er wählt eine Person, weist Arbeit an
einer Stätte zu, platziert einen Raum frei, sieht Räume mit Wänden, Böden und
Dächern und liest den Inspektor aus Kern-Views. Der Live-Host tickt dabei den
Kern. Die Oberfläche trifft keine fachliche Entscheidung; sie sendet Commands
und zeigt Snapshots.

## Ausgangslage vor M5.0 (belegt)

- **Zwei Fenster, zwei Koordinatensätze.** Das Hauptfenster baut
  `host_build_world_m32()` (Dev-Raster `x`/`y`, `host/sim_host.c`) und tickt
  über `host/session.c`. Die Live-Ansicht baut `host_build_world()`
  (Kartenkoordinaten `mapX`/`mapY`, `host/world_demo.c`) und tickte damals
  nicht.
- **Der Live-Host tickte nicht (vor M5.0).** In `host/world_demo.c`,
  `host/world_view.c` und `host/hud.c` gab es keinen direkten
  `simcore_tick`-Aufruf. `--world-live` zeichnete mit der Wanduhr und blieb auf
  Tick 0. M5.0 führt den Tick über `host/session.c` ein.
- **Die Command-Schale ist verwaist.** `host/actions.c` enthält Arbeit und Bauen
  (`SIMCORE_CMD_ASSIGN_WORK`, `SIMCORE_CMD_BUILD_ROOM`, `simcore_plan_room`),
  steht aber nicht im `host/Makefile` und wird von keiner Datei aufgerufen.
  `host/ui.c` zeichnet nur `host_ui_draw_toolbar(selection)`.
- **Räume fehlen im Weltbild.** Der M4-Beleg nennt das ausdrücklich als Grenze
  ([M4-Beleg](../08-validation/raylib-m4-evidence.md)).
- **Kein SaveStore.** Der Vertrag steht in
  [persistence-and-replay.md](../06-data/persistence-and-replay.md); ein Adapter
  existiert nicht.
- **Die Preview ist eingefroren** (D-75) und liest Kern-Views. Sie ist Referenz,
  nicht Ziel.

## Parity-Matrix

Die Spalte „Raylib heute“ nennt vorhandene Dateien unter `host/`. Die Spalte
„Beleg heute“ nennt das vorhandene Prüfsignal; wo M5 die Lücke schließt, ist das
der neue M5-Verifier aus M5.5. Die Atlaszahl 130 prüft `scripts/verify_m4.py`
gegen `build/assets/manifest.json`.

| Fähigkeit | Preview | Raylib heute | M5-Ziel | Wahrheit | Beleg heute |
|---|---|---|---|---|---|
| Gelände, Wasser, Chunks | Canvas | `host/world_chunks.c`, `host/world_view.c` | bleibt | Kern-View | `scripts/verify_m4.py` |
| Stätten, Bürger, Schatten | Canvas | `host/world_view.c` | bleibt | Kern-View | `scripts/verify_m4.py` |
| Atlas und Animationen | JS-Atlas | `host/assets.c`, gleicher Atlas | bleibt | Atlas-Build | `scripts/verify_m4.py` (P1: 130 Zeichnungen) |
| Kamera, Zoom, Pan | ja | `host/world_demo.c` (`--world-live`) | bleibt | Anzeigezustand | `scripts/verify_m4.py` (P4-Sichten) |
| Stättenklick | ja | `host/world_view.c` | Auswahl für Aktionen nutzen | Anzeigezustand | `scripts/verify_m4.py` |
| HUD | ja | `host/hud.c` | Zoom, Auswahl, Meldung | Anzeigezustand | `scripts/verify_m4.py` |
| Arbeit am Weltklick | ja | fehlt im Build; `host/actions.c` | `ASSIGN_WORK` an Stätte | Kern-Command | `scripts/verify_m33.py` (historischer S3-Beleg) |
| Freie Platzierung | `/api/plan`, Ghost | nur Bauplatz 7,0; `host/actions.c` | Cursor-Feld, Ghost, Abbruch | `simcore_plan_room` | `scripts/verify_m33.py` (historischer S3-Beleg) |
| Raumtyp-Auswahl | ja | nur Weg; `host/actions.c` | drei Typen aus dem Kern-Enum | Kern-Enum | `simcore/include/simcore.h` |
| Räume im Weltbild | `preview/lib/rooms.js` | fehlt | Wände, Böden, Türen, Dächer | `simcore_get_room` | M5-Verifier (M5.5) |
| Raum anklickbar | ja | fehlt | Trefferfläche, Inspektor | Kern-View | M5-Verifier (M5.5) |
| Panels und Ereignisse | vollständig | Teil der M3.2-Schale; `host/ui_inspector.c` | im Live-Host | Kern-Views | `scripts/verify_sequence.py` |
| SaveStore | Command-Log | fehlt | nicht M5 | Phase 6 | `docs/06-data/persistence-and-replay.md` |
| Browser-Build | JS-Preview | fehlt | nicht M5 | [Browser-Gate](../07-engine/browser-gate.md) | `docs/07-engine/browser-gate.md` |
| Mobile | Telefon-Drawer | fehlt | nicht M5 | eigenes Gate | `docs/07-engine/platform-architecture.md` |
| Defold | nein | nein | nicht M5 | Archiv (D-79) | `docs/08-validation/defold-archive.md` |

## Arbeitspakete

### M5.0 — Live-Loop tickt den Kern

**Ziel:** Die Live-Ansicht führt dieselbe feste Taktung wie das Hauptfenster
aus: Akkumulator, `simcore_tick(world, 1)`, Pause bei Fensterverlust.

**Dateien:** `host/world_demo.c` (Schleife), `host/session.c` (Tick-Helfer
wiederverwenden), `host/world_view.h` (Anzeigezustand unverändert).

**Abnahme:** Ein fester Lauf mit definierter Command-Folge endet im Live-Host
auf demselben Hash wie `simcore_cli` mit derselben Folge. Kamera, Zoom und
Auswahl ändern den Hash nicht.

**Stand 30.11.2026:** umgesetzt. `--world-live` tickt über den Akkumulator;
`host/m5_live.c` führt den festen Prüflauf aus und schreibt
[m5-live-tick.json](../09-planning/bilder/m5-live-tick.json);
`scripts/verify_m50.py` vergleicht Host und `simcore_cli` und prüft die
Hashneutralität von Kamera, Zoom und Auswahl.

### M5.1 — Auswahl und Arbeit am Weltklick

**Ziel:** Die Werkzeugleiste arbeitet im Live-Host. „Arbeit“ weist die gewählte
Person an der angeklickten Arbeits-Stätte zu; Fehlschläge nennen den Grund aus
dem Kern.

**Dateien:** `host/actions.c` (in den Build aufnehmen und von der festen
Bauplatz-Annahme lösen), `host/Makefile`, `host/ui.c` (nur Verdrahtung, kein
Wachstum), `host/ui_chrome.c` (Fokus/Disabled/Grund), `content/strings.json`
(Spieltexte).

**Abnahme:** Person wählen, Stätte anklicken, `SIMCORE_CMD_ASSIGN_WORK` im
Kern nachweisen; der Host zeigt Erfolg oder Kernfehler. Kein Regelcode im Host.

### M5.2 — Freie Platzierung

**Ziel:** Ein Raum entsteht auf dem Feld unter dem Cursor. Vor dem Bau zeigt der
Ghost Kosten und Gültigkeit aus `simcore_plan_room`; Escape bricht ab; ein
ungültiges Feld nennt den Kernfehler. Die Raumart kommt aus einer kurzen Liste
des Kern-Enums, nicht aus einer zweiten C-Regel.

**Dateien:** `host/actions.c` erweitern oder ein neues Host-Modul unter `host/`
anlegen (unter 288 Code-Zeilen), `host/world_view.c` (Ghost und Treffer),
`simcore/include/simcore.h`
(bereits vorhanden: `simcore_plan_room`, `simcore_build_room`).

**Abnahme:** Drei Raumtypen sind auf drei Feldern baubar; jeder Bau läuft über
`SIMCORE_CMD_BUILD_ROOM`; ein belegtes oder unbaubares Feld wird abgelehnt und
begründet.

### M5.3 — Räume im Weltbild

**Ziel:** Räume erscheinen als Wände, Böden, Türen und Dächer im Chunk-Bild.
Die Darstellung übernimmt das Verhalten aus `preview/lib/rooms.js`, nicht deren
Zahlen: Art, Größe, Feld und Belegung kommen aus `simcore_get_room`.

**Dateien:** `host/world_chunks.c` (Raum-Pass), `host/world_view.c`
(Trefferfläche), `host/assets.c` (vorhandene Atlas-IDs), `preview/lib/rooms.js`
(nur als Verhaltensreferenz).

**Abnahme:** Räume sind sichtbar und anklickbar; der Inspektor zeigt Art, Größe,
Feld und Belegung aus Kern-Views; keine Raumregel liegt im Host.

### M5.4 — Inspektor und Panels im Live-Host

**Ziel:** Status, Auswahl, Ereignisse und Bauliste stehen im Live-Host, nicht nur
in der historischen M3.2-Schale. Texte kommen aus `content/strings.json`, Werte
aus Kern-Views.

**Dateien:** `host/ui.c` (nicht wachsen lassen; neue Datei für den Live-Aufbau),
`host/ui_inspector.c`, `host/ui_chrome.c`, `host/hud.c`.

**Abnahme:** Gleiche Snapshot-Werte wie die eingefrorene Preview für dieselbe
Welt; Layouts für 480×270, 2× und 4× ohne Überlappung; keine technischen Begriffe
in Spieltexten.

### M5.5 — Beleg

**Ziel:** Ein eigener Verifier prüft Hash-Parität, Command-Pfade, Räume und die
Bilder. Die Belege liegen im Baum, nicht in einem Arbeitsordner.

**Dateien:** ein neuer M5-Verifier unter `scripts/` (unter 290 Code-Zeilen),
ein M5-Beleg unter `docs/08-validation/`, `docs/INDEX.md`.

**Abnahme:** der M5-Verifier meldet PASS; `scripts/preflight.py` meldet PASS; die Bilder
zeigen Arbeit, Platzierung, Raum und Inspektor in 480×270, 2× und 4×.

## Betroffene Dateien und Grenzen

| Datei | Rolle in M5 | Code-Zeilen | Grenze |
|---|---|---|---|
| `host/world_demo.c` | Live-Schleife, Tick | 214 | hot 288, hart 337 |
| `host/session.c` | Tick-Helfer | 110 | hot 288, hart 337 |
| `host/world_view.c` | Auswahl, Ghost, Raumtreffer | 263 | hot 288, hart 337 |
| `host/world_chunks.c` | Raum-Pass | 228 | hot 288, hart 337 |
| `host/actions.c` | Arbeit und Bauen, derzeit nicht im Build | 239 | hot 288, hart 337 |
| `host/ui.c` | Verdrahtung | 333 | **eingefroren, darf nicht wachsen** |
| `host/ui_inspector.c` | Inspektor | 133 | wachsen erlaubt bis 337 |
| `host/Makefile` | neue Quelle aufnehmen | — | Build-Vertrag |
| `content/strings.json` | Spieltexte | — | Stilvertrag |

Neu anzulegen sind ein Host-Modul unter `host/` für den Live-Aufbau (unter 288
Code-Zeilen), ein M5-Verifier unter `scripts/` (unter 290 Code-Zeilen) und ein
M5-Beleg unter `docs/08-validation/`. Die Verzeichnisse existieren; den
konkreten Dateinamen legt das jeweilige Paket fest. Die Code-Zeilen der Tabelle
stammen aus `config/loc-limits.json` (Baseline 30.11.2026); dort stehen auch die
Zeilenbudgets 288/290.

Neue Host-Dateien dürfen nicht in der Hotzone starten, also unter 288
Code-Zeilen bleiben. `host/ui.c` liegt mit 333 Zeilen über der Hotzone und darf
gegenüber der eingefrorenen Baseline nicht wachsen; neue Live-UI gehört in eine
eigene Datei.

## Nicht im Scope

- SaveStore, Replay-UI und Export: Phase 6.
- Browser- und WASM-Build: [Browser-Gate](../07-engine/browser-gate.md).
- Android, Touch, Safe Areas: eigenes mobiles Gate.
- Änderungen an der eingefrorenen Preview (D-75).
- Neue Simulationsregeln, neue Rezepte, neue Raumarten ohne Kern-Enum.
- Defold: Archiv (D-79).

## Abnahmekriterien für M5

1. Der Live-Host tickt; ein fester Command-Strom ergibt denselben Hash wie
   `simcore_cli`.
2. Arbeit ist im Weltbild zuweisbar und läuft über `SIMCORE_CMD_ASSIGN_WORK`.
3. Freie Platzierung läuft über `simcore_plan_room` und
   `SIMCORE_CMD_BUILD_ROOM`; drei Raumtypen sind baubar.
4. Räume sind sichtbar und klickbar; alle Werte kommen aus Kern-Views.
5. Der Inspektor zeigt Status, Auswahl, Ereignisse und Bauliste im Live-Host.
6. Kein fachlicher Zustand und keine Regel liegen im Host.
7. Belege in 480×270, 2× und 4×; der M5-Verifier und Preflight melden PASS.
8. Die Preview bleibt unverändert.

## Risiken

- **Koordinatensatz:** M3-Raster und 128×80-Karte dürfen nicht in einer Ansicht
  gemischt werden. M5 arbeitet ausschließlich auf `mapX`/`mapY`.
- **Verwaiste Datei:** `host/actions.c` ist ungetestet, weil sie nicht kompiliert.
  Sie wird erst mit M5.1 wieder Teil des Builds und braucht dann eigene Prüfungen.
- **Zweite Raumregel:** Raumgröße, Kosten und Gültigkeit dürfen nur aus dem Kern
  kommen; `rooms.js` liefert Darstellungsverhalten, keine Zahlen.
- **Hotzone:** `host/ui.c` und `host/m32.c` sind eingefroren; neue Arbeit gehört in neue
  Dateien unter 288 Zeilen.
- **Doku-Drift:** Der M4-Beleg beschreibt den echten Stand; ältere Abschnitte in
  Roadmap und Host-Doku waren stellenweise veraltet und sind mit diesem Schnitt
  bereinigt.
