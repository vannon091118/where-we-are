# M5.3-Alternative: Stabile Heimatposition je Bürger

Stand 30.11.2026. Status: **geprüft und für M5.3 abgelehnt** (D-80). Die
aktuelle Kernregel bleibt: `world_room_cell_walkable` trennt Bau-Sperre und
Begehbarkeit; die Heimat wird aus Haus und Bürger-Id abgeleitet. Diese Datei
belegt, warum eine gespeicherte Heimatposition je Bürger M5.3 nicht ohne
Regelbruch ersetzt.

## Geprüfte Alternative

Gemeint ist ein kanonisches Feld je Bürger, zum Beispiel `home_col`/`home_row`
oder `house_id`/`slot`. Es wird beim Einzug gesetzt, überlebt Save und Load und
wird von `simcore_get_agent` direkt als Ausgangspunkt gelesen. Die Alternative
wird nicht nur als Anzeigecache geprüft; ein Cache ohne Save wäre keine stabile
Heimat und würde bei einem anderen Raumzustand wieder wandern.

## Walkability

Die Begehbarkeit hängt heute nicht von einem Bürgerfeld ab:

- `simcore_walk_route` prüft Start und Ziel mit `walk_cell_blocked`
  (`simcore/src/world_walk.c`).
- `walk_cell_blocked` fragt `world_field_buildable` und
  `world_room_cell_walkable`; `simcore_citizen_t` kommt dort nicht vor.
- `world_room_cell_walkable` lässt für Haus, Werkstatt und Lager den Innenraum
  und die Südtür zu, für einen Acker nicht (`simcore/src/world_rooms.c`).
- `simcore_get_agent` ruft `agent_home` und danach `simcore_walk_route` auf.
  `agent_home` prüft die abgeleitete Zelle mit `agent_open`, einem
  Ein-Zellen-Aufruf von `simcore_walk_route` (`simcore/src/world_agents.c`).

Ein gespeichertes `home_col`/`home_row` ändert keinen dieser Schritte. Ohne die
aktuelle Raumregel bleiben Innenraum und Tür blockiert; die Route von der
Heimatzelle zur Tür oder zur Arbeit scheitert weiterhin. Würde `agent_home` den
gespeicherten Wert ohne `agent_open` zurückgeben, wäre die Figur nur scheinbar
im Haus. `simcore_get_agent` setzt bei einer fehlgeschlagenen Route
`count = 1` und liefert die Heimatzelle als einzigen Punkt. Die M5.3-Probe
würde dann „Figur unter Dach“ sehen, obwohl kein Weg zur Tür existiert. Das ist
eine zweite Wahrheit über dieselbe Welt und verstößt gegen D-64, nicht gegen
eine einzelne Host-Regel.

Damit die Alternative ohne Regelbruch funktioniert, braucht sie **dieselbe**
Walkability-Regel wie der aktuelle Fix. Dann ist sie für M5.3 redundant: Der
Zusatznutzen wäre eine persistente Wohnadresse, nicht die Behebung der
Position. Eine Sonderregel nur für gespeicherte Heimatzellen wäre ein
Regelbruch, weil dieselbe Zelle für jeden anderen Weg weiter gesperrt bliebe.

Der direkte Nachweis der aktuellen Regel steht in
`cpp-core/tests/test_agent.c`: Ein Bewohner steht auf `65/41` im Haus `64/40`
und erreicht die Tür `65/42` über eine Route mit mindestens zwei Schritten.
Der Test läuft grün durch (Zahl und Stand: [task-status](../09-planning/task-status.md)).

## Save

Die aktuelle Save-Version ist 15. Der Personenrekord ist 56 Byte groß
(`CITIZEN_RECORD_SIZE` in `simcore/src/world_save_internal.h`); er enthält
Arbeitsplatz, Rezept und die physische Arbeitskraft. Zwei zusätzliche
`int32`-Koordinaten wären 8 Byte pro Bürger:

| Fall | Rechnung | Wirkung |
|---|---|---|
| M5.2, 5 Bürger | 5 × 8 | +40 Byte, Save 67.218 → 67.258 Byte (rechnerisch aus den Formatkonstanten) |
| M6, 20 Bürger | 20 × 8 | +160 Byte |
| Obergrenze, 192 Bürger | 192 × 8 | +1.536 Byte |

Ein festes Feld im Personenrekord braucht eine neue Formatversion (16), neue
Größen- und Offsetpfade in `serialized_size_version`, `serialize_world` und
`simcore_load` sowie die Weiterlesbarkeit der Versionen 6–15 mit Heimatzelle
`0/0`. Beim Laden müsste die Heimatzelle gegen ein existierendes Haus und den
Innenraum geprüft werden; eine fremde oder außerhalb des Hauses liegende Zelle
wäre ein beschädigter Save, keine stille Null.

Ein optionaler Block wäre die hashschonendere Variante: Er wird nur geschrieben,
wenn mindestens eine Heimatzelle gesetzt ist. Dann bleiben Saves ohne Haus
bytegleich. Der Block braucht dennoch Kennung, Länge, Reihenfolge, Parser,
Größenprüfung und Load-Validierung. Auch `house_id`/`slot` statt Koordinaten
spart diese Kosten nicht, denn die Bindung ist kanonischer Zustand.

Die Lebenszyklusfrage ist unabhängig vom Format: `host/world.c` erzeugt die
Bürger vor den Räumen; `host/m52_live.c` baut Haus, Feld und Werkstatt danach.
Eine gespeicherte Heimat muss also beim Bau eines Hauses an bereits vorhandene
Bürger vergeben oder durch einen eigenen Rebinding-Schritt gesetzt werden.
`simcore_get_agent` ist eine `const`-Query und darf diese Zuweisung nicht
nebenbei nachholen. Wird die Zuweisung vergessen, steht der Bürger nach dem
Laden wieder ohne Heimat da; wird sie bei jeder Raumänderung neu berechnet, ist
sie nicht stabil. Das ist eine zusätzliche Zustandsmaschine, kein kleiner
Feldzusatz.

## Hashes

`world_compute_hash` hasht die kanonische Bytefolge aus `serialize_world`.
Jedes neue kanonische Byte ändert den Hash. Die Folgen hängen von der
Serialisierungsvariante ab:

- **Festes Feld im Personenrekord:** Jeder Save der aktuellen Version mit
  Bürgern bekommt acht zusätzliche Bytes. Damit ändern sich auch Welten ohne
  Haus; M5.0 `653e9536…`, M5.1 `267a11f7…`, M5.2 `da86f357…` und M6
  `d43fac48…` wären nicht mehr die gepinnten Hashes.
- **Optionaler Block nur bei gesetzter Heimat:** M5.0, M5.1 und M6 haben keine
  Häuser und könnten bytegleich bleiben. M5.2 baut ein Haus; sobald der
  Bewohner dort einzieht, kommt der Block in den Save und der gepinnte Hash
  `da86f357a12694592fa05a79b83c9b21dc3f5316c4eee5e7aa1058bbd01939bc` ändert
  sich. Ein neuer Hash lässt sich nicht aus der alten Bytefolge ableiten; er
  müsste durch einen echten Lauf neu belegt und die M5.2-Dokumentation neu
  gebaselined werden.

Die aktuelle Abnahme verlangt, dass M5.0, M5.1, M5.2 und M6 nicht brechen. Die
erste Variante bricht alle vier, die zweite mindestens M5.2. Eine
Hashänderung ist kein stiller Nebeneffekt, sondern eine neue Abnahmegrundlage.

## Entscheidung

**D-80: ABGELEHNT für M5.3.** Eine stabile Heimatposition je Bürger löst die
Begehbarkeit nicht; sie braucht dieselbe Raumregel wie der aktuelle Fix. Ohne
diese Regel erzeugt sie eine Figur unter Dach ohne Weg und damit eine zweite
Wahrheit. Mit dieser Regel ist sie für M5.3 redundant und kostet zusätzlich
Save-Version, Migration, Lebenszyklus und einen neuen M5.2-Hash. Der aktuelle
Ansatz bleibt die kleinste tragfähige Lösung.

Eine spätere Wohnsitz-/Haushaltslogik kann eine gespeicherte Adresse sinnvoll
machen. Sie braucht dann eine eigene Entscheidung mit Zuweisungsregel,
Rebinding beim Bau, Load-Validierung, Formatversion und ausdrücklich
aktualisierten Goldhashes. Sie wird nicht als M5.3-Fix nachgeschoben.
