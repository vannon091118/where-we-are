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
| Geschichtsplätze | 12, jüngstes zuerst | `SIMCORE_HISTORY_SLOTS` |
| Garnison | `3 + Bevölkerung / 60`, höchstens 12 | `world_simulate_history` |
| Anspruchskosten | `10 + 2 × Garnison` Steine | `region_claim_stone_cost` |

Ereignisarten der Vorgeschichte: Gründung, Krieg, Zerfall, Abtretung, Ankunft (`simcore_history_kind_t`). Die Liste endet immer mit der Ankunft des Spielers.

## Determinismus

Alles ist reine Rechnung aus dem Seed über `world_pick(seed, index, salt)` — kein Zufallsstrom, kein Fortschreiben einer Zufallszahl. Dieselbe Saat ergibt dieselbe Geschichte, dieselben Grenzen und dieselbe Startregion, vor und nach einem Neuladen. Gespeichert wird nur, welche Regionen die Siedlung beansprucht hat; Geografie und Vorgeschichte werden beim Laden aus dem Seed neu erzeugt (`world_persistence.c`).

## Darstellung

Die Weltkarte zeigt das Ergebnis, nicht die Rechnung: Geländekachel je Region, Kontrollfarbe je Macht (Krone rot, Hafen grün, Mark violett, eigene Siedlung orange, freies Land ohne Rahmen), Siedlungssymbole nach Anzahl, Karawanen aus dem Tick, Ereignisse aus dem Kalender, Namen mit Einwohnerzahl. Die Vorgeschichte steht als Liste neben der Karte, die Legende zählt die Regionen je Macht. Vorbild für den Blick ist die Weltkarte der Steam-Fassung von Dwarf Fortress: Biome als Fläche, Grenzen als farbige Linie, Städte als kleine Symbole, dazu eine schmale Leiste mit Jahren und Mächten.

## Abgrenzung

Individuen werden in diesen Jahren nicht fortgeschrieben; die Vorgeschichte rechnet Bevölkerungen und Herrschaft, keine Biografien. Die Startleute der Siedlung kommen aus `content/start-state.json` und dem Kern, nicht aus der Kohortenverteilung. „Vollständig simuliert“ meint hier: kausal aus dem Seed gespielt, nicht jeden Menschen jeden Tick gerechnet.
