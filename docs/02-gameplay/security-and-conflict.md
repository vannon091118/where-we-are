# Sicherheit und Konflikt

Bedrohung entsteht aus Mangel, Grenze und bewaffneter Gruppe, nicht aus einem Zufallsereignis ohne Ort. Ein Verband hat Leute, Vorrat und einen Weg. Eine Schlacht verbraucht Leute und Güter am Ort der Front.

Institutionen wachsen aus Gebäuden, Personal und Zuwendung. Ohne Wache gibt es keine Wache, auch wenn die Oberfläche einen Knopf anbietet. Der Knopf stellt einen Auftrag, keinen Soldaten.

Commands und Events stehen im Katalog, inklusive `DeclareWar` als Befehl und `WarDeclared` als Tatsache. Der Befehl ist nicht schon der Krieg.

## Expansion und Stagnation

Expansion ist eine Handlung — ein Anspruch auf eine Nachbarregion (`simcore_claim_region`) — und erzeugt danach zwei Drücke, die der Kern als reine Lesart liefert (`simcore_get_pressure`). Es gibt keinen zweiten Speicher: beide Drücke sind aus Regionen, Bürgern, Tag und Lager abgeleitet.

- **Expansionsdruck aus Reichweite.** Die Garnison aller angrenzenden Mächte (`threat`) steht gegen die eigene Verteidigung (`defense = citizens + 2 × claims`). Jede eigene Region bringt neue Nachbarn und damit mehr Bedrohung — wer überzieht, wird überdehnt. Stufen: 1 ab 200 %, 2 ab 300 % von `defense`, sonst 0 ohne eigene Region.
- **Stagnationsdruck aus Zurückbleiben.** `idle_days = day − 2 × claims` zählt die Tage ohne neue Region; Stufen bei 3, 6 und 9 Tagen, 0 ohne offene Nachbarn. Zurückbleiben hat einen Preis: Die Garnison jeder Macht wächst mit dem Tag (`+1 je 6 Tage, höchstens +8`), Ansprüche werden teurer (`CLAIM_STONE_BASE + CLAIM_STONE_PER_GARRISON × Garnison`) und ab zu starker Garnison unmöglich (`SIMCORE_ERR_REGION_TOO_STRONG`, -13).
- **Versorgung.** Jede eigene Region kostet eine Tagesration zusätzlich (`supply_milli = claims × Ration`); die Tagesration im Lager wächst entsprechend.

Beide Drücke eskalieren in Stufen 0–3 wie die Vorratslage und beenden nie das Spiel.

## Eroberung: das einzige Spielende

Der Ring um die Heimat schließt sich, wenn die Siedlung ihn nicht mehr hält: mindestens eine eigene Region, mindestens ein Bewohner, Heimat noch in eigener Hand und `threat ≥ 3 × defense`. Dann geht die Heimatregion an die stärkste angrenzende Macht (bei Gleichstand entscheidet die feste Nachbarreihenfolge), und `simcore_get_status` meldet `1`.

Das Spielende wird aus dem Regionszustand gelesen, nicht gespeichert: `world_regions` merkt sich, wem die Heimat gehört, und `world_persistence` stellt beim Laden **alle** Besitzverhältnisse wieder her — auch eine verlorene Heimat. Eine leere Siedlung ist niemandem zu nehmen: Ohne Bewohner greift keine Eroberung, der Tod bleibt damit ein Zustand.

Der Weg dorthin ist erreichbar, nicht wahrscheinlich: Wer eine Region hält und den wachsenden Garnisonen nichts entgegensetzt, verliert die Heimat nach Tagen, nicht nach Stunden. Ohne eigene Region greift niemand an, gleich wie lange die Siedlung steht.
