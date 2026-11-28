# Weltmodell

Fünf Ebenen, keine sechste:

| Ebene | Inhalt |
|---|---|
| World | Seed, Kalender, Generierungsversion |
| Region | Biom, Lagerstätten, strategischer Wegegraph, Fraktionskontrolle aus der Vorgeschichte |
| Settlement | Markt, Kohorten, Stätten |
| Site | Gebäude, Feld, Lagerstätte, Arbeitsplätze |
| Cell | Begehbarkeit, ein Meter |

Ein geladenes Simulationsgebiet ist die Menge der Settlements, die der Scheduler heiß hält. Es ist keine Ebene und hat keinen eigenen Bestand.

Die Kontrolle einer Region kommt aus zwei Quellen: der vorgespielten Geschichte
(`docs/03-world/world-history-and-factions.md`) und den Ansprüchen der Siedlung,
dem einzigen veränderlichen Besitz. Details zur Rechnung stehen dort.

Andere Dokumente, die Großregion oder eine zweite Leiter erfinden, sind veraltet. Es gibt sie in dieser Fassung nicht.
