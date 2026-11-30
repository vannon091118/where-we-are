# Sicherheit und Konflikt

Bedrohung entsteht aus Mangel, Grenze und bewaffneter Gruppe, nicht aus einem Zufallsereignis ohne Ort. Ein Verband hat Leute, Vorrat und einen Weg. Eine Schlacht verbraucht Leute und Güter am Ort der Front.

Institutionen wachsen aus Gebäuden, Personal und Zuwendung. Ohne Wache gibt es keine Wache, auch wenn die Oberfläche einen Knopf anbietet. Der Knopf stellt einen Auftrag, keinen Soldaten.

Commands und Events stehen im Katalog, inklusive `DeclareWar` als Befehl und `WarDeclared` als Tatsache. Der Befehl ist nicht schon der Krieg.

## Expansion und Stagnation

Expansion ist eine Handlung — ein Anspruch auf eine Nachbarregion (`simcore_claim_region`) — und erzeugt danach zwei Drücke, die der Kern als reine Lesart liefert (`simcore_get_pressure`). Es gibt keinen zweiten Speicher: beide Drücke sind aus Regionen, Bürgern, Tag und Lager abgeleitet.

- **Expansionsdruck aus Reichweite.** Die Garnison aller angrenzenden Mächte (`threat`) steht gegen die eigene Verteidigung (`defense = citizens + 2 × claims`). Jede eigene Region bringt neue Nachbarn und damit mehr Bedrohung — wer überzieht, wird überdehnt. Stufen: 1 ab 200 %, 2 ab 300 % von `defense`, sonst 0 ohne eigene Region.
- **Stagnationsdruck aus Zurückbleiben.** `idle_days = day − 2 × claims` zählt die Tage ohne neue Region; Stufen bei 3, 6 und 9 Tagen, 0 ohne offene Nachbarn. Zurückbleiben hat einen Preis: Die Garnison jeder Macht wächst mit dem Tag (`+1 je 6 Tage, höchstens +8`), Ansprüche werden teurer (`CLAIM_STONE_BASE + CLAIM_STONE_PER_GARRISON × Garnison`) und ab zu starker Garnison unmöglich (`SIMCORE_ERR_REGION_TOO_STRONG`, -13).
- **Versorgung.** Jede eigene Region kostet eine Tagesration zusätzlich (`supply_milli = claims × Ration`); die Tagesration im Lager wächst entsprechend.

Beide Drücke eskalieren in Stufen 0–3 wie die Vorratslage und beenden nie das Spiel.

## Der erste Zug: Überfall und Wache

Der erste externe Akteur ist eine Marschkolonne, kein Zufallsereignis: Ein Verband einer fremden Macht steht am Kartenrand, zieht ab Tag 3 los und erreicht die Heimat nach so vielen Tagen, wie Schritte zwischen ihm und der Heimat liegen (erst Spalten, dann Zeilen). Start, Weg, Ankunftstag und Stärke sind aus Karte und Tag abgeleitet (`simcore_get_threat`); gespeichert ist nur die Zahl der Wachen.

- **Auslöser.** Ein Zug zieht erst gegen eine Siedlung, die Land hält (`claims > 0`) — ohne Anspruch gibt es nichts zu nehmen. Der Token steht trotzdem sichtbar am Rand, damit der Spieler die Macht sieht, bevor sie losgeht.
- **Ankunft.** Am Ankunftstag fordert der Zug Y Bürger: `Y = 4 + (Welle − 1)`, höchstens 9; eine Welle folgt alle 10 Tage. Die Toten gehen denselben Weg wie der Hungertod (`world_kill_citizens`): Person entfernt, `deaths` erhöht, im Save und im Hash. Der Tod bleibt stehen.
- **Reaktion: Wachen.** `SET_WATCH n` bindet n Bürger als Wache; der Kern löst sie von ihrer Arbeit, denn wer Wache hält, arbeitet nicht. Jede Wache hält einen Angreifer ab: `Verluste = max(0, Y − Wachen)`. Volle Wache heißt kein Toter, halbe Wache halbe Verluste. Die Zahl ist Weltzustand und überlebt das Laden (Wehr- und Friedensblock ab Save-Version 12). In der Vorschau heißt der Knopf `Wache halten (N)` und schickt genau diesen Befehl; ein zweiter Klick zieht die Wachen zurück an die Arbeit.
- **Grenze.** Wachen sind Bürger: mehr als die Siedlung trägt, weist der Kern ab (`SIMCORE_ERR_CITIZEN_LIMIT`, -25).

## Anschluss statt Kampf: Tribut mit Preis

Der Zug lässt sich abkaufen, solange er unterwegs ist. `SIMCORE_CMD_MAKE_PEACE` (Kommandozeile `peace`, Inhalt `ereignis-anschluss`) ist ein Handel, keine Sonderregel der Anzeige: der Kern prüft den Zug, den Vorrat und bucht den Tribut ins Lager.

- **Bedingung.** Nur ein Zug im Zustand `marschiert` ist käuflich. Vor dem Aufbruch und nach der Ankunft antwortet der Kern mit `SIMCORE_ERR_NO_RAID` (-30). Ohne Lager gibt es nichts zu zahlen (`SIMCORE_ERR_NO_STORE`, -31).
- **Preis.** `Tribut = 30 + 10 × (Welle − 1)` Steine, abgezogen aus dem Lager in Stättenreihenfolge. Reicht der Vorrat nicht, wird der Befehl mit `SIMCORE_ERR_INSUFFICIENT_RESOURCE` (-6) abgelehnt: kein Tribut, keine Schuld, der Zug bleibt unterwegs.
- **Folge.** Der Zug kehrt um, der Zustand ist `angeschlossen`, an diesem Tag stirbt niemand durch den Überfall. Der gezahlte Tribut steht als Summe in `paid` und im Save; der Token an seinem Rand zeigt ihn als Zahl.
- **Die fünf Zustände der Karte.** `neutral` (violett, gepunkteter Ring, Zahl Y), `marschiert` (orange, durchgezogener Ring, Zahl Y, gestrichelter Weg zur Heimat), `angekommen` (rot, dicker Ring, ✖), `abgewehrt` (grün, ✓), `angeschlossen` (blau, gezahlter Tribut). Die Lage-Zeile nennt Zustandsnamen, Zahl und — je nach Lage — Preis oder gezahlten Tribut.
- **Dauer.** Der Frieden gilt **eine Welle**. Die nächste Welle bricht zum regulären Termin auf — mit höherer Stärke und höherem Preis. Aufschub ist kein Frieden, nur Zeit.
- **Bilanz.** Tote (Überfall, Hunger) und Tribut laufen durch dieselbe persistente Buchhaltung; nach Speichern und Laden ist der Zustand samt Tribut und Toterbilanz identisch (Wehr- und Friedensblock ab Save-Version 12, 20 Byte).

Bis Phase 5 bleibt die Auflösung eine Zahl am Ankunftstag. Das Schlachtfeld als temporärer Zustand und Bogen als Ausrüstung sind die nächsten Stufen; sie ersetzen die Auflösung, nicht den Zug.

## Ziel: autonome Schlachten im laufenden Weltbild

Die militärische Zielrichtung ist ein gleichzeitig laufender Weltvorgang, kein separater Kampfmodus. Während der Spieler Räume setzt und die Stadt weiterarbeitet, marschieren Verbände, suchen Routen, umgehen Gegner, kämpfen, ziehen sich zurück und werden versorgt. Eine Schlacht hält weder Stadt noch Weltzeit an.

Ein Verband braucht reale Zugehörigkeit zu Menschen, Ausrüstung, Vorräten, Position und Route. Formationen behalten eine räumliche Ausdehnung und Ausrichtung. Eine zweite Armee kann einen anderen Weg nehmen, während die erste den Gegner bindet. Befehle ändern Ziele und Prioritäten; sie teleportieren keine Einheiten. Die Kampfauflösung entsteht aus den tatsächlichen Positionen, Fähigkeiten, Ausrüstungen, Versorgung, Gelände und Ereignissen am Ort.

Die Darstellung bleibt in der 90°-Draufsicht. Bei großer Entfernung werden Figuren und Formationen stark vereinfacht, aber Marschrichtung, Verband, Banner, Kontakt und Schlachtverlauf bleiben sichtbar. Beim Heranzoomen werden dieselben Einheiten detaillierter dargestellt. Es gibt keinen separaten 3D-/Schlacht-Renderer und keine Szene, die den restlichen Spielzustand pausiert.

**Stand heute:** Die aktuelle Implementierung besitzt regionale Langzeitkriege, Wachen, Angriffsereignisse und Geschosse. Sie besitzt noch keine vollständig laufende taktische Schlacht mit Formationen und physischen Marschrouten. Der obige Abschnitt beschreibt das Ziel, nicht einen bereits abgenommenen Funktionsstand.

Der Stil und die LOD-Regeln stehen im [visuellen Stil- und Lesbarkeitsvertrag](../01-vision/visual-style-contract.md). Die militärischen Zustände und ihre Owner bleiben bei Security.

## Eroberung: Besatzung, kein Spielende

Der Ring um die Heimat schließt sich, wenn die Siedlung ihn nicht mehr hält: mindestens eine eigene Region, mindestens ein Bewohner, Heimat noch in eigener Hand und `threat ≥ 3 × defense`. Dann geht die Heimatregion an die stärkste angrenzende Macht (bei Gleichstand entscheidet die feste Nachbarreihenfolge), und `simcore_get_status` meldet `status 1` (Besatzung) mit `game_over 0`.

Die Sandbox läuft weiter. Die verbliebenen Bewohner arbeiten, essen und ruhen; die Besatzung ist ein Zustand der Heimatregion, kein Blocker. Ein Befreiungsweg ist noch nicht implementiert und wird nicht behauptet. Das Spielende wird aus dem Regionszustand gelesen, nicht gespeichert: `world_regions` merkt sich, wem die Heimat gehört, und `world_persistence` stellt beim Laden **alle** Besitzverhältnisse wieder her — auch eine verlorene Heimat.

Das einzige Spielende ist die leere Siedlung: `world->citizen_count == 0` setzt `game_over = 1`. Eine leere Siedlung ist niemandem zu nehmen; ohne Bewohner greift keine Eroberung. Hunger und Überfall können die Bevölkerung auf null bringen, aber kein einzelner Tod und keine verlorene Region beenden den Lauf.

Der Weg dorthin ist erreichbar, nicht wahrscheinlich: Wer eine Region hält und den wachsenden Garnisonen nichts entgegensetzt, verliert die Heimat nach Tagen, nicht nach Stunden. Ohne eigene Region greift niemand an, gleich wie lange die Siedlung steht.
