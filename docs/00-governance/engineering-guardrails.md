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

D-34 legt Defold für Android und Browser sowie einen engine-unabhängigen Kern in C11 mit C-ABI fest. Lua ist Engine-/Input-/UI-/Render-Glue, C++ nur die Native-Extension-Brücke. Die Abnahme ist offen, bis Gate 0 auf beiden Plattformen bestanden ist. `wasm-web` ist der nicht-threaded Basispfad; der Thread-Build darf nur eine optionale Optimierung sein.
