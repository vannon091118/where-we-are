# Systemverträge

## Schreiben

In den Phasen TIME bis COMMIT schreibt nur der Owner dieser Phase. In INTAKE schreibt jeder Owner ausschließlich den eigenen Zustand, und nur in der Reihenfolge `intakeOwnerOrder` aus `content/kernel.json`. Input legt Spielercommands vorher auf den Stapel und schreibt keinen Weltzustand.

Ein System, dessen Phase in diesem Tick schon vorbei ist, bekommt die Wirkung im nächsten INTAKE. Das ist genau ein Tick Latenz, nicht „irgendwann“.

## Commands, Events, Queries

Ein Command ist eine Bitte an den Owner. Ein Event ist eine Tatsache nach dem Schreiben. Eine Query liest einen Snapshot und ändert nichts. Namen nur aus dem Katalog.

## Fassade

Eine Fassade ist ausschließlich Verdrahtung zum Owner. Sie hält keinen Zustand, führt keine Regeln aus und betreibt keine eigene I/O (Datei, Netz, UI, Log). Sie nimmt den Aufruf an, prüft höchstens die technische Form (zum Beispiel Nullzeiger, keine Spielregel) und reicht ihn an den Owner weiter. Fachliche Prüfungen, Defaults, Buchungen und spielrelevante Fehler bleiben beim Owner. Der eigene LOC-Cap steht in `config/preflight.json` unter `facade` (120 Code-, 20 Kommentarzeilen); die Kategorie ist nicht der Kern-Cap. Eine Datei mit Zustand, Regel oder I/O ist keine Fassade.

## Priorität

Sortierschlüssel: Tick, Phase, Klasse, Sequenz, Command-Id. Klassen in aufsteigender Dringlichkeit von oben: PLAYER, INSTITUTION, INDIVIDUAL, BACKGROUND. Kleinere Position kommt zuerst.

## Kostenklasse

Jedes System deklariert pro Phase eine Kostenklasse: `CHEAP`, `NORMAL` oder `EXPENSIVE`. `CHEAP` darf über alle Kohorten laufen. `EXPENSIVE` nur über heiße Individuen. Die Klasse ist ein Scheduling-Etikett, kein Preis.

## Single Writer

Zwei Worker schreiben nicht denselben kanonischen Datensatz. Parallelität erzeugt Command-Puffer, die in der Owner-Phase sortiert angewendet werden.

## Inhaltsverträge

- Rezepte definieren Inputs, Outputs, Werkzeuge, Sites, Skills und practiceDomain.
- Site-Kosten und Footprints sind ausschließlich in content/sites.json definiert. PlaceSite/BuildSite ohne diese Daten darf nicht erfolgreich sein.
- Bedürfnisse und Verbrauchsraten stehen in content/needs.json.
- Kohorten werden pro Settlement geschlüsselt. Aggregierte Produktion verwendet dieselben Rezepte und lokalen Lots wie individuelle Produktion.


## Gate-0-Host-Abweichung

Der aktuelle native Host wendet CreateSite, AddLot, TransferLot und ConsumeLot synchron an. Er ist ein Testadapter für site-lokale Mengen und atomare Transfers. Er emittiert noch keine kanonischen Events und verwendet noch keine INTAKE-Queue oder commandId-Idempotenz. Diese Abweichung ist ausdrücklich temporär; Gameplay-Commands müssen vor Produktions- und NPC-Integration in die Owner-Phasenpipeline überführt werden.
