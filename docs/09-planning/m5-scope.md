# M5 — Spielbarkeit im Weltbild

Stand 30.11.2026. Dieses Dokument macht aus der Migrationsempfehlung einen
umsetzbaren Schnitt. Es ändert keinen Code und enthält keine Zusage über Zeit.
Grundlage sind D-71, D-75, D-76 und D-79 sowie die M5-Definition im
[Abgleich](../01-vision/vision-gap-analysis.md).

## Ziel

Der Spieler bedient die echte 128×80-Welt: Er wählt eine Person, weist Arbeit an
einer Stätte zu, platziert einen Raum frei, sieht offene Räume mit Wänden, Böden, Türen und Einrichtung ohne Dach-Overlay und liest den Inspektor aus Kern-Views. Der Live-Host tickt dabei den
Kern. Die Oberfläche trifft keine fachliche Entscheidung; sie sendet Commands
und zeigt Snapshots.

## Visuelle Zielvorgabe

M5 übernimmt keine alte Dachüberlagerung. Offene Räume, lesbare Einrichtung und 90°-Draufsicht sind verbindlich. Ziel ist die helle naturalistische Comic-Pixeloptik aus dem [visuellen Stil- und Lesbarkeitsvertrag](../01-vision/visual-style-contract.md). Die bestehende JSON-/base-Palette-/Atlas-Pipeline bleibt unverändert; M5 führt keine neue Grafiktechnik ein.

## Ausgangslage (belegt)

- **Zwei Fenster, zwei Koordinatensätze.** Das Hauptfenster baut
  `host_build_world_m32()` (Dev-Raster `x`/`y`, `host/sim_host.c:140`) und tickt
  über `host/session.c:23`. Die Live-Ansicht baut `host_build_world()`
  (Kartenkoordinaten `mapX`/`mapY`, `host/world_demo.c:190`) und tickt nicht.
- **Der Live-Host tickt nicht.** In `host/world_demo.c`, `host/world_view.c` und
  `host/hud.c` gibt es keinen `simcore_tick`-Aufruf. `--world-live` zeichnet mit
  der Wanduhr und bleibt auf Tick 0.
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

| Fähigkeit | Preview | Raylib heute | M5-Ziel | Wahrheit |
|---|---|---|---|---|
| Gelände, Wasser, Chunks | Canvas | `world_chunks.c`, `world_view.c` | bleibt | Kern-View |
| Stätten, Bürger, Schatten | Canvas | `world_view.c` | bleibt | Kern-View |
| Atlas und Animationen | JS-Atlas | `assets.c`, gleicher Atlas | bleibt | Atlas-Build |
| Kamera, Zoom, Pan | ja | `--world-live` | bleibt | Anzeigezustand |
| Stättenklick | ja | `world_view_pick` | Auswahl für Aktionen nutzen | Anzeigezustand |
| HUD | ja | `hud.c` | Zoom, Auswahl, Meldung | Anzeigezustand |
| Arbeit am Weltklick | ja | fehlt im Build | `ASSIGN_WORK` an Stätte | Kern-Command |
| Freie Platzierung | `/api/plan`, Ghost | nur Bauplatz 7,0 | Cursor-Feld, Ghost, Abbruch | `simcore_plan_room` |
| Raumtyp-Auswahl | ja | nur Weg | drei Typen aus dem Kern-Enum | Kern-Enum |
| Räume im Weltbild | `rooms.js` | fehlt | offene Wände, Böden, Türen, Einrichtung; keine Dächer | `simcore_get_room` |
| Raum anklickbar | ja | fehlt | Trefferfläche, Inspektor | Kern-View |
| Panels und Ereignisse | vollständig | Teil der M3.2-Schale | im Live-Host | Kern-Views |
| SaveStore | Command-Log | fehlt | nicht M5 | Phase 6 |
| Browser-Build | JS-Preview | fehlt | nicht M5 | [Browser-Gate](../07-engine/browser-gate.md) |
| Mobile | Telefon-Drawer | fehlt | nicht M5 | eigenes Gate |
| Defold | nein | nein | nicht M5 | Archiv (D-79) |

## Arbeitspakete

### M5.0 — Live-Loop tickt den Kern

**Ziel:** Die Live-Ansicht führt dieselbe feste Taktung wie das Hauptfenster
aus: Akkumulator, `simcore_tick(world, 1)`, Pause bei Fensterverlust.

**Dateien:** `host/world_demo.c` (Schleife), `host/session.c` (Tick-Helfer
wiederverwenden), `host/world_view.h` (Anzeigezustand unverändert).

**Abnahme:** Ein fester Lauf mit definierter Command-Folge endet im Live-Host
auf demselben Hash wie `simcore_cli` mit derselben Folge. Kamera, Zoom und
Auswahl ändern den Hash nicht.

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

**Dateien:** `host/actions.c` oder ein neues `host/world_build.c` (unter 288
Code-Zeilen), `host/world_view.c` (Ghost und Treffer), `simcore/include/simcore.h`
(bereits vorhanden: `simcore_plan_room`, `simcore_build_room`).

**Abnahme:** Drei Raumtypen sind auf drei Feldern baubar; jeder Bau läuft über
`SIMCORE_CMD_BUILD_ROOM`; ein belegtes oder unbaubares Feld wird abgelehnt und
begründet.

### M5.3 — Räume im Weltbild

**Ziel:** Räume erscheinen als offene Wände, Böden, Türen und Einrichtung im Chunk-Bild. Ein Dach-Pass wird nicht gebaut.
Die Darstellung übernimmt das Verhalten aus `preview/lib/rooms.js`, nicht deren
Zahlen: Art, Größe, Feld und Belegung kommen aus `simcore_get_room`.

**Dateien:** `host/world_chunks.c` (Raum-Pass), `host/world_view.c`
(Trefferfläche), `host/assets.c` (vorhandene Atlas-IDs), `preview/lib/rooms.js`
(nur als Verhaltensreferenz).

**Abnahme:** Räume sind offen, ohne Dach, sichtbar und anklickbar; der Inspektor zeigt Art, Größe,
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

**Dateien:** `scripts/verify_m5.py` (neu, unter 290 Code-Zeilen),
`docs/08-validation/m5-evidence.md` (neu), `docs/INDEX.md`.

**Abnahme:** `verify_m5.py` meldet PASS; `preflight.py` meldet PASS; die Bilder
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
| `scripts/verify_m5.py` | Beleg | neu | neue Datei unter 290 |
| `content/strings.json` | Spieltexte | — | Stilvertrag |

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
7. Belege in 480×270, 2× und 4×; `verify_m5.py` und Preflight melden PASS.
8. Die Preview bleibt unverändert.

## Risiken

- **Koordinatensatz:** M3-Raster und 128×80-Karte dürfen nicht in einer Ansicht
  gemischt werden. M5 arbeitet ausschließlich auf `mapX`/`mapY`.
- **Verwaiste Datei:** `actions.c` ist ungetestet, weil sie nicht kompiliert.
  Sie wird erst mit M5.1 wieder Teil des Builds und braucht dann eigene Prüfungen.
- **Zweite Raumregel:** Raumgröße, Kosten und Gültigkeit dürfen nur aus dem Kern
  kommen; `rooms.js` liefert Darstellungsverhalten, keine Zahlen.
- **Hotzone:** `ui.c` und `m32.c` sind eingefroren; neue Arbeit gehört in neue
  Dateien unter 288 Zeilen.
- **Doku-Drift:** Der M4-Beleg beschreibt den echten Stand; ältere Abschnitte in
  Roadmap und Host-Doku waren stellenweise veraltet und sind mit diesem Schnitt
  bereinigt.
