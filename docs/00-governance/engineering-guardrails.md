# Guardrails

## Verboten in der Simulation

- globaler Zufall und threadlokaler Zufall
- Iteration über Hash-Container als Entscheidungsreihenfolge
- parallele Streams und Fork-Join im Tick
- Gleitkomma im kanonischen Zustand; nur int64, Festkomma
- Wanduhr, Framezeit und Kamerafrustum als Input
- negative Bestände, doppelte Reservierung, Verbrauch ferner Güter
- eine Person in einer Kohorte und zugleich als Individuum
- eine neue PersonId beim Aufklappen
- Forschungspunkte, sichtbarer Technikbaum, Herstellung aus einer Erkenntnis allein
- Geld, das eine Oberfläche erzeugt, ohne Buchung und ohne Münz-Lot
- Schreiben außerhalb der eigenen Phase, außer der eigenen Scheibe in INTAKE

## Erlaubt

- `StrictMath` nur in der Darstellung, nie im Hash
- Debug-Overlay mit Pools und Kohortenzählern, vom Spieler nicht als normale Oberfläche
- mehr Individuen speichern, solange die Kappe in `content/kernel.json` hält

## Java, sobald Code existiert

Zielplattform aus D-01. Der kanonische Zustand benutzt keine JVM-spezifische Mathe-Bibliothek, damit das Verbot von Gleitkomma nicht von der JVM abhängt.
