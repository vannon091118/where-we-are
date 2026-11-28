# Asset-Pipeline

## Quellen und Erzeugnisse

Die gepflegten Zeichnungsquellen bleiben JSON-Dateien plus zentrale Palette. Diese Daten sind die editierbare Quelle, nicht ein bereits fertiges Engine-Asset. Ein späterer Build-Schritt validiert sie und erzeugt daraus Defold-kompatible Texturen/Atlanten oder Tile-Quellen. Erzeugte Dateien sind reproduzierbare Build-Ausgaben und werden nicht manuell als zweite Wahrheit gepflegt.

Die konkrete Konvertierung, Atlas-Aufteilung, Kompression und Plattformgrößen sind noch nicht implementiert. Sie werden im Engine-Prototyp gemessen und festgelegt. Ein JSON-Asset darf nicht nur deshalb als visuell korrekt gelten, weil es syntaktisch gültig ist.

## Validierung

- Jede Zeile hat exakt die definierte Breite, jede Zeichnung die definierte Höhe.
- Palette und transparente Farbe müssen vorhanden sein.
- Unbekannte Zeichen, fehlende Palette oder ungültige Maße sind Buildfehler, kein stilles Magenta.
- Anker/Fußpunkt und Frame-Dauer bleiben explizite Quelldaten.
- Der Konverter muss deterministisch sein: gleiche Quelle und Toolchain erzeugen identische Asset-Ausgaben.

## Laufzeit

Die Engine lädt erzeugte Assets; sie interpretiert die Quell-JSON nicht als Simulationszustand. Simulation und Darstellung bleiben getrennt. NPC-Identität, Animation und visuelle Variation dürfen keinen Simulationszustand erzeugen oder verändern.

Audio bleibt außen vor, bis ein Vertrag es benötigt. Hier wird keines nebenbei eingeführt.
