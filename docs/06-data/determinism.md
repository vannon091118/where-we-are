# Determinismus

Der Zustand ist eine Funktion aus Seed, Inhaltversion, Regelversion und Command-Folge.

## Festkomma

Kanonische Werte sind int64. Traits sind milli-Punkte. Wahrscheinlichkeiten sind Tausendstel. Da kein Gleitkomma im Zustand liegt, entfällt der Streit, welche Sinus-Funktion auf welcher CPU gilt. Darstellung darf Gleitkomma benutzen, nachdem der Tick fertig ist, und wirft das Ergebnis weg, bevor der Hash entsteht.

## Ordnung

Sortiert wird nach Id, nicht nach Speicheradresse. Hash-Container dürfen als Index existieren. Ihre Iterationsreihenfolge ist keine Entscheidungsreihenfolge.

## Ströme

Siehe Kern. Ein System leiht sich nicht den Strom eines anderen. Der Index steigt um eins pro Zug, persistiert, und startet nicht pro Lauf bei einem unspezifizierten Wert.

## Was draußen bleibt

Mauszeiger, Fenster, FPS, Thread-Zeitplan, Locale, Zeitzone der Maschine. Die Spieluhr ist Simulationszeit und ist drin.

## Java-spezifisch, für später

Die parameterlosen Zufallsfunktionen der Standardbibliothek sind im Tick verboten, ebenso threadlokale Generatoren und parallele Streams. StrictMath wird nicht benötigt, solange die Simulation bei int64 bleibt. Eine Wurzel im Zustand ist ein Entwurfsfehler, keine Bibliotheksfrage.
