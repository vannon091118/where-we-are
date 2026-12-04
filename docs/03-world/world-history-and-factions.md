# Vorgeschichte und Fraktionen

Vorbild ist die Weltgenerierung von Dwarf Fortress: Zuerst entsteht Geografie, dann werden Zivilisationen gesetzt, danach laufen Jahre, in denen Städte wachsen, Kriege Gebiete verschieben und Reiche zerfallen. Was der Spieler vorfindet, ist das Ergebnis dieser Jahre. Die Startlage ist gespielt, nicht gewürfelt.

Belege für das Vorbild: [World generation](https://dwarffortresswiki.org/index.php/World_generation) (Geschichtslänge, Zivilisationen, Stätten), [Advanced world generation](https://dwarffortresswiki.org/Advanced_world_generation) (Reihenfolge der Phasen, `END_YEAR`, Bevölkerungsobergrenze) und das Interview [The Making of Dwarf Fortress](https://www.gamedeveloper.com/design/interview-the-making-of-dwarf-fortress) (Biome entstehen aus Höhe, Temperatur, Regen und Abfluss, nicht aus gemalten Flecken).

## Ablauf im Kern

`simcore/src/world_history.c`, aufgerufen am Ende von `world_generate_regions`:

1. **Gelände.** Zwölf Regionen (4 × 3) bekommen aus dem Seed Klima, Geländeart und Reichtümer. Das ist Geografie, keine Geschichte.
2. **Völker setzen.** Drei Mächte — Krone, Hafen, Mark — wählen ihre Kernregion nach Ertrag, mit Abstand zueinander. Bergregionen scheiden aus.
3. **Jahre laufen.** `SIMCORE_HISTORY_YEARS` = 60 Jahre, jedes Jahr für jede Region eines Volkes:
   - **Wachstum** bis zur Tragfähigkeit des Geländes (`90 + 2 × Nahrung + Geländebonus`), darüber Schwund.
   - **Städte** wachsen mit der Bevölkerung: ein bis vier Siedlungen je Region.
   - **Landnahme**: stößt ein Volk an seine Tragfähigkeit, gründet es im freien Nachbarland eine Tochtersiedlung.
   - **Krieg** an Grenzen zweier Völker: Bevölkerungsverluste, ein deutlich stärkerer Angreifer nimmt das Land.
   - **Zerfall**: unter 40 Menschen trägt eine Region keine Herrschaft mehr und wird frei.
4. **Ausgleich.** Kein Volk verschwindet, keines schluckt die Karte: jedes hält am Ende 2 bis 6 Regionen. Fehlt Land, tritt das größte Reich eine Randregion ab.
5. **Ankunft.** Die Siedlung des Spielers entsteht in freiem Land, das an mindestens zwei Mächte grenzt; gibt es keines, an der schwächsten Grenze. Damit sind Handel, Krieg und Expansion vom ersten Tag an möglich.

## Zahlen und Verträge

| Größe | Wert | Ort |
|---|---|---|
| Regionen | 12 (4 × 3) | `SIMCORE_MAX_REGIONS` |
| Jahre Vorgeschichte | 60 | `SIMCORE_HISTORY_YEARS` |
| Mächte | Krone, Hafen, Mark | `simcore_faction_t` |
| Regionen je Macht am Start | 2 bis 6 | `balance_powers` |
| Geschichtsplätze | 2048, jüngstes zuerst | `SIMCORE_HISTORY_SLOTS` |
| Geschichtsblock im Save | RGN4, 2048 Zeilen; RGN3/RGN2/RGN mit weniger Feldern laden weiter | `world_save_internal.h` |
| Garnison | `3 + Bevölkerung / 60`, höchstens 12 | `world_simulate_history` |
| Anspruchskosten | `10 + 2 × Garnison` Steine | `region_claim_stone_cost` |
| Trockenheit | 0–99 aus dem Seed, eine Region zusätzlich `+1400` (Meteor) | `world_lt_aridity_seed` |
| Trockenheitsfluss | 1/8 des Gefälles je Jahr zum Nachbarn, Summe konstant | `world_lt_aridity_transport` |

Ereignisarten: Gründung, Krieg, Zerfall, Abtretung, Ankunft, Bevölkerungskrise (`simcore_history_kind_t`). Die Vorgeschichte endet immer mit der Ankunft des Spielers.

## Trockenheit

Eine Region trägt `aridity` als Zustand. Der Startwert ist
`world_pick(seed, region, 250) % 100`; eine Region startet zusätzlich mit dem
Meteor (`+1400`). Das ist kein Ereignis und kein Marker, sondern der
Anfangswert des Landes; `terrain` und `climate` bleiben einmalig gesetzt und
sind nicht der Kanal.

Jedes Jahr in `world_lt_weather` gibt eine Region ein Achtel ihres Gefälles an
den rechten und unteren Nachbarn ab. Der Abgang ist der Zugang, ganzzahlig und
paarweise; die Summe über die Welt bleibt gleich. Trockenheit verschiebt sich,
sie wächst nicht.

Gelesen wird der Zustand in `world_terrain_capacity`: `aridity / 8` geht von der
Tragfähigkeit ab, gedeckelt bei 120. Über `world_lt_capacity` wirkt das auf
Bevölkerung, Hunger, Abwanderung und `world_history_balance`. Im Save steht die
Trockenheit je Region (RGN4, 52 Byte je Region, Save-Version 16); ältere Saves
laden weiter und setzen sie aus dem Seed. Belegt in `cpp-core/tests/test_aridity.c`.

## Jahres der Vorgeschichte

Die Vorgeschichte zählt rückwärts von Jahr 0: ihre Jahre laufen von −60 bis −1,
die Ankunft des Spielers steht auf −1, das erste gespielte Jahr ist 1. Ohne
diese Trennung trügen Vorgeschichte und gespielter Lauf dieselben Zahlen, und
die Liste wäre nicht eindeutig. `simcore_get_history_year` nennt deshalb −1:
das letzte Jahr vor dem Spielstart.

## Chronik des gespielten Laufs

Der Jahreslauf (`simcore_longterm_run`, ein Aufruf je Jahr) schreibt selbst in
die Geschichte, in `simcore/src/world_longterm_history.c`. Eine Zeile entsteht
nur aus dem, was das Jahr an den Regionen wirklich verändert hat:

| Zeile | Auslöser im Zustand |
|---|---|
| Gründung | Siedlungszahl einer Region ist gegenüber dem Jahresanfang gestiegen |
| Krieg | Herrschaftswechsel zwischen zwei Völkern, oder der Ledger bucht Bevölkerungsverlust mit Ursache Krieg |
| Abtretung | Herrschaftswechsel von einem Volk zu freiem Land |
| Ankunft | freies Land kommt unter Herrschaft |
| Bevölkerungskrise | der Ledger bucht Bevölkerungsverlust mit Ursache Seuche oder Unglück |

Die Quelle ist der Regionszustand vor und nach dem Jahr plus der Ledger, der
jede Bevölkerungsänderung ihrer Ursache zuordnet. Es gibt kein Ereignisskript,
keinen zweiten Zähler und keine Zeile ohne Zustandsänderung. Ein ruhiges Jahr
schreibt nichts; ein Lauf über 300 Jahre kam mit Seed 31 auf 244 Zeilen
(Start 24). Zahl und Messaufbau: [newworld-messung](../08-validation/newworld-messung.md).

Die Zeilen sind Weltzustand: sie stehen im Save (Block RGN4), überleben das
Laden und gehen in den Zustands-Hash ein wie Regionen und Bevölkerung. Ist der
Platz voll, fällt die älteste Zeile heraus; die Liste bleibt nach Jahren
absteigend sortiert. Ein Save aus der Zeit davor (RGN2 mit zwölf Zeilen) lädt
weiter und liefert genau diese zwölf Zeilen; `cpp-core/tests/test_world_save_legacy.c`
baut den Altblock Byte für Byte und prüft Jahr, Anzahl und Inhalt, mit zwei
Gegenproben: dreizehn Zeilen sind ungültig, und eine Änderung im Altblock muss
im geladenen Zustand ankommen.

Im Host ist die Chronik sichtbar: `host/history_panel.c` zeichnet unten links
„CHRONIK Jahr … N Zeilen“ und die sechs jüngsten Einträge mit Jahr, Art, Region
und Fraktion aus `simcore_get_history`. Es gibt dort keinen zweiten Zähler; der
Frame-Beleg führt dieselben Zeilen als JSON. Beleg: Frame-Lauf vom 04.12.2026,
Jahr 300, 218 Zeilen — dieselbe Zahl, die `newworld 20261128 300` im Kern
ausgibt.

## Determinismus

Alles ist reine Rechnung aus dem Seed über `world_pick(seed, index, salt)` — kein Zufallsstrom, kein Fortschreiben einer Zufallszahl. Dieselbe Saat ergibt dieselbe Geschichte, dieselben Grenzen und dieselbe Startregion, vor und nach einem Neuladen. Gespeichert wird nur, welche Regionen die Siedlung beansprucht hat; Geografie und Vorgeschichte werden beim Laden aus dem Seed neu erzeugt (`world_persistence.c`).

## Darstellung

Die Weltkarte zeigt das Ergebnis, nicht die Rechnung: Geländekachel je Region, Kontrollfarbe je Macht (Krone rot, Hafen grün, Mark violett, eigene Siedlung orange, freies Land ohne Rahmen), Siedlungssymbole nach Anzahl, Karawanen aus dem Tick, Ereignisse aus dem Kalender, Namen mit Einwohnerzahl. Die Vorgeschichte steht als Liste neben der Karte, die Legende zählt die Regionen je Macht. Vorbild für den Blick ist die Weltkarte der Steam-Fassung von Dwarf Fortress: Biome als Fläche, Grenzen als farbige Linie, Städte als kleine Symbole, dazu eine schmale Leiste mit Jahren und Mächten.

## Abgrenzung

Individuen werden in diesen Jahren nicht fortgeschrieben; die Vorgeschichte rechnet Bevölkerungen und Herrschaft, keine Biografien. Die Startleute der Siedlung kommen aus `content/start-state.json` und dem Kern, nicht aus der Kohortenverteilung. „Vollständig simuliert“ meint hier: kausal aus dem Seed gespielt, nicht jeden Menschen jeden Tick gerechnet.
