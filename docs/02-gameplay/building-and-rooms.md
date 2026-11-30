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

## Darstellung und tatsächliche Nutzung

Räume werden in der senkrechten 90°-Draufsicht immer offen dargestellt. **Dächer werden weder im Nahbereich noch beim Herauszoomen gezeichnet.** Boden, Außenwände, Innenwände, Türen, Durchgänge und Einrichtung bleiben sichtbar. Kein Dach-LOD darf Möbel oder Bewohner verdecken.

Ein Raum ist nicht nur ein Rechteck mit Typkennung. Seine Funktion entsteht aus tatsächlicher Begehbarkeit und Einrichtung:

- Ein Eingang verbindet den Raum mit dem Wegenetz.
- Zugangsfelder und Interaktionspunkte der Möbel müssen über begehbare Flächen erreichbar sein.
- Ein Lager braucht nutzbare Lagerplätze; eine Werkstatt braucht die passenden Arbeitsobjekte.
- Inseln aus unerreichbaren Bodenfeldern machen einen Raumteil unbenutzbar.
- Bewohner müssen einen freien Interaktionsplatz erreichen, bevor sie das Möbel oder Arbeitsobjekt benutzen.

Die Raumkacheln bleiben einfache, kombinierbare Bestandteile: Boden, Wandsegment, Ecke, Tür, Möbel, Gerüst, Weg und Statusmarkierung. Es gibt kein fertiges Haus-Sprite, das die Innenwelt ersetzt.

Material, Konturen und Farben folgen dem [visuellen Stil- und Lesbarkeitsvertrag](../01-vision/visual-style-contract.md). Der bestehende JSON-Zeichnungs- und Atlas-Build bleibt die einzige Assetpipeline; neue Gebäudeformen sind zusätzliche Zeichnungen im bestehenden Schema, keine neue Rendertechnik.

## Sichtbare Bau- und Nutzungskette

Bauplanung, Materialanlieferung, Baufortschritt und fertiger Raum müssen im Weltbild unterscheidbar sein. Ein Raum wird nicht sofort als fertig eingerichtet dargestellt, wenn Material oder Bauleistung fehlen. Arbeiter erscheinen am tatsächlichen Bauplatz; angelieferte Materialien erreichen den Ort physisch. Ein abgelehnter Bau zeigt den Grund am betroffenen Feld.

Möbel und Arbeitsobjekte werden nicht als UI-Icons an den Raum geheftet, wenn sie physisch benutzt werden sollen. Sie haben eine Position, einen Footprint, Zugangsfelder und einen sichtbaren Zustand.
