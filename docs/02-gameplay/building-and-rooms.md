# Bauen und Räume

Räume sind Rechtecke auf dem Bauraster der Region. Der Kern belegt Felder, prüft
Grenzen und bezahlt aus dem Lager; die Seite wählt die Bauart, rastet auf das
Raster ein und zeichnet die Kacheln. Es gibt keine zweite Wahrheit: was steht,
steht im Kern und im Befehlsstrom.

## Raster und Maße

Die Region ist `128 × 80` Felder groß (`SIMCORE_REGION_FIELD_COLS/ROWS`); die Grenzen meldet der Kern im Zustand (`region.cols/rows`). Ein Raum
hat eine feste Spanne in Feldern, keine freie Größe.

| Raum | Kennung | Felder | Zweig | Bruchstein |
|---|---|---|---|---|
| Wohnraum | `house` (0) | 3 × 3 | 4 | 3 |
| Acker | `field` (1) | 4 × 4 | 2 | – |
| Werkstatt | `workshop` (2) | 4 × 3 | 5 | 4 |
| Lager | `storage` (3) | 3 × 3 | 3 | 2 |
| Weg | `road` (4) | 1 × 1 | 1 | – |

Die Zahlen stehen im Kern (`simcore/src/world_rooms.c`); `content/rooms.json`
trägt nur Kennung und Anzeigename. Der Kern setzt sie durch, die Anzeige liest sie
über `/api/meta` aus `simcore_get_room_type` — nicht aus einer eigenen Tabelle.
Startbestand im Lager: 60 Zweige und 80 Bruchstein (`content/site-instances.json`),
genug für einen ersten Komplex aus Haus, Werkstatt, Lager, Acker und Wegen.

## Befehl

```
build <roomId> <type> <col> <row>
```

- `roomId` ist eindeutig und aufsteigend; die Seite nimmt die höchste vergebene
  Kennung plus eins.
- `col`/`row` ist die linke obere Ecke des Rechtecks.
- Bezahlt wird aus der ersten Vorratssite (`store_tent`). Fehlt sie, scheitert
  der Bau mit `-8`.

## Antworten des Kerns

| Status | Bedeutung |
|---|---|
| `0` | Raum steht, Kosten sind gebucht, Felder sind belegt |
| `-1` | Raumart, Kennung oder Koordinate ungültig |
| `-6` | Im Lager fehlt Material |
| `-8` | Kein Lager vorhanden |
| `-14` | Diese Raumkennung ist schon vergeben |
| `-15` | Feld belegt oder außerhalb der Region |
| `-16` | 48 Räume sind das Maß (`SIMCORE_MAX_ROOMS`) |

Ein abgelehnter Bau ändert nichts: die Prüfungen laufen vor der ersten Buchung,
und die Seite nimmt den Befehl aus dem Speicherstrom zurück.

## Belegung

Die Belegung ist ein Feldgitter im Kern (`occupied[row][col]`). Sie wird **aus den
Räumen abgeleitet** und nicht gespeichert: nach dem Laden entsteht sie neu aus den
geladenen Rechtecken. Zwei Räume können sich deshalb nie überlappen, auch nicht
nach einem Save/Load.

Die Seite prüft vor dem Klick zusätzlich das Gelände (Wasser, Fels, Wald) — das
kennt nur die Darstellung, nicht der Kern. Diese Vorprüfung erspart einen
abgelehnten Befehl, sie ersetzt ihn nicht.

## Begehbare Innenraeume

Die Belegung ist eine **Bau-Sperre**, keine pauschale Lauf-Sperre. Ein Haus,
eine Werkstatt und ein Lager sind für die Wegfindung begehbare Orte: Die
Innenfläche und die südliche Tür (`col + width / 2`, `row + height - 1`) sind
frei, die Außenwände und die übrigen Randzellen bleiben blockiert. Ein Weg ist
vollständig begehbar; ein Acker bleibt als eingezäunte Fläche gesperrt. Die
Regel steht im Kern (`world_room_cell_walkable`) und gilt für die Route und die
Agentenposition; sie ändert weder die Bauprüfung noch den Hash.

Bei der Heimatsuche werden zuerst die Innenflächen der Häuser belegt. Eine
Person in der Aktion `IDLE` bleibt an ihrer Heimatzelle; Arbeit, Essen und
Ruhen haben eigene Ziele. Im M5.2-Beleg steht dadurch eine Figur im Haus,
während die Fern-LOD-Darstellung ihr Dach darüberzeichnet und die Figur unter
dem soliden Dach ausblendet.

## Trockenlauf statt geratener Regel

`simcore_plan_room(world, type, col, row, &view)` prüft eine Stelle, ohne den
Zustand anzufassen: dieselbe Funktion `room_rule()` entscheidet im Bau und im
Trockenlauf. `simcore_get_room_type(type, &view)` liefert Maße und Preis eines
Typs. Beide sind Read-Views ohne Seiteneffekt; ein Test vergleicht den Hash vor
und nach dem Trockenlauf.

Der Host gibt das Ergebnis als Zeichenraster aus:

```
rooms                     Maße und Preise je Typ
plan <Typ> <Spalte> <Zeile>   ein Feld
plans <Typ>               das ganze Raster, eine Zeile je Reihe
```

| Zeichen | Bedeutung |
|---|---|
| `.` | baubar |
| `o` | belegt oder außerhalb der Region |
| `m` | im Lager fehlt Material |
| `s` | kein Lager vorhanden |
| `?` | anderer Grund |

Die Seite holt dasselbe Raster über `POST /api/plan` (`{seed, commands, type}`)
und malt daraus die Punkte auf baubaren Feldern und den Ablehnungsgrund am Zeiger.

## Persistenz

Räume stehen seit Save-Version 6 als Block im Save; Formatversion 13 führt den Block unverändert: `room_count` im Grundblock, danach je
Raum 24 Byte (`id`, `type`, `col`, `row`, `w`, `h`). Der Speicherstrom des Spiels
ist die Befehlsliste im Browser (`zehn-tage-commands`); ein Neuladen spielt sie
gegen denselben Seed und ergibt denselben Grundriss. Beides ist geprüft: im Kern
durch `simcore_save`/`simcore_load`, in der Seite durch einen Neulade-Beleg.

## Ablauf beim Bauen

1. Bauart in der Leiste wählen (`Wohnraum`, `Acker`, `Werkstatt`, `Lager`, `Weg`).
2. Zeiger über das Raster: das Feld rastet ein, das Gerüst erscheint als Vorschau,
   die Kante ist orange (möglich) oder rot (abgelehnt), das Feld unter dem Zeiger
   trägt die Auswahlmarke.
3. Klick setzt den Raum. Die Seite schickt `build`, der Kern antwortet.
4. Die Meldung nennt Raum und verbautes Material oder den Grund der Ablehnung.
5. `Esc` legt die Bauart ab.

Der Zustand „Bauplatz" ist die Vorschau: der Kern baut sofort, das Gerüst zeigt
den Zwischenzustand vor dem Klick. Ein belegtes Feld trägt auf Wunsch die
Belegungsmarke, damit sichtbar ist, warum dort nichts entsteht.

## Darstellung

Ein Raum wird aus 16 × 16-Kacheln zusammengesetzt (`preview/lib/rooms.js`):

- Boden über die ganze Fläche: Dielen im Wohnraum und Lager, Steinplatten in der
  Werkstatt, Furchen im Acker.
- Wände als Bänder auf den **Außenkanten des ganzen Komplexes**, damit zwei Räume
  ohne Fuge aneinanderschließen. Die Südwand trägt die Tür, Ecken einen Pfeiler.
- Acker: Zaun auf dem Rand, Furchen innen.
- Weg: fester Erdebelag; der Saum wird nur dort gezeichnet, wo der Weg auf
  Gelände trifft, damit eine Wegfläche durchläuft.
- Einrichtung: Bett, Amboss, Kisten — ein Feld je Teil, innen.
- Hoheitsrand in der Kontrollfarbe der Macht, der die Region gehört, um die
  gebaute Siedlung. Nur ein Rand, die Kacheln bleiben sichtbar.

Nach einem angenommenen Bau legt die Seite den Ausschnitt auf den neuen Raum
(`centerOn` in `preview/lib/view.js`); die Karte lässt sich in jeder Ansicht mit
der Maus ziehen, und ein Zoomwechsel hält die Sichtmitte und klemmt erst danach
an die Grenzen der jeweiligen Ansicht. Der Wechsel zwischen Siedlung und
Weltkarte setzt die Standard-Sichtstufe der Zielansicht (`HOME_ZOOM`), damit
keine Stufe aus der anderen Ansicht hängen bleibt. Danach führt die Kamera nicht mehr nach,
bis ein Klick auf eine Person die Verfolgung wieder aufnimmt. Der Ausschnitt ist
reine Darstellung: er liest den Kern-Zustand und schickt keinen Befehl.

Kacheln und Regeln: [Bildsprache](../01-vision/visual-style-contract.md), Katalog:
[Asset-Pipeline](../07-engine/asset-pipeline.md).

## Prüfungen

- `cpp-core/tests/test_build.c`: Kosten, Belegung, Grenzen, doppelte Kennung,
  unbekannte Art, fehlendes Material, fehlendes Lager, Save/Load.
- `preview/checks.py`: gebauter Raum wird bezahlt, belegtes Feld nimmt keinen
  zweiten Raum, Regionsrand, fehlendes Material, Räume überleben Save/Load.
