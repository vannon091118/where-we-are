# Spielvision

Eine lebendige Zivilisation, die nicht für den Spieler existiert, sondern bereits
vor ihm existierte und sich auch ohne ihn weiterentwickeln würde.

Der Spieler erschafft keine Welt aus einem leeren Menü. Er tritt in eine Welt
voller Menschen, Ressourcen, Bedürfnisse, Wissen, Konflikte und Beziehungen ein.
Seine Entscheidungen beeinflussen die Entwicklung, aber er ist nicht der
Mittelpunkt sämtlicher Ereignisse.

## Die Welt

- Start mit einer kleinen Siedlung und einer überschaubaren Bevölkerung.
- Menschen besitzen individuelle Eigenschaften, Fähigkeiten, Bedürfnisse,
  Beziehungen und Lebensgeschichten.
- Bevölkerungen können wachsen, altern, sterben, migrieren und sich verändern.
- Große Bevölkerungen werden effizient hybrid simuliert, ohne dass die Welt ihre
  kausale Konsistenz verliert.
- Die Welt existiert auch außerhalb der direkten Beobachtung des Spielers.

## Simulation und Arbeit

Arbeit ist keine abstrakte Zahl oder ein Button, der Ressourcen aus dem Nichts
erzeugt.

- Menschen müssen tatsächliche Berufe, Fähigkeiten und Arbeitsmöglichkeiten
  besitzen.
- Ressourcen müssen verfügbar, transportiert und verarbeitet werden.
- Gebäude, Werkzeuge, Rohstoffe, Arbeitskraft und Wissen sind miteinander
  verbunden.
- Ein Schmied kann nicht einfach einen Pflug herstellen, wenn ihm Eisen,
  Werkzeuge, Wissen oder geeignete Arbeitskräfte fehlen.
- Fähigkeiten entstehen durch Erfahrung und tatsächliche Tätigkeit.

## Wissen und Technologie

Es gibt keinen klassischen Forschungsbaum und keine persönlichen
Forschungspunkte.

Wissen entsteht durch die Tätigkeiten der Bevölkerung und sammelt sich in einem
gemeinschaftlichen Wissenspool. Mit wachsendem Wissen steigt die Wahrscheinlichkeit
neuer Erkenntnisse oder Ereignisse, die Technologien freischalten. Aber: Wissen
ist nicht gleich Fähigkeit. Die Bevölkerung kann wissen, wie ein Pflug
funktioniert, ohne ihn herstellen zu können. Dafür braucht sie weiterhin Schmiede,
Materialien, Werkzeuge und funktionierende Produktionsketten.

## Wirtschaft und Gesellschaft

Alles ist miteinander verbunden: Landwirtschaft und Ernährung, Rohstoffe und
Produktion, Berufe und Ausbildung, Handel und Logistik, Eigentum und Wohlstand,
Vertrauen und Beziehungen, Kultur und gesellschaftliche Entwicklung, Politik,
Institutionen und Gesetze, Diplomatie, Konflikte und Militär.

Eine Entscheidung erzeugt nicht nur einen direkten Effekt, sondern kann eine
Kette von Folgen auslösen, die erst Jahre später sichtbar wird.

## Vertrauen und Konflikte

Vertrauen ist eine persistente Ressource zwischen zwei Parteien, keine
Reputation-Anzeige am Himmel. Handlungen gegenüber Menschen, Gruppen, Nachbarn und
der Umwelt verändern Beziehungen und zukünftige Möglichkeiten. Fehlende
Verteidigung, wirtschaftliche Abhängigkeit, Ressourcenreichtum oder politische
Entscheidungen können Konflikte erzeugen. Militärische Stärke entsteht nicht aus
einem abstrakten Menü, sondern aus Menschen, Ausbildung, Ausrüstung, Ressourcen,
Organisation und Versorgung.

## Spieler und NPCs

Der Spieler ist kein Gott mit exklusiven Fähigkeiten; sein Einfluss ist gegenüber
gewöhnlichen NPCs nur moderat größer. NPCs können selbstständig handeln, lernen,
experimentieren, Berufe wechseln, Beziehungen aufbauen, Fehler machen und
Entwicklungen auslösen. Der Spieler kann Entwicklungen lenken, beschleunigen oder
verhindern, aber nicht sämtliche Kausalität kontrollieren.

## Skalierung

Die Simulation soll von einer kleinen Siedlung bis zu großen Bevölkerungen
skalieren. Einzelpersonen werden simuliert, wenn ihre Individualität relevant ist;
Hintergrundbevölkerung kann statistisch über Kohorten verarbeitet werden.
Beobachtung verändert nicht künstlich die Existenz oder Anzahl der Personen.
Verdichtung darf die Simulation optimieren, aber nicht ihre grundlegende Logik
verfälschen.

## Plattform und technische Leitidee

Desktop ist der erste belegte Host (D-71); Android und Browser folgen als eigene Gates.
Offline-first, lokale Spielstände, keine Pflichtanmeldung. Die Welt wird lokal
simuliert; Online-Dienste sind optional und dürfen niemals Voraussetzung für die
Simulation sein. Deterministische Simulation, nachvollziehbare Ursachen und
reproduzierbare Ergebnisse.

## Die eigentliche Vision

Nicht ein Spiel, in dem du eine Zivilisation verwaltest, sondern eine
Zivilisation, in der du lebst, deren Entwicklung du beeinflussen kannst und die
dich gelegentlich ignoriert, überrascht, belohnt oder für deine Entscheidungen zur
Kasse bittet.

## Städtebau, Wuselfaktor und Krieg in einer Welt

Die Spielwelt verbindet drei unterschiedliche Stärken, ohne daraus getrennte Spielmodi zu machen:

- **Dwarf Fortress:** eine Welt mit Vorgeschichte, Zivilisationen, Familien, Aufstieg, Konflikten, Zerfall und fortdauernder Geschichte.
- **Songs of Syx:** dichte, sichtbare Bevölkerung, große Städte, Räume, Produktion, Versorgung und Verkehrsströme.
- **Total War:** Armeen, Marschwege, Umgehungsmanöver, Formationen und Schlachten, die autonom weiterlaufen und beobachtet werden können.

Das Ergebnis ist ein selbst gestaltbarer Festungs- und Städtebau in einer kontinuierlichen 2D-Draufsicht. Während der Spieler baut, leben die Bewohner weiter, Transporte finden statt, Armeen marschieren und Schlachten entwickeln sich. Eine Schlacht ist kein separater Spielmodus und hält die Stadt nicht an. Eine zweite Armee kann gleichzeitig einen anderen Weg nehmen, während der Spieler die Stadt weiterentwickelt.

Die Systeme teilen dieselbe Welt, Uhr, Positionen, Ressourcen und Kausalität. Die Kamera entscheidet nur, welchen Ausschnitt und welchen Detailgrad der Spieler sieht. Die visuelle Zielrichtung und ihre machbare Umsetzung stehen ausschließlich im [visuellen Stil- und Lesbarkeitsvertrag](visual-style-contract.md).

## Bildsprache

Die Welt nutzt eine helle, naturalistische Comic-Pixeloptik: glaubwürdige Materialien und Objekte, klare Konturen, ausdrucksstarke kleine Bewohner und eine freundliche, leicht kindliche Note ohne Kawaii-/Chibi-Design. Wetter und Weltzustand verändern die Stimmung sichtbar. Die Grafik ist bewusst klein und für hohe Sichtweite sowie LOD ausgelegt; sie ist kein Ersatz für die physische Simulation.

## Leitsätze für die Umsetzung

Echtzeit mit Pause. Der Spieler ist die Führung: er setzt Räume, Prioritäten und
Gesetze, er führt nicht den Arm des Holzfällers. Entwicklung kommt aus Arbeit:
viele Felder machen einen Pflug wahrscheinlicher, sie legen ihn nicht ins Lager.
Bedürfnisse sind ein Zustand, kein Balken. Die Welt ist ein Ort, kein Schaubild:
was man sieht, ist an den Zustand gekoppelt, den der Kern führt.

## Stand der Mission

| Schritt | Stand |
|---|---|
| Weltgenerierung | fertig: Seed erzeugt Gelände, Wasser, Wald, Stätten auf 128 × 80 Feldern; zwölf Regionen mit vorgespielter Geschichte (60 Jahre, drei Mächte, Ankunft in freiem Land), gespeichert als Version 5 |
| Kartenkacheln | fertig: 26 gezeichnete Kacheln für Welt- und Regionskarte, Kanten für Küste, Wald, Fels, Sand und Sumpf, zehn Sichtstufen von 20 % bis 450 %, die weite Sicht zeigt die ganze Region, die engste lässt Bauflächen atmen. Gelände hat mehrere Varianten je Fläche; die Wahl hängt an Seed und Feldposition, damit große Flächen kein Muster zeigen |
| Siedlungsgelände | fertig: Boden, Wasser, Wald, Fels, Acker und Wege der Region sind gezeichnete Stätten-Kacheln aus `assets/drawings/world/` |
| Gebäudekacheln | fertig: 28 Kacheln für Wand, Boden, Tür, Einrichtung, Zaun, Weg, Gerüst und Marken sowie drei Dachmaterialsätze mit First und Traufe, dazu Schornstein und Ladeluke. Wohnung, Werkstatt und Lager haben je eigene Dachform (Sattel/Pult); unter 75 % deckt das Dach, darüber tritt der Innenraum hervor. Räume lassen sich auf dem Raster setzen, kosten Material und überleben ein Neuladen ([building-and-rooms](../02-gameplay/building-and-rooms.md)) |
| Siedlung und Bevölkerung | fünf Startpersonen, Zuwanderung nach Vorrat und Plätzen, Hunger, Erholung, Tod als Zustand ([population-and-identity](../02-gameplay/population-and-identity.md)) |
| Druck und Konflikt | Expansions- und Stagnationsdruck, aufrüstende Mächte, Eroberung als Besatzung, kein Spielende. Die Sandbox endet nur, wenn alle Bewohner gestorben sind ([security-and-conflict](../02-gameplay/security-and-conflict.md)) |

Was von der Vision schon trägt und was fehlt, steht mit Beleg je Punkt in
[vision-gap-analysis](vision-gap-analysis.md). Die Reihenfolge der Umsetzung
bleibt bei [implementation-roadmap](../09-planning/implementation-roadmap.md).
