# Identität, Kohorte, Aufklappen

## Id

`PersonId` entsteht bei der Geburt oder bei der Gründung einer Startperson. Eingabe ist Weltseed, die Art (`birth` oder `founder`), die Eltern oder der Haushaltsindex, der Tick und der Index in diesem Tick. Ausgabe: die ersten 16 Bytes von SHA-256, als 32 Hex-Zeichen. Namen sind Attribute. Die Id wird beim Aufklappen nicht neu gewürfelt. Steht die Person schon im Save, wird dieselbe Id geladen.

## Kompakt, immer

Jede lebende Person hat einen kurzen Satz: Id, Geburtstick, Todestick oder leer, Eltern, Haushalt, Geschlecht, Trait-Seed, Modus, und bei Aggregation den Kohortenschlüssel. Das ist kein verstecktes Individuum mit Bedürfnissen und Pfadfindung. Bei hunderttausend Menschen bleibt das klein, weil es klein definiert ist, nicht weil wir hoffen.

## Modi

`INDIVIDUAL` oder `AGGREGATED`. Nichts dazwischen. Ein selten aktualisiertes Individuum ist immer noch `INDIVIDUAL` mit Klasse RARE. Wer keinen vollen Zustand braucht, ist aggregiert, nicht „schlafend individuell“.

## Kohorte

Schlüssel: Settlement, Lebensabschnitt (`CHILD`, `ADULT`, `ELDER`), Berufsband (`NONE`, `FOOD`, `EXTRACT`, `CRAFT`, `HAUL`, `CARE`, `GUARD`, `ADMIN`).

Obergrenze ist Siedlungskappe × drei Lebensabschnitte × acht Berufsgruppen; bei 16 Regionen und 8 Siedlungen pro Region sind das 3072 Kohorten. Wohlstand, Gesundheit und Kultur sind Histogramme innerhalb der Kohorte, keine weiteren Schlüssel. Mechaniker und Ingenieure sind Unterrollen von `CRAFT`, kein eigenes Band. Sonst explodiert die Schubladenzahl und die Aggregation spart nichts.

Eine Kohorte wählt keine Person aus einer geheimen Liste. Sie hat keine.


## Aggregierte Ausführung derselben Physik

Kohorten sind keine zweite Wirtschaft. Sie führen dieselben Recipe- und Site-Verträge in deterministischen ganzzahligen Batches aus. Arbeitskapazität und Skill-Verteilungen bestimmen ausführbare Arbeitseinheiten. Site-Zustand, lokale Lots, Werkzeugverfügbarkeit, Rezeptfreischaltung und Bauzustand gelten identisch zur individuellen Produktion. Inputs werden lokal reserviert und verbraucht; Outputs entstehen nach denselben Erhaltungsregeln und gehen an Logistics. Praxis wird nach tatsächlicher Tätigkeit und Domain gebucht, nicht nach Berufsband. Der Aggregatresolver erfindet keine PersonId und wählt keine Person aus einer versteckten Liste.

Kompakte Identitätsrecords bleiben persistierte Records und werden im Speicherbudget mitgerechnet; sie sind keine versteckte Vollsimulation. COMMIT hasht nur dirty canonical sections; vollständige Reconciliation erfolgt bei Snapshot, Save und Replay-Ende.

## Aufklappen

Auslöser, und nur diese:

1. Command `SelectPerson` mit einer Id
2. Command `SelectCohortMember` mit Schlüssel und Regel `lowest-id`
3. ein kausales Event, das eine Id nennt: Geburt in einer individuellen Familie, Pflicht, Gewalt, Verwandtschaft ersten Grades zu einem Individuum

Die Kamera ist kein Auslöser. Die Updateklasse darf die Auswahl berücksichtigen, weil die Auswahl im Log steht.

Ablauf, atomar, Owner Population:

1. die kompakte Identität ist schon da
2. der Kohortenzähler sinkt um eins, Histogramme ziehen diese Person ab
3. der individuelle Zustand wird aus Trait-Seed, Band und Histogrammen determiniert aufgeklappt, nicht frei erfunden
4. Event `PersonIndividualized` mit Ursache

`SelectCohortMember` mit `lowest-id` nimmt die kleinste Id im Schlüssel, die lebt und aggregiert ist. Dieselbe Welt, derselbe Befehl, dieselbe Person.

## Zurück

Zurück, wenn keine offene Pflicht besteht, die Person nicht gewählt ist und ihre Relevanz seit 1440 Ticks unter 200 liegt, und die Siedlung über 150 Individuen hält oder die Weltkappe drückt. Die kompakte Identität bleibt. Der Zähler steigt um eins. Event `PersonAggregated`. Unter 150 in der Spielersiedlung wird niemand zurückgeschoben: das ist die Konsistenz, die man sich ansehen kann. Die Kappe 500 bleibt hart.

## Zählen

Am Ende jedes Ticks gilt die Gleichheit aus dem Kern. Tests, die das nicht prüfen, prüfen die Bevölkerung nicht.

## Haushalte und Wege

Ein Mensch kann in Haushalt, Beruf und Interessengruppe gleichzeitig sein. Die Gruppen ersetzen die Person nicht. Wanderung wird vom Haushalt koordiniert, einzelne Ziele bleiben Felder der Person. Ein abgerissener Betrieb ist ein Event: die Arbeit ist weg, die Leute suchen, fordern oder gehen. Keine kosmetische Sprechblase ohne Zustandsänderung.


## Darstellung und LOD sind nicht der Personenmodus

Render-LOD und Simulationsmodus sind zwei getrennte Dinge. Eine Person wird nicht zu AGGREGATED, nur weil sie weit entfernt oder klein gezeichnet wird; INDIVIDUAL darf auf jeder Sichtstufe dieselbe Identität und denselben Weltzustand behalten. AGGREGATED bleibt eine rechnerische Verdichtung für Hintergrundpopulation, nicht ein Render-Schalter.

Sobald eine Person als konkreter Akteur an sichtbarer Arbeit, Transport, einem Kampf, einer Pflicht oder einer anderen individuellen Handlung beteiligt ist, muss ihr individueller Zustand mit stabiler PersonId verfügbar sein. Der Vorgang braucht einen tatsächlichen Ort, ein erreichbares Ziel und – soweit die Tätigkeit objektgebunden ist – das konkrete Objekt. Beim Aufklappen darf weder eine neue Identität vergeben noch eine Orts- oder Ressourcenänderung teleportiert werden.

Bei großer Sichtweite dürfen mehrere Individuen im Bild zu einer Dichte- oder Gruppenform zusammenfallen. Das ändert keine Identität, Position oder Kausalität. Beim Heranzoomen werden dieselben Personen wieder einzeln gezeichnet. Kamera und Zoom sind keine Auslöser für Individualisierung.
