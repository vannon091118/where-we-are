# Ressourcen

Die Tabelle mit Masse, Volumen und Verderb steht im Wirtschaftvertrag und wird aus `content/resources.json` erzeugt. Diese Datei hält die Regeln, die keine Zeile sind.

- Jede Ressource hat eine ganzzahlige Menge. Bruchteile gibt es nicht.
- Verderb läuft in WORLD, nur wenn `perishTicks` größer als null ist.
- Werkzeug ist ein Lot mit Besitzer oder Lagerort. Es entsteht nicht, weil ein Gebäude gesetzt wurde.
- Die Spitzhacke ist ein Gegenstand. Das Wort ist kein Arbeitsmarker.
- Münzen sind die Ressource `coin`.
