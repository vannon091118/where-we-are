# Guardrails

## Verboten in der Simulation

- globaler Zufall und threadlokaler Zufall
- Iteration über Hash-Container als Entscheidungsreihenfolge
- parallele Streams oder Fork-Join als Voraussetzung für Korrektheit im Tick
- Gleitkomma im kanonischen Zustand; nur int64 und definierte Festkommawerte
- Wanduhr, Framezeit und Kamerafrustum als Input
- negative Bestände, doppelte Reservierung, Verbrauch ferner Güter
- eine Person in einer Kohorte und zugleich als Individuum
- eine neue PersonId beim Aufklappen
- Forschungspunkte, sichtbarer Technikbaum, Herstellung aus einer Erkenntnis allein
- Geld, das eine Oberfläche erzeugt, ohne Buchung und ohne Münz-Lot
- Schreiben außerhalb der eigenen Phase, außer der eigenen Scheibe in INTAKE
- fachliche Simulationsregeln in Lua parallel zum C-Owner
- Netzwerk-/Cloudzugriff als Voraussetzung für lokalen Simulationsfortschritt

## Erlaubt

- Gleitkomma und GPU-Interpolation in der Darstellung, nie im kanonischen Zustand oder Hash
- Debug-Overlay mit Pools und Kohortenzählern, vom Spieler nicht als normale Oberfläche
- mehr Individuen speichern, solange die Kappe in `content/kernel.json` hält
- spätere parallele Berechnung nur, wenn Outputs unabhängig, deterministisch sortiert und durch Replay-/Golden-Vector-Tests belegt sind

## Plattformvertrag

D-71 legt Raylib 5.5 als Desktop-Host fest. Der Host linkt den engine-unabhängigen C11-Kern direkt über sein C-ABI; Fenster, Eingabe, UI und Darstellung bleiben Host-Sache. Gate 0, M1, M2, M3, M4, M5.0–M5.2/M5.4 und M6 sind für den Desktop belegt (M1: Content-Generator, 144 Ticks, Start-/End-PNG, Host-/CLI-Hash gleich; M2: 480×270-Renderpuffer, 2×-Letterbox, bedienbare Ticks/Auswahl, 0/12/24-Hash gleich; M3: UI-Schale aus Status/Auswahl/Arbeit/Ereignissen, Arbeitszuweisung über das ABI, 288-Tick-Hash gleich, Layoutprüfungen für drei Fenstergrößen). Der Live-Teil von M5.3 ist offen; M6 liefert Wege, Agenten, Transport und LOD. Android und Browser sind spätere Gates ohne Build und ohne Abnahme; Defold ist Archiv (D-79) und nicht im Build. D-34 und D-49 sind ersetzt. Der Host darf Auswahl, Kamera und Layout als Anzeigezustand halten, aber keine fachliche Regel ausführen.
