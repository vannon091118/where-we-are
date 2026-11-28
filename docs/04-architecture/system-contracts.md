# Systemverträge

## Schreiben

In den Phasen TIME bis COMMIT schreibt nur der Owner dieser Phase. In INTAKE schreibt jeder Owner ausschließlich den eigenen Zustand, in der Reihenfolge aus content/kernel.json. Input legt Spielercommands auf den Stapel und schreibt keinen Weltzustand.

Ein System, dessen Phase vorbei ist, erhält Wirkung im nächsten INTAKE.

## Commands, Events, Queries

Ein Command ist eine Bitte an den Owner. Ein Event ist eine Tatsache nach dem Schreiben. Eine Query liest einen Snapshot und ändert nichts. Namen stammen ausschließlich aus event-command-catalog.md.

## Priorität

Sortierschlüssel: Tick, Phase, Klasse, Sequenz, Command-Id. Klassenreihenfolge: PLAYER, INSTITUTION, INDIVIDUAL, BACKGROUND.

## Inhaltsverträge

- Rezepte definieren Inputs, Outputs, Werkzeuge, Sites, Skills und practiceDomain.
- Site-Kosten und Footprints sind ausschließlich in content/sites.json definiert. PlaceSite/BuildSite ohne diese Daten darf nicht erfolgreich sein.
- Bedürfnisse und Verbrauchsraten stehen in content/needs.json.
- Kohorten werden pro Settlement geschlüsselt. Aggregierte Produktion verwendet dieselben Rezepte und lokalen Lots wie individuelle Produktion.
