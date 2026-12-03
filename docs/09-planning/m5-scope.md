# M5 — Spielbarkeit im Weltbild

Stand 30.11.2026. Dieses Dokument macht aus der Migrationsempfehlung einen
umsetzbaren Schnitt. Es ändert keinen Code und enthält keine Zusage über Zeit.
Grundlage sind D-71, D-75, D-76 und D-79 sowie die M5-Definition im
[Abgleich](../01-vision/vision-gap-analysis.md).

**Stand der Umsetzung:** M5.0–M5.5 sind im Host verdrahtet und belegt. Die
Bildmatrix 480×270/2×/4×, die Dachordnung, das Ereignispanel, die
Rezeptauswahl und der Live-Nachweis einer Figur unter dem Fern-Dach sind grün
(siehe [M5-Beleg](../08-validation/m5-evidence.md)). Die
First-/Traufenkonstruktion ist umgesetzt und im Dachbild belegt; der SaveStore
ist inzwischen separat in Phase 6 belegt. Offen bleiben Android-/Browser-Save,
M7 und Touch; sie sind unten als Grenzen genannt.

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
- **Kein SaveStore in M5.** Der Vertrag steht in
  [persistence-and-replay.md](../06-data/persistence-and-replay.md); der
  Desktop-Adapter ist separat in Phase 6 belegt, nicht Teil dieses M5-Scopes.
- **Die Preview ist eingefroren** (D-75) und liest Kern-Views. Sie ist Referenz,
  nicht Ziel.

## Parity-Matrix

Die Spalte „Raylib heute“ nennt vorhandene Dateien unter `host/`. Die Spalte
„Beleg heute“ nennt das vorhandene Prüfsignal; wo M5 die Lücke schließt, ist das
der neue M5-Verifier aus M5.5. Die Atlaszahl 226 prüft `scripts/verify_m4.py`
gegen `build/assets/manifest.json`.

| Fähigkeit | Preview | Raylib heute | M5-Ziel | Wahrheit | Beleg heute |
|---|---|---|---|---|---|
| Gelände, Wasser, Chunks | Canvas | `host/world_chunks.c`, `host/world_view.c` | bleibt | Kern-View | `scripts/verify_m4.py` |
| Stätten, Bürger, Schatten | Canvas | `host/world_view.c` | bleibt | Kern-View | `scripts/verify_m4.py` |
| Atlas und Animationen | JS-Atlas | `host/assets.c`, gleicher Atlas | bleibt | Atlas-Build | `scripts/verify_m4.py` (P1: 226 Zeichnungen) |
| Kamera, Zoom, Pan | ja | `host/world_demo.c` (`--world-live`) | bleibt | Anzeigezustand | `scripts/verify_m4.py` (P4-Sichten) |
| Stättenklick | ja | `host/world_view.c` | Auswahl für Aktionen nutzen | Anzeigezustand | `scripts/verify_m4.py` |
| HUD | ja | `host/hud.c`, `host/world_hud.c` | Zoom, Auswahl, Meldung, Status | Anzeigezustand | `scripts/verify_m5.py` |
| Arbeit am Weltklick | ja | `host/live_actions.c` | `ASSIGN_WORK` an Stätte | Kern-Command | `scripts/verify_m5.py` |
| Freie Platzierung | `/api/plan`, Ghost | `host/live_build.c` | Cursor-Feld, Ghost, Abbruch | `simcore_plan_room` | `scripts/verify_m5.py` |
| Raumtyp-Auswahl | ja | Haus, Feld, Werkstatt | drei Typen aus dem Kern-Enum | Kern-Enum | `scripts/verify_m5.py` |
| Räume im Weltbild | `preview/lib/rooms.js` | `host/world_rooms_view.c`, `host/world_roof_view.c` | Wände, Böden, Türen, Dächer, First, Traufe | `simcore_get_room` | `scripts/verify_m5.py`, `scripts/verify_roof_lod.py`, `scripts/verify_roof_negative.py` |
| Raum anklickbar | ja | `host/world_rooms_view.c` | Trefferfläche, Inspektor | Kern-View | `scripts/verify_m5.py` |
| Panels und Ereignisse | vollständig | `host/live_panels.c` | im Live-Host | Kern-Views | `scripts/verify_m5.py` (Ereignis/Rezept) |
| SaveStore | Command-Log | Desktop belegt, Android/Browser offen | nicht M5 | Phase 6 | `docs/06-data/persistence-and-replay.md` |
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

**Stand 30.11.2026:** umgesetzt. `host/live_actions.c` wählt Person oder Stätte
am Weltklick und sendet `SIMCORE_CMD_ASSIGN_WORK`; ein lokaler Arbeitsstätten-
Filter existiert nicht. `--m51-check` klickt zuerst Stätte 1, misst den
Kernfehler `-18` samt sichtbarer Meldung und unverändertem Hash, und belegt dann
Person 2 → Stätte 4 (Arbeitsplatz 0 → 4) mit Hash `267a11f7…`. Der Site-Span
kommt aus `simcore_get_site_span`. Der historische `host/actions.c` bleibt
ungebaut; der Live-Pfad ist eine eigene, geprüfte Datei.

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

**Stand 30.11.2026:** umgesetzt. `host/live_build.c` zeigt den Ghost aus
`simcore_plan_room`, baut über `SIMCORE_CMD_BUILD_ROOM` und bricht mit
Escape/Rechtsklick ab. `--m52-check` baut Haus 63/39, Feld 66/38 und Werkstatt
65/42; Hash `da86f357…`. Die Kosten werden gebucht (Ast 60 → 49, Stein 80 →
73); `simcore_plan_room` auf denselben Feldern liefert für alle drei Typen
`-15`. Die Kosten und die Gültigkeit kommen ausschließlich aus dem Kern.

### M5.3 — Räume im Weltbild

**Ziel:** Räume erscheinen als Wände, Böden, Türen und Dächer im Chunk-Bild.
Die Darstellung übernimmt das Verhalten aus `preview/lib/rooms.js`, nicht deren
Zahlen: Art, Größe, Feld und Belegung kommen aus `simcore_get_room`.

**Dateien:** `host/world_chunks.c` (Raum-Pass), `host/world_view.c`
(Trefferfläche), `host/assets.c` (vorhandene Atlas-IDs), `preview/lib/rooms.js`
(nur als Verhaltensreferenz).

**Abnahme:** Räume sind sichtbar und anklickbar; der Inspektor zeigt Art, Größe,
Feld und Belegung aus Kern-Views; keine Raumregel liegt im Host.

**Stand 30.11.2026:** Die Raumdarstellung ist umgesetzt:
`host/world_rooms_view.c` zeichnet Boden, Wände und Tür aus
`simcore_get_room` und liefert die Trefferfläche; `host/world_roof_view.c`
zeichnet Fläche, First und Traufe. Die Reihenfolge ist Grundriss
→ Figuren → Dächer; bei Zoom ≤ 55 % ist das Dach solide und Figuren unter Dach
werden ausgeblendet (`roofSuppressed`). `--m52-check` misst im isolierten Lauf
eine unterdrückte Figur und getrennte Dach-/Akteurpixel. Bilder:
[100 %](../09-planning/bilder/m5-live-build-1920x1080.png) und
[50 %](../09-planning/bilder/m5-live-roof-50-1920x1080.png).

Die Dachprüfung ist wieder fester Teil des **M5-Verifiers** und zusätzlich als
eigene **Roof-LOD-Abnahme** in `scripts/verify_roof_lod.py` **PASS**; die
Zusatzabnahme prüft den Dachbeleg plus die aktuellen M6-LOD-Stufen 20/45/100/450. Die Probe
liest dieselbe `simcore_get_agent`-Position wie die Zeichnung. Der Kern trennt
Bau-Sperre und Begehbarkeit: Innenraum und Südtür von Haus, Werkstatt und Lager
sind begehbar, die Außenwände nicht; der Bewohner in `IDLE` bleibt an seiner
Heimatzelle. Die Regel steht in
[Bauen und Räume](../02-gameplay/building-and-rooms.md#begehbare-innenraeume).
Die First-/Traufenkonstruktion ist umgesetzt: Wohnung und Werkstatt tragen ein
Satteldach mit First auf der Mittellinie und Traufe an beiden Längsseiten, das
Lager ein Pultdach mit Traufe an der Süd- beziehungsweise Ostseite. Die
Bildkoordinaten und Farben für Wohnung und Werkstatt stehen als
`roofConstruction` im M5.2-Beleg;
`scripts/verify_roof_lod.py` prüft sie fail-closed, und
`scripts/verify_roof_negative.py --negative first|eave` belegt, dass ein
entfernter First beziehungsweise eine entfernte Traufe den Lauf fehlschlagen
lässt. Dachgauben bleiben ausserhalb dieses Schnitts.

### M5.4 — Inspektor und Panels im Live-Host

**Ziel:** Status, Auswahl, Ereignisse und Bauliste stehen im Live-Host, nicht nur
in der historischen M3.2-Schale. Texte kommen aus `content/strings.json`, Werte
aus Kern-Views.

**Dateien:** `host/ui.c` (nicht wachsen lassen; neue Datei für den Live-Aufbau),
`host/ui_inspector.c`, `host/ui_chrome.c`, `host/hud.c`.

**Abnahme:** Gleiche Snapshot-Werte wie die eingefrorene Preview für dieselbe
Welt; Layouts für 480×270, 2× und 4× ohne Überlappung; keine technischen Begriffe
in Spieltexten.

**Stand 30.11.2026:** umgesetzt. `host/world_hud.c` zeigt Tag, Bürgerzahl,
Lager, Versorgungslage und Ereigniszahl; die Werkzeugleiste bietet Arbeit,
Bauen und drei Raumtypen; `host/ui_inspector.c` liest die echte Raumgröße und
den Site-Span aus Kern-Views. `host/live_panels.c` liefert Ereignis- und
Rezeptpanel; die Rezeptwahl sendet `SIMCORE_CMD_ASSIGN_RECIPE` und zeigt den
Kernstatus. Der Ereignisbeleg tickt eine getrennte Kernwelt bis Tick 288 und
zeigt ein echtes Ereignis (Art 3, Region 1); der M5.1-Hauptlauf bleibt bei
Tick 0. Die Belege decken 480×270, 960×540 und 1920×1080 ab.

### M5.5 — Beleg

**Ziel:** Ein eigener Verifier prüft Hash-Parität, Command-Pfade, Räume und die
Bilder. Die Belege liegen im Baum, nicht in einem Arbeitsordner.

**Dateien:** ein neuer M5-Verifier unter `scripts/` (unter 290 Code-Zeilen),
ein M5-Beleg unter `docs/08-validation/`, `docs/INDEX.md`.

**Abnahme:** der M5-Verifier meldet PASS; `scripts/preflight.py` meldet PASS; die Bilder
zeigen Arbeit, Platzierung, Raum und Inspektor in 480×270, 2× und 4×.

**Stand 30.11.2026:** `scripts/verify_m5.py` meldet **PASS** fuer M5.1 bis M5.5
einschliesslich der M5.3-Dachprüfung; zusaetzlich prueft die eigene
`scripts/verify_roof_lod.py`-Abnahme Dach und M6-LOD. `scripts/verify_m50.py` und
`scripts/preflight.py` sind PASS, der Kern-Testlauf ist grün ([Taskstatus](task-status.md)). Arbeit und Bau liegen
als echte Raylib-Matrix in 480×270, 960×540 und 1920×1080 vor; zusätzlich
prüft der M5-Verifier die Panels, Kosten und die drei `-15`-Fehlerfälle;
`verify_roof_lod.py` prüft Dachokklusion und M6-LOD. Details und Grenzen:
[M5-Beleg](../08-validation/m5-evidence.md).

## Betroffene Dateien und Grenzen

| Datei | Rolle in M5 | Code-Zeilen | Grenze |
|---|---|---|---|
| `host/world_demo.c` | Live-Schleife, Tick, Maus/Tastatur | unter 288 | hot 288, hart 337 |
| `host/session.c` | Tick-Helfer | unter 288 | hot 288, hart 337 |
| `host/world_view.c` | Weltbild, HUD-Aufruf | 367 | Ausnahme 367 bis 2027-03-31 (AUDIT_XXX_035) |
| `host/world_chunks.c` | Gelände-Pass | unter 288 | hot 288, hart 337 |
| `host/live_actions.c` | Auswahl, Arbeit, Toolbar | unter 288 | hot 288, hart 337 |
| `host/live_build.c` | Ghost, Plan, Bau | unter 288 | hot 288, hart 337 |
| `host/live_draw.c` | Live-Toolbar und Auswahlrahmen | unter 288 | hot 288, hart 337 |
| `host/live_panels.c` | Ereignis- und Rezeptpanel | unter 288 | hot 288, hart 337 |
| `host/m5_capture.c` | Bildmatrix und Dach-Pixelprobe | unter 288 | hot 288, hart 337 |
| `host/world_rooms_view.c` | Räume, Treffer | unter 288 | hot 288, hart 337 |
| `host/world_roof_view.c` | Dächer, First, Traufe | unter 288 | hot 288, hart 337 |
| `host/world_hud.c` | Live-HUD | unter 288 | hot 288, hart 337 |
| `host/actions.c` | historischer M3.3-Pfad, nicht im Build | 239 | nicht Teil von M5 |
| `host/ui.c` | Verdrahtung | eingefroren | **darf nicht wachsen** |
| `host/ui_inspector.c` | Inspektor | unter 337 | wachsen erlaubt bis 337 |
| `host/Makefile` | neue Quellen | — | Build-Vertrag |
| `content/strings.json` | Spieltexte | — | Stilvertrag |

Angelegt sind `host/live_actions.c`, `host/live_build.c`, `host/live_draw.c`,
`host/live_panels.c`, `host/m5_capture.c`, `host/world_rooms_view.c`,
`host/world_roof_view.c` und `host/world_hud.c` (jeweils unter 288 Code-Zeilen),
der M5-Verifier `scripts/verify_m5.py` (inklusive Dachprüfung), die zusaetzliche
Dach-/LOD-Abnahme `scripts/verify_roof_lod.py` sowie die negative Probe
`scripts/verify_roof_negative.py` und der [M5-Beleg](../08-validation/m5-evidence.md). Die harten Grenzen stehen in
`config/loc-limits.json`; `config/loc-limits.json` wurde für M5 nicht neu
kalibriert.

Neue Host-Dateien dürfen nicht in der Hotzone starten, also unter 288
Code-Zeilen bleiben. `host/ui.c` liegt mit 333 Zeilen über der Hotzone und darf
gegenüber der eingefrorenen Baseline nicht wachsen; neue Live-UI gehört in eine
eigene Datei.

## Nicht im Scope

- SaveStore (Desktop belegt), Replay-UI und Export: Phase 6.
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
- **Historische Datei:** `host/actions.c` ist weiterhin nicht im Build. M5.1
  nutzt bewusst `host/live_actions.c`; der alte M3.3-Pfad bleibt nur als Beleg
  und darf nicht als Live-Pfad missverstanden werden.
- **Zweite Raumregel:** Raumgröße, Kosten und Gültigkeit dürfen nur aus dem Kern
  kommen; `rooms.js` liefert Darstellungsverhalten, keine Zahlen.
- **Hotzone:** `host/ui.c` und `host/m32.c` sind eingefroren; neue Arbeit gehört in neue
  Dateien unter 288 Zeilen.
- **Doku-Drift:** Der M4-Beleg beschreibt den echten Stand; ältere Abschnitte in
  Roadmap und Host-Doku waren stellenweise veraltet. Mit M5 sind M5-Beleg,
  Roadmap, Gap-Analyse, Native-Engine-Doku und `CLAUDE.md` nachgezogen; offene
  Punkte stehen dort statt als erledigt.
