# Start

Quelle: `content/start-state.json` und `content/kernel.json`.

Ein neues Leben beginnt mit 36 Erwachsenen und 12 Kindern in 18 Haushalten, einer Siedlung, in der Region des Spielers. Alle 48 sind `INDIVIDUAL`. Die übrige Welt nach der Vorgeschichte ist `AGGREGATED` und zählt diese 48 nicht noch einmal.

Lager, Rollen und der Schmied mit Schmiedekunst 25 stehen in der JSON-Datei. Die Kasse der Siedlung und die Haushaltkassen sind Münzen an einem Ort, nicht eine Zahl ohne Lot.

Bekannte Rezepte sind die mit `knownAtStart`. Entdeckungen: keine. Der Pflug fehlt absichtlich.

Die ersten zehn Spieltage dieser 48 Personen sind das vertikale Scheibe-Kriterium, zusammen mit einem headless Bestand von 150 Individuen, der dieselben Invarianten hält. Die 150 sind eine Prüfung, nicht eine zweite Startgröße.

Seit Zyklus 14 stehen alle 48 als Personen im Kern, nicht mehr acht Platzhalter. `content/kernel.json` führt sie als `modeledCitizens`, der Spielserver legt sie mit einer festen Verteilung an: Hunger `120 + (Id − 1) · 37 mod 560`, Erholung `900 − (Id − 1) · 29 mod 620`, die letzte Person startet mit 250 müde. Diese Werte sind kein Wurf; dieselbe Kennung beginnt immer im selben Zustand, deshalb bleiben Hash und Replay über Läufe gleich. Der Kern hält 192 Personen: genug für den Prüfbestand von 150, für die 48 der Siedlung und für Geburten. Die beiden Mengen stehen nie zugleich in einer Welt. Preflight prüft, dass `modeledCitizens` gleich Erwachsene plus Kinder bleibt.
