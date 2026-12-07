# Start

Quelle: `content/start-state.json` und `content/kernel.json`.

Ein neues Leben beginnt mit 3 Erwachsenen und 2 Kindern in einem Haushalt, einer Siedlung, in der Region des Spielers. Alle fünf sind `INDIVIDUAL`. Die übrige Welt nach der Vorgeschichte ist `AGGREGATED` und zählt diese fünf nicht noch einmal. Fünf ist die Startgröße; wer mehr will, muss zuwandern lassen (siehe unten).

Die Siedlung isst eine Tagesration, die zur Startbevölkerung passt: `settlementFoodPerDayMilli` sind 5 × 875 = 4375, also eine Ration je Person. Wird die Bevölkerung größer, steigt der Verbrauch über die Mahlzeiten der Einzelpersonen; das Lager trägt nicht automatisch mehr. Genau daraus entsteht der Expansionsdruck.

Lager, Rollen und der Schmied mit Schmiedekunst 25 stehen in der JSON-Datei. Die Kasse der Siedlung und die Haushaltkassen sind Münzen an einem Ort, nicht eine Zahl ohne Lot.

Bekannte Rezepte sind die mit `knownAtStart`. Erkannt ist am Anfang **nichts**: alle acht Kandidaten aus `content/discoveries.json` sind angemeldet, aber keiner ist bekannt. Der Pflug fehlt absichtlich — er will erst erarbeitet werden (siehe „Wissen" unten).

Zwei Spieltage bleiben die Prüfstrecke für die vertikale Scheibe — zusammen mit einem headless Bestand von 150 Individuen, der dieselben Invarianten hält. Die 150 sind eine Prüfung, nicht eine zweite Startgröße. Ein Zieltag ist damit nicht verbunden: Das Spiel ist eine Sandbox, es gibt keinen Sieg nach zwei Tagen (siehe „Kein Spielende").

Seit Zyklus 14 stehen alle Startpersonen als Personen im Kern, nicht als Platzhalter. `content/kernel.json` führt sie als `modeledCitizens`, der Spielserver legt sie mit einer festen Verteilung an: Hunger `120 + (Id − 1) · 37 mod 560`, Erholung `900 − (Id − 1) · 29 mod 620`, die letzte Person startet mit 250 müde. Diese Werte sind kein Wurf; dieselbe Kennung beginnt immer im selben Zustand, deshalb bleiben Hash und Replay über Läufe gleich. Der Kern hält 192 Personen: genug für den Prüfbestand von 150, für die fünf der Siedlung und für Zuwanderung. Preflight prüft, dass `modeledCitizens` gleich Erwachsene plus Kinder bleibt.

## Zuwanderung

Zuwanderung ist eine Regel des Kerns, kein UI-Knopf mit eigener Rechnung. `SIMCORE_CMD_RECRUIT` (17) schickt eine Wunschzahl; `simcore_recruit` nimmt auf, was Vorrat und Platz hergeben: je Person eine Ration (`citizen_ration_milli`, 875) aus dem Lager und ein freier Platz im Bestand. Ohne Lager gibt es keine Aufnahme (`SIMCORE_ERR_SITE_NOT_FOUND`), ohne Ration auch nicht (`SIMCORE_ERR_INSUFFICIENT_RESOURCE`), bei vollem Bestand nicht (`SIMCORE_ERR_CITIZEN_LIMIT`). Ankommende Personen bekommen die nächste freie Kennung, starten satt (Hunger 0) und ausgeruht (Erholung 800).

`simcore_plan_recruit` ist der Trockenlauf derselben Regel: was heute aufgenommen würde und was eine Person kostet. Die Seite fragt ihn über den Snapshot ab (`migration.possible`, `migration.ration`), die Leiste „Zuwanderung" im Arbeitspanel zeigt beide Zahlen, und die Lage führt den Eintrag „n könnten zuwandern". Der Befehl läuft über denselben Command-Pfad wie alles andere und landet im Speicherstrom; ein abgelehnter Befehl wird zurückgenommen.

Die Zahl der Ankünfte steht als `arrivals` in der Bevölkerungsbilanz (siehe unten) und überlebt damit Save und Laden.

## Vorrat, Hunger und Tod

Ein leeres Lager ist **kein Ende**, sondern ein Zustand mit Stufen. `simcore_get_provisions` liest ihn aus Lager, Bedürfnissen und Bilanz — es gibt keinen zweiten Speicher:

| Stufe | Name | Bedingung |
| 0 | ruhig | Vorrat deckt die Tagesration, niemand über der Essensschwelle |
| 1 | knapp | Vorrat unter der Tagesration |
| 2 | Hunger | niemand hat gegessen, jemand ist über der Essensschwelle, oder das Lager ist leer |
| 3 | Schwäche | jemand steht ab 900 von 1000 Hunger |
| 4 | Sterben | jemand steht am Anschlag (1000) |

`provisions.fed` sind die bereits gebuchten Mahlzeiten der Siedlung; die Zahl
liest `citizens_fed_milli` und legt keinen zweiten Speicher an. Sie steigt
genau dann, wenn eine Person am Feuer eine Ration aus dem Lager erhält.

Der Tod kommt am Tageswechsel und erst, wenn die Tagesration an **zwei** Tagen nicht gedeckt war (`hunger_events >= 2`); die Tage müssen nicht aufeinanderfolgen, weil der Zähler bei gedeckter Ration nicht zurückgesetzt wird. Wer dann am Anschlag steht, stirbt, wird gezählt und aus dem Bestand entfernt. Der erste Tag ohne Ration zeigt Hunger und Schwäche und lässt sich noch abwenden — Beeren ins Lager, und die Personen essen am Feuer. So bleibt die Kette lesbar: knapp, Hunger, Schwäche, Sterben. Erst danach kommt der Tod.

Tote und Ankünfte stehen als zwei 32-Bit-Felder in einem **optionalen** Save-Block hinter dem Geschossblock. Fehlt der Block, ist er null; Welten ohne Tote und ohne Zuwanderung behalten Byte für Byte und im Hash ihren alten Stand. Der Kern zählt, die Seite zeigt (`provisions.deaths`, `provisions.arrivals` in der Lage), niemand rechnet nach.

## Wissen

Wissen ist ein **gemeinsamer Pool je Domäne**, kein Forschungsbaum und keine persönlichen Punkte. Jeder Arbeitstakt an einem Ort schreibt zwei Einheiten in die Domäne der Tätigkeit: das Rezept nennt sie (`domain` in `content/recipes.json`, hier `practiceDomain`), ohne Rezept gilt Handsammlung. Wer ohne Arbeitsplatz dasteht, mehrt nichts.

Am Tageswechsel würfelt der Kern je Kandidat aus `content/discoveries.json` einmal: `min(350, pool * 1000 / (pool + halfSaturation))` in Tausendsteln, gegen einen eigenen Zahlenstrom aus Seed, Tag und Kennung. Der Wurf verbraucht den Pool nie und verschiebt weder Karawanen noch Vorgeschichte. Fehlt das Material für das Experiment im Lager, bleibt der Kandidat offen und der Tag ist vertan; eine offene Voraussetzung (`requires`) blockiert den Folgeschritt.

Die Seite zeigt in der Lage „Wissen Abbau: 3,6 von 8,0 bis Verzimmter Schacht", nach dem Wurf „Herstellung frei: Schacht verzimmern — Erkenntnis Verzimmerter Schacht (Können Abbau 6, Fähigkeit 14)". Der Wissensstand steht im Save (Version 13; der Wissensblock belegt 126 Byte im Basisblock) und überlebt Laden und Hash, das Können ebenso.

Wissen ist Fähigkeit geworden, aber nicht automatisch: **Können** wächst nur durch Arbeit an einem Ort (ein Punkt je 24 Zyklen, bis 100), die Fähigkeit ist `Können + Pool/25` (Können additiv, Pool in pool/25-Ordnung), und nur ein **erkanntes** Verfahren zieht daraus Nutzen (`Ertrag × (100 + Fähigkeit) / 100`). Rezepte ohne erkannte Voraussetzung sind gesperrt (`-29`) — Werkzeug und Material bleiben zusätzlich Pflicht.

## Die Uhr steht, solange eine Fläche offen ist

Ein Vollbild-Panel (Weltalter, Tagebuch, Spielstände, Arbeit) hält die Uhr an, damit niemand beim Lesen Zeit verliert. Der Zustand heißt `game.panelPause` und gehört der Ansicht: `setPanelOpen(name, open)` in `preview/lib/panel-clock.js` führt die offenen Flächen in einem Set, und `panelPause` ist wahr, solange das Set nicht leer ist. Der Kern rechnet deshalb nicht weiter, weil der Tick-Pfad in `preview/game.js` bei `panelPause` aussteigt; es gibt keine zweite Zeitrechnung und keinen zweiten Timer.

Die Handpause bleibt getrennt: `game.paused` gehört dem Spieler, `panelPause` der Ansicht. Ein Panel setzt oder löscht `paused` nie, und nach dem Schließen läuft die Zeit nur weiter, wenn sie vorher lief. Angezeigt wird der Stillstand durch die Marke `❚❚ Zeit steht` im Kopf des Panels, die an genau diesem Zustand hängt (`HOLD_CHIPS` in `preview/lib/panel-clock.js`) und nichts behauptet, was nicht schon gilt.

`scripts/verify_panel_uhr.py` prüft die Verdrahtung mechanisch: jede Fläche trägt ihre Marke, jede Fläche meldet sich bei `setPanelOpen`, und `game.paused` übersteht das Öffnen und Schließen. Die Tick-Differenz im laufenden Spiel wird im Browser gemessen, nicht im Verifier behauptet.

## Kein Spielende — außer alle Bewohner sterben

Es gibt keinen Sieg und keinen Zieltag; der Tag zählt offen weiter. Ein leerer Vorrat, Hunger, Schwäche, einzelne Tote und Stagnation ändern den Status nicht: Sie ändern die Lage, die Zahlen und das Bild. Eroberung der Heimat ist Besatzung, kein Ende (siehe `security-and-conflict.md`). Das einzige Spielende ist eine Siedlung ohne Bewohner: Dann meldet der Kern `game_over = 1`.

Der Status kommt aus dem Kern: `simcore_get_status` liefert `status` `0` (spielt) oder `1` (besetzt), die Macht, die die Heimat hält, und `game_over` nur bei null Bewohnern. `state_json` gibt ihn als `status.state`, `status.faction` und `status.gameOver` aus; `preview/snapshot.py` reicht `gameOver` durch, und `preview/lib/pressure-ui.js` zeigt das Overlay nur bei `gameOver`, nicht bei Besatzung.
