# M5-Beleg: Arbeit, Platzierung, Räume, Panels und Dachordnung

Stand 30.11.2026. Dieser Beleg beschreibt M5.0 bis M5.5 im echten Raylib-Host.
M5.0 bis M5.5 sind belegt; der Live-Teil von M5.3 ist nach dem Kern-Fix grün.
Grundlage sind D-71, D-75, D-76 und D-79. Die fachlichen Grenzen stehen am
Ende; sie werden nicht als erledigt ausgegeben.

## Prüflauf

```bash
export PATH="$PWD/tools/w64devkit/bin:$PATH"
make -C cpp-core test
make -C host
./host/build/where-we-are-host.exe --m51-check
./host/build/where-we-are-host.exe --m52-check
python scripts/verify_m5.py
python scripts/verify_roof_lod.py
python scripts/verify_roof_negative.py --negative first
python scripts/verify_roof_negative.py --negative eave
python scripts/verify_m50.py
python scripts/preflight.py
```

Ergebnis am 30.11.2026:

- `make -C cpp-core test`: grün, 0 fehlgeschlagen (Zahl und Stand: [task-status](../09-planning/task-status.md)).
- `make -C host`: Exit 0.
- `--m51-check` und `--m52-check`: Exit 0, Belege und Bildmatrix geschrieben.
- `scripts/verify_m5.py`: **PASS** fuer M5.1 bis M5.5 einschliesslich der
  M5.3-Dachokklusion; das verbleibende
  M5.2-Gate prueft weiter Raeume, Kosten, Fehlerfaelle und Bildmatrix.
- `scripts/verify_roof_lod.py`: **PASS** fuer die Dachokklusion, die
  First-/Traufenflächen und die aktuellen M6-LOD-Stufen 20/45/100/450. Die
  Probe liest dieselbe Agentenposition fuer Probe und Zeichnung; sie ergaenzt
  den M5-Verifier.
- `scripts/verify_roof_negative.py --negative first` und `--negative eave`:
  **NEGATIV PASS**, jeweils mit erkanntem Fehler nach dem Entfernen der
  First- beziehungsweise Traufenflächen.
- `scripts/verify_m50.py`: **PASS**.
- `scripts/preflight.py`: **PASS**, keine Blockaden; `config/loc-limits.json`
  wurde für diesen Lauf nicht neu kalibriert.
- `scripts/verify_m6.py`: **PASS** (M6 bleibt unberuehrt).

## M5.0 — Live-Loop und HUD

`--world-live` tickt den Kern über den Akkumulator aus `host/session.c`. Der
feste Lauf `host/m5_live_commands.txt` (`tick 144`, `work 1 4`, `tick 50`) endet
nach 194 Ticks auf demselben Hash wie `simcore_cli`:

```text
Start  bea0b0df36133d2e54a9effa9a385405722c3ee456b652c90cbce71e086dbbd2
Ende   653e9536525447d53bb0d8b51923ebdb304fbf5365c9bcf67706eaf84ef719df
```

Kamera, Zoom und Auswahl ändern den Hash nicht; `verify_m50.py` prüft Host-Lauf,
CLI-Vergleich und Hashneutralität. Daten:
[m5-live-tick.json](../09-planning/bilder/m5-live-tick.json).

## M5.1 — Arbeit am Weltklick

Der sichtbare Klickpfad ist Person 2 → Werkzeug „Arbeit“ → Stätte 4. Der Host
sendet `SIMCORE_CMD_ASSIGN_WORK(2, 4)`; Person 2 wechselt von Arbeitsplatz 0
auf 4. Es gibt keinen lokalen Arbeitsstätten-Filter mehr: Zuerst wird Stätte 1
angeklickt, der Kern lehnt mit `-18` (`SIMCORE_ERR_NO_WORKPLACE`) ab, die
Meldung lautet „Kern: Site bietet keine Arbeit“, und der Hash bleibt gleich.
Danach folgt die gültige Zuweisung.

```text
Ungültige Arbeit: Status -18, sichtbare Meldung, Hash unverändert
Hash nach der gültigen Zuweisung
267a11f7c9b5a56a6ff4ba85fc7113ae107cfcc5e54bea24aa647b92036e2f55
```

Der Site-Span kommt aus der neuen Kern-View `simcore_get_site_span`, nicht aus
Sprite-Maßen: Stätte 4 meldet 1×1. Bilder:
[m5-live-work-480x270.png](../09-planning/bilder/m5-live-work-480x270.png),
[960x540](../09-planning/bilder/m5-live-work-960x540.png),
[1920x1080](../09-planning/bilder/m5-live-work-1920x1080.png). Daten:
[m5-live-work.json](../09-planning/bilder/m5-live-work.json).

## M5.2/M5.3 — Freie Platzierung, Kosten und Räume

Der Bau-Ghost und die Kosten kommen aus `simcore_plan_room`; gebaut wird über
`SIMCORE_CMD_BUILD_ROOM`. Drei Kern-Raumtypen liegen auf drei freien Feldern:

| ID | Typ | Feld | Belegung erneut geplant |
|---|---|---|---|
| 1 | Haus | 63/39 | `-15` belegt |
| 2 | Feld | 66/38 | `-15` belegt |
| 3 | Werkstatt | 65/42 | `-15` belegt |

Die Kosten werden aus dem Kern gebucht: Ast 60 → 49, Stein 80 → 73. Der
Trockenlauf auf demselben Feld liefert für alle drei Typen
`SIMCORE_ERR_ROOM_BLOCKED` (`-15`); der Host führt keine zweite Belegungsregel.

```text
Hash nach drei Bauten
da86f357a12694592fa05a79b83c9b21dc3f5316c4eee5e7aa1058bbd01939bc
```

Räume werden aus `simcore_get_room` gezeichnet: Boden, Wände und Tür sind
sichtbar; bei Zoom ≤ 55 % liegt ein solides Dach darüber. Die Zeichenreihenfolge
ist Grundriss → Figuren → Dächer. Im Fern-LOD werden Figuren unter einem Dach
nicht gezeichnet; `--m52-check` misst **eine unterdrückte Figur** im Haus. Eine
Pixelprobe auf derselben Weltposition liefert im 50-%-Dachbild
`[230,210,160]` (Dach) und im 100-%-Kontrollbild `[140,74,50]` (Figur); die
Probe ist damit getrennt. `roofsAfterActors` ist im Beleg wahr. Die
Dach-/LOD-Abnahme liest die beiden Messpunkte zusätzlich direkt aus den PNGs
und vergleicht sie mit den Belegwerten; sie verlässt sich nicht nur auf das
JSON.

Der Live-Teil von M5.3 ist **PASS**. Die Ursache war eine falsche Beobachtung
und eine zu grobe Kernregel: `host/m52_live.c` fragte die Arbeitsplatzposition
ab, während die Zeichnung die `simcore_get_agent`-Position verwendet; außerdem
blockierte `world->occupied` jede Bewegung auf einer Raumzelle. Der Kern trennt
jetzt Bau-Sperre und Begehbarkeit: Innenraum und Südtür von Haus, Werkstatt und
Lager sind begehbar, die Außenwände bleiben es nicht; ein Weg ist begehbar, ein
Acker bleibt gesperrt. Ein Bewohner in `IDLE` bleibt an seiner Heimatzelle. Die Dachpruefung laeuft wieder im M5-Verifier `scripts/verify_m5.py` und
zusaetzlich als eigene `scripts/verify_roof_lod.py`-Abnahme; beide lesen dieselbe
Agentenposition wie die Zeichnung, die Zusatzabnahme bindet die aktuellen M6-LOD-Stufen ein.
`suppressed: 1`, `available: true` und `different: true` sind belegt. Keine
Assertion wurde entfernt oder geweitet.

Bilder bei 100 %: [480×270](../09-planning/bilder/m5-live-build-480x270.png),
[960×540](../09-planning/bilder/m5-live-build-960x540.png),
[1920×1080](../09-planning/bilder/m5-live-build-1920x1080.png). Dach-Ansicht bei
50 %: [480×270](../09-planning/bilder/m5-live-roof-50-480x270.png),
[960×540](../09-planning/bilder/m5-live-roof-50-960x540.png),
[1920×1080](../09-planning/bilder/m5-live-roof-50-1920x1080.png). Daten:
[m5-live-build.json](../09-planning/bilder/m5-live-build.json).

## First und Traufe im Dachbild

Die Dachansicht zeigt die Konstruktion bei 50 % für Wohnung und Werkstatt als
Satteldach: First auf der Mittellinie, Traufe an beiden Längsseiten. Der
M5.2-Beleg baut Feld, Wohnung und Werkstatt; das Lager wird im selben Stilpfad
als Pultdach mit einer Traufe an Süd- beziehungsweise Ostseite abgeleitet und
ist nicht Teil dieses drei Räume umfassenden Bildbelegs. Die Flächen werden aus
den Kern-Raum-Views abgeleitet, nicht im Host geraten.

- [Dachbild 960×540](../09-planning/bilder/m5-live-roof-50-960x540.png),
  [1920×1080](../09-planning/bilder/m5-live-roof-50-1920x1080.png) und
  [480×270](../09-planning/bilder/m5-live-roof-50-480x270.png); Dateigrößen
  rund 72 KiB, 130 KiB und 50 KiB.
- [Markierte Fassung 960×540](../09-planning/bilder/m5-live-roof-construction-marked-960x540.png)
  (38 KiB): Rot umrandet sind `firstRects`, Cyan umrandet `eaveRects` aus dem
  Beleg. Die Markierung ist aus dem echten Engine-Bild abgeleitet, kein Mock.
- `roofConstruction` in [m5-live-build.json](../09-planning/bilder/m5-live-build.json)
  nennt für jede Fläche Bildrechteck und erwartete Pixelfarbe. Der Verifier
  zählt die Farbpixel in genau diesen Rechtecken; fehlt ein Eintrag, ist die
  Liste zu kurz oder unterschreitet die Pixelzahl die Schwelle, endet der Lauf
  mit **FAIL** und Exit 1.
- Die negative Probe entfernt `firstRects` beziehungsweise `eaveRects` im
  geladenen Bild und ruft dieselbe Prüfung erneut auf. Ausgabe der
  durchgeführten Läufe: `NEGATIV PASS: first-Rechtecke entfernt, 2 Fehler
  erkannt` und `NEGATIV PASS: eave-Rechtecke entfernt, 4 Fehler erkannt`.

Die First-/Traufenprüfung ist Teil von `check_roof()` und damit auch im
M5-Verifier aktiv. Der M5.1-Hash bleibt unverändert
`267a11f7c9b5a56a6ff4ba85fc7113ae107cfcc5e54bea24aa647b92036e2f55`.

## M5.4 — Inspektor und Panels

Der Live-Host zeigt Tag, Bürgerzahl, Lagerbestand, Versorgungslage und
Ereigniszahl aus Kern-Views. Die Werkzeugleiste bietet Arbeit, Bauen und die drei
Raumtypen; Escape und Rechtsklick brechen den Bau ab. Der Inspektor liest für
Personen, Stätten und Räume die Kernwerte, darunter die echte Raumgröße und den
Site-Span aus `simcore_get_site_span`.

`host/live_panels.c` ergänzt zwei Panels:

- **Ereignisse** (Taste E): liest `simcore_get_event_count` und
  `simcore_get_event`. Der M5.1-Hauptlauf bleibt fuer den stabilen Hash bei
  Tick 0 (0 Ereignisse); der Ereignisbeleg tickt eine getrennte Kernwelt bis
  Tick 288. Dort liefert der Kern ein echtes Ereignis (Art 3, Region 1), das
  Panel zeigt „Tick 288 · Art 3“. Die Werte stehen als `eventTick`,
  `eventKind` und `eventRegion` in `m5-live-work.json`. `scripts/verify_m5.py`
  prüft zusätzlich das gerenderte Bild: geschlossene Panelfläche und
  mindestens `Fläche/2000` `C_TEXT`-Pixel (im aktuellen Beleg über 2000); ein
  leeres Panel besteht damit nicht.
- **Rezepte** (Taste R, Hoch/Runter, Enter): liest
  `simcore_get_recipe_count`, `simcore_get_recipe_id` und `simcore_get_recipe`.
  Die Auswahl sendet `SIMCORE_CMD_ASSIGN_RECIPE`; im Beleg sind 4 Rezepte
  sichtbar, Rezept `#10` ist frei und wird erfolgreich zugewiesen
  (`status 0`, Meldung „Person 2: Rezept #10“). Gesperrte Rezepte und
  Kernfehler werden sichtbar gemeldet.

Bilder: [Rezeptpanel](../09-planning/bilder/m5-live-panels-1920x1080.png),
[Ereignispanel](../09-planning/bilder/m5-live-events-1920x1080.png).

## M5.5 — Verifier und Bildmatrix

`scripts/verify_m5.py` startet die M5.1- und M5.2-Belegläufe und prüft die
verbleibenden M5-Gates fail-closed:

1. M5.1: Person 2, Klickpfad, Arbeitsplatz 0 → 4, Site-Span 1×1, sichtbarer
   Kernfehler `-18` mit unverändertem Hash.
2. M5.2: drei Räume mit Typ und Feld, gebuchte Kosten, `-15` auf belegten
   Feldern und die Bau-Bildmatrix.
3. M5.4: Ereignis- und Rezeptpanel, ein echtes Ereignis bei Tick 288
   (Art 3, Region 1), vier Rezepte, erfolgreiche Zuweisung `#10`; das
   Ereignisbild muss eine geschlossene Panelfläche und mindestens
   `Fläche/2000` Textpixel der Ereigniszeile enthalten.
4. M5.3 und Bildmatrix: Dachreihenfolge, unterdrückte Figur und getrennte
   Dach-/Akteurpixel aus den PNGs; Arbeit und Bau exakt **480×270, 960×540 und 1920×1080**; jede Datei wird über ihre PNG-Dimension geprüft.

`scripts/verify_m5.py` prüft die M5.3-Dachokklusion jetzt wieder im M5-Gate:
Dachreihenfolge, unterdrückte Figur und getrennte Dach-/Akteurpixel direkt
aus den PNGs. `scripts/verify_roof_lod.py` führt dieselbe Dachprüfung
zusätzlich mit den aktuellen M6-LOD-Stufen 20/45/100/450 und deren
LOD-Zählern. Damit bleibt die Abdeckung im M5-Gate und in der getrennten Dach-/LOD-Abnahme erhalten.

Die Verifier führen keine zweite Simulation und keine UI-Regel ein. Die
Matrix entsteht aus dem echten Raylib-Canvas; unter Windows wird der
DPI-Framebuffer auf den links unten liegenden 1:1-Canvas zugeschnitten, nicht
verzerrt.

## Alternative geprueft

Eine stabile, gespeicherte Heimatposition je Buerger wurde als Ersatz fuer
den M5.3-Fix geprueft und mit **D-80 ABGELEHNT**. Sie aendert die
Walkability-Regel nicht: Ohne `world_room_cell_walkable` bleiben Innenraum
und Tuer gesperrt; mit ihr ist sie fuer M5.3 redundant. Ein kanonisches Feld
wuerde zudem Save-Version und Hashes anfassen, mindestens den gepinnten
M5.2-Hash. Die vollstaendige Begruendung und die Save-/Hash-Folgen stehen in
[der Alternativen-Analyse](m5-home-position-alternative.md).

## Grenzen

- **Dachkonstruktion:** Bei Zoom ≤ 55 % liegt das Dach solide über dem Raum;
  First und Traufe sind für Wohnung und Werkstatt im M5.2-Bild belegt. Das
  Lager nutzt denselben Stilpfad als Pultdach, liegt aber nicht im
  Drei-Raum-Beleg. Dachgauben und eine darüber hinausgehende Dachgeometrie
  bleiben ausserhalb dieses Schnitts. Die Anforderung „Figur zuerst, Dach
  danach; im Fern-LOD solid“ ist belegt.
- **Ereignispanel:** Es liest den echten Kernzustand. Der M5.1-Hauptlauf zeigt
  bei Tick 0 keine Ereignisse; der getrennte Ereignisbeleg zeigt das erste
  Kernereignis bei Tick 288. Eine Filterung oder ein Ereignisverlauf ist nicht
  Teil von M5.
- **Rezeptauswahl:** Sie liest alle vom M5-Host angemeldeten Rezepte (4) und
  weist sie über den Kern zu. Die M3.4-Rezeptkataloge sind ein separater
  Host-Pfad und nicht in diesen Live-Lauf gemischt.
- **Kein SaveStore in M5, kein Touch, kein Browser-/Android-Build.** Der
  Desktop-SaveStore ist separat in Phase 6 belegt
  ([save-store-check.json](../09-planning/bilder/save-store-check.json)); M5
  selbst bleibt beim Weltbild. Touch und Plattform-Builds bleiben eigene Gates.
- `host/actions.c` bleibt der historische, nicht gebaute M3.3-Pfad; die
  Live-Pfade liegen in `host/live_actions.c`, `host/live_build.c`,
  `host/live_draw.c`, `host/live_panels.c`, `host/world_rooms_view.c`,
  `host/world_hud.c` und `host/m5_capture.c`.
