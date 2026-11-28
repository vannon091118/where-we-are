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

## Der Zug auf der Karte

Der Überfall ist kein gespeicherter Akteur, sondern eine Lesart: Startregion (die
fernste Macht), Weg (erst Spalten, dann Zeilen), Ankunftstag und Stärke folgen aus
Karte, Seed und Tag. Gespeichert ist nur die Zahl der Wachen — im Wehrblock ab
Save-Version 11, und der Block fehlt, solange niemand Wache hält. Eine Welt ohne
Wache bleibt damit Byte für Byte dieselbe. Die Regel steht in
`docs/02-gameplay/security-and-conflict.md`.

Andere Dokumente, die Großregion oder eine zweite Leiter erfinden, sind veraltet. Es gibt sie in dieser Fassung nicht.
