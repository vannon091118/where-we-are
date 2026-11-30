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
Karte, Seed und Tag. Gespeichert sind nur die Entscheidungen der Siedlung — die Zahl
der Wachen und die Welle, für die Tribut gezahlt wurde, samt Tributsumme. Beides
steht im Wehr- und Friedensblock ab Save-Version 12 (20 Byte, Kennung `RAID`); der
Block fehlt, solange weder Wache noch Anschluss gebucht ist, und eine solche Welt
bleibt Byte für Byte dieselbe. Die Regel steht in
`docs/02-gameplay/security-and-conflict.md`.

Andere Dokumente, die Großregion oder eine zweite Leiter erfinden, sind veraltet. Es gibt sie in dieser Fassung nicht.


## Eine räumliche Welt für Alltag und Krieg

World, Region, Settlement, Site und Cell bleiben die fachlichen Ebenen. Stadt, Festung, Verkehrsnetz, Armee und Schlacht sind keine separaten Szenen oder Simulationswelten. Sie verwenden dieselben Zellkoordinaten, Wege, Gelände- und Objektzustände sowie dieselbe Weltuhr. Ein Marschverband kann sich durch Regionen bewegen und in einer lokalen Region in detaillierterer Darstellung weiterlaufen; ein Schlachtfeld ist der aktuelle Ort eines Konflikts, keine neue Welt.

Kamera, Zoom und LOD sind reine Präsentation. Ein Wechsel zwischen Welt-, Regions- und Siedlungssicht darf keine Position, Route, Belegung, Ladung oder Besitzlage verändern. Der visuelle Vertrag regelt, wie dieselbe Geografie und dieselben Akteure auf den unterschiedlichen Sichtstufen erkennbar bleiben.
