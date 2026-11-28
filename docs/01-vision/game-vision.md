# Spielvision

Echtzeit mit Pause. Eine menschliche Siedlung, die vor dem ersten Klick schon vierzig Jahre Kohortengeschichte hinter sich hat. Der Spieler ist die Führung: er setzt Räume, Prioritäten und Gesetze. Er führt nicht den Arm des Holzfällers.

Menschen haben Wohnort, Arbeit, Körper, Beziehungen und eine Geschichte. Die meisten Menschen einer großen Welt sind Zähler in einer Kohorte. Die der eigenen Siedlung sind Personen, solange die Kappe das trägt. Wegsehen löscht sie nicht und erschafft sie nicht neu.

Entwicklung kommt aus Arbeit. Viele Felder machen einen Pflug wahrscheinlicher. Sie legen ihn nicht ins Lager. Dafür braucht es Eisen, Feuer und jemanden, der schmieden kann.

Der Markt ist lokal, weil Wege etwas kosten. Vertrauen ist eine Kante zwischen zwei Parteien, kein Balken am Himmel.

Bedürfnisse sind kein Balken, sondern ein Zustand: Wer hungrig ist, geht zur Feuerstelle und isst, wer müde ist, ruht. Was er isst, hängt an seinem Hunger; reicht der Vorrat nicht, bleibt er hungrig und arbeitet langsamer. Man sieht das an der Figur, nicht an einer Zahl.

Die Welt ist ein Ort, kein Schaubild: Gelände, Wasser, Wald und Wege entstehen aus dem Seed, die Stätten stehen als gezeichnete Kacheln darin, und Figuren laufen auf Wegen um Hindernisse herum. Was man sieht, ist an den Zustand gekoppelt, den der Kern führt.

## Stand der Mission

Grafik ist in drei Schritten unterwegs: Weltgenerierung, Kartenkacheln, Gebäudekacheln.

| Schritt | Stand |
|---|---|
| Weltgenerierung | fertig: Seed erzeugt Gelände, Wasser, Wald, Stätten; zwölf Regionen mit vorgespielter Geschichte (60 Jahre, drei Mächte, Ankunft in freiem Land), gespeichert als Version 5 |
| Kartenkacheln | fertig: 26 gezeichnete Kacheln für Welt- und Regionskarte, Kanten für Küste, Wald, Fels, Sand und Sumpf, sieben Sichtstufen von 35 % bis 300 % |
| Siedlungsgelände | fertig: Boden, Wasser, Wald, Fels, Acker und Wege der Region sind gezeichnete Stätten-Kacheln aus `assets/drawings/world/` |
| Gebäudekacheln | fertig: 17 Kacheln für Wand, Boden, Tür, Einrichtung, Zaun, Weg, Gerüst und Marken; Räume lassen sich auf dem Raster setzen, kosten Material und überleben ein Neuladen ([building-and-rooms](../02-gameplay/building-and-rooms.md)) |

Die Welt ist keine statische Karte: Geschichte, Regionsbesitz, Bevölkerung und Karawanen laufen im Kern und werden als Karte, Band und Wimpel gezeigt. Gebaut wird in Räumen: Wohnraum, Acker, Werkstatt, Lager und Weg stehen als gezeichnete Kacheln in der Region, ein Hoheitsrand zeigt, wem die Siedlung gehört. Offen sind Dachformen für mehr Tiefe, Räume mit eigener Funktion (Wohnen, Produktion, Lagerkapazität) und die Verbindung von Räumen zu einem Betrieb.
