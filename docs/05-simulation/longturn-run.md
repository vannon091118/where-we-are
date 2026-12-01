# Sichtbarer Longturn-Lauf

Stand 01.12.2026. Dieses Dokument beschreibt den Host-Lauf `--longturn`: die
echte Spielansicht, den CPU-Spieler, den Kalender, die Weltkarte und den
Benchmark. Die Jahresregeln der Regionsebene stehen in
[longterm-world.md](longterm-world.md).

## Ansicht und Kalender

`--longturn` startet die **echte Live-Welt**: dieselbe Ansicht wie im Spiel
(Terrain, Siedlung, Buerger, HUD), die Nutzeraktionen des Playthroughs, ein
Kalender und eine Weltkarte im HUD. Ein Frame ist ein Tag; die Ticks bleiben
intern. Es gibt kein eigenes Karten- oder Infofenster.

Die Karte zeigt alle zwoelf Regionen mit **Biomfarbe** ihres Terrains,
Fraktionsgrenze, Bevoelkerung und Legende; eigene Regionen tragen einen
orangen Claim-Marker. Unter der Karte liegt die sichtbare Spur: ein
Pink-Punkt je Buerger, ein Cyan-Punkt je Raum, ein roter Balken fuer Tote und
ein gelber fuer Ankuenfte. Der Verifier liest diese reinen Farben aus dem PNG
und vergleicht sie mit `playthrough.json`. Der Kalender rechnet aus dem Tick:
1 Tag = `HOST_TICKS_PER_DAY` = 144 Ticks (10 Minuten je Tick), 1 Monat =
30 Tage, 1 Jahr = 12 x 30 = 360 Tage = 51.840 Ticks. Die Jahresformel braucht
den 30-Tage-Monat; sieben Tage waeren eine Woche, kein Monat. Der Widerspruch
zu „1 Monat = 24h x 7“ steht als V-43 in
[open-decisions](../09-planning/open-decisions.md); einen festen Jahresplan
gibt es nicht.

## CPU-Spieler

Der CPU-Spieler laeuft in `host/cpu_player.c` und schickt ausschliesslich
Kern-Commands; die Simulation wird nicht angepasst.

- Rekrutierung nur mit fuenf Tagesrationen Nahrungspuffer.
- Arbeit nach Anteilen: 50 Prozent Busch/Beeren, 25 Holz, 15 Stein, je 5 Erz
  und Kohle; bei Hunger bis zu vier Arbeiter pro Tag zum Busch.
- Alle 120 Tage ein Haus ueber `simcore_plan_room` und
  `SIMCORE_CMD_BUILD_ROOM` an der Siedlung.
- Alle 60 Tage freies Nachbarland ueber `simcore_claim_region`.
- Jaehrlich `simcore_longterm_run` fuer das naechste Jahr, abgeleitet aus
  `simcore_get_day`.

## Belege

`playthrough.json` traegt den Pause-Zustand nach 602 Tagen:
`ticksAtPause`, `dayAtPause`, `yearAtPause`, `monthAtPause`,
`dayOfMonthAtPause`, `hourAtPause`, `citizensAtPause`, `regionsAtPause`,
`roomsAtPause`, `hungryAtPause`, `deathsAtPause`, `deathsRun`,
`arrivalsAtPause`, `arrivalsRun` und `playerCells`. `deathsStart` und
`arrivalsStart` stehen daneben, damit historische Zaehler nicht mit den Toten
des Laufs verwechselt werden. Das HUD zeigt `Tote`, `Ankuenfte` und `hungrig`
in einer eigenen Zeile.

`milestones` traegt drei Frames mit den Zahlen **desselben** Frames:

| Name | Tick | Tag | Buerger | Raeume | Regionen | Tote | Ankuenfte |
|---|---:|---:|---:|---:|---:|---:|---:|
| tag0 | 0 | 0 | 5 | 0 | 1 | 0 | 0 |
| mitte | 43464 | 301 | 27 | 2 | 2 | 216 | 238 |
| pause | 86784 | 602 | 28 | 5 | 2 | 486 | 509 |

Das sind Belegwerte des Laufs vom 01.12.2026, keine Konstanten: aendert sich
die Sim-Balance, aendert der naechste Lauf die Zahlen, und der Verifier liest
sie aus dem JSON. `playthrough/pt-01-tag0.png`, `pt-06-mitte.png` und
`pt-09-pause.png` zeigen Tag 0, die Laufmitte und das Ende bei 20 Prozent.
Der Verifier startet den Host mit `HOST_PT_DIR` und `HOST_PT_JSON` nach
`artifacts/longturn-shots/`; `docs/` bleibt dabei unveraendert. Die dort
committeten Bilder sind der Belegstand, nicht das Ziel eines Verifier-Laufs.
Der Verifier lehnt pixelgleiche Frames, Frames ohne Weltpixel und
Meilensteine ab, deren Pink-/Cyan-/Orange-Punkte oder Rot-/Gelb-Balken nicht
zu den JSON-Zahlen passen.

`--longturn-bench [Start] [Max]` skaliert die Ticks (1000, 2000, 4000, ...),
verdoppelt bis zur Obergrenze und stoppt bei Bruch oder Loop. Jede Stufe traegt
Buerger, Staetten, Regionen und Raeume; der Verifier prueft sieben Stufen bis
64000 Ticks.

## Vorbilder

**Dwarf Fortress Legends** erzeugt Geschichte als Protokoll einer
Nullspieler-Simulation: Zivilisationen, Staetten, Bevoelkerungen, Kriege und
Figuren ueber Jahrhunderte, sichtbar als Karte plus Zeitleiste. **Songs of
Syx** gibt dem Spieler eine Region; die Weltkarte hat Nachbarregionen, Besitz,
Steuern, Fraktionen und ein Weltlog, und die anderen Fraktionen laufen nach
der Platzierung weiter. Unser Lauf uebernimmt Regionsebene und Jahreschritt,
nicht die Figurenbiografie: zwoelf Regionen, Besitz, Bevoelkerung, jaehrliche
Module und eine Karte in derselben Ansicht.
