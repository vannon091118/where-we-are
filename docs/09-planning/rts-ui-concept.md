# RTS-Oberfläche: Befund, Konzept und Batch-Plan

Stand 28.11.2026. Grundlage ist der tatsächlich laufende Stand: `main` mit der
Zehn-Tage-Scheibe über `preview/server.py`, der echte `simcore_cli`-Kern hinter
jeder Zahl. Kein Satz hier ist eine Behauptung über ungeprüften Code.

## 1. Befund: was wirklich da ist

- **Simulation:** C11-Kern in `simcore/`, C++-Brücke in `cpp-core/`, 335
  Kernprüfungen, `simcore_cli` als Host. Bürger, Bedürfnisse, Arbeit an Stätten,
  Rezepte, Räume, Lager, Regionen, Geschosse — alles im Kern, nicht in der UI.
- **Defold:** `game.project`, `main/main.collection`, `main/main.script` und die
  Native Extension sind Archiv (D-79). Ein nativer Build (bob/Editor,
  Android oder HTML5) ist kein Ziel mehr; D-34/D-49
  sind durch D-71 ersetzt. Die Oberfläche entsteht im Raylib-Host ([M5](m5-scope.md)).
- **Raylib-Host:** Seit M3.3 öffnet `host/build/where-we-are-host.exe` ein
  Fenster mit 480×270-Renderpuffer und ganzzahliger Letterbox. Die UI zeigt
  Status, Welt, Inspektor und Werkzeugleiste aus Kern-Views in Pixel Operator
  8/16 px; Figur, Site und Raum sind per Klick wählbar, und die Ursache steht
  direkt am Objekt. „Arbeit“ weist Person 1 an Site #4 zu, „Bauen“ baut den
  ausgewiesenen Bauplatz 7,0 als Weg; beide Aktionen laufen über
  `SIMCORE_CMD_ASSIGN_WORK` und `SIMCORE_CMD_BUILD_ROOM`. S1/S2 bleiben
  byte-identisch, S3 ist mit drei Zielbildern belegt. Kamera und Karte liefert
  M4; freie Platzierung und Arbeit am Weltklick bleiben M5.
- **Laufende Oberfläche:** `preview/` (Canvas, HTML, ES-Module) über denselben
  Kern. Das ist weiterhin die vollständige Bedienoberfläche (eingefroren, D-75); der Raylib-Host
  liefert belegte M1-/M2-/M3.1-/M3.2-/M3.3-Sequenzbilder, Auswahl/Lage sowie
  Arbeit und einen festen Bauplatz.
- **Bedienstruktur vor diesem Batch:** Welt in der Mitte, Arbeit als Panel,
  Werkzeugleiste unten. Es fehlten Kontextinspektor und Ereignisbereich; die
  Auswahl einer Person endete in einer Textzeile, Stätten und Räume waren gar
  nicht inspizierbar.

## 2. Konzept: Welt zuerst

Drei feste Zonen, keine scrollende Verwaltungsseite:

1. **Statusleiste oben** — Vorgeschichte, Tag mit Fortschritt, Lager, Hunger,
   nächstes Ziel, letzte Meldung. Nur was eine Entscheidung trägt.
2. **Welt in der Mitte** — größter Bereich, direkt bedienbar. Person antippen
   wählt sie (`select`-Command), Stätte antippen zeigt ihren Bestand, Raum
   antippen seine Lage. Die Welt bleibt Bedienfläche, nicht Hintergrundbild.
3. **Spalte rechts: Lage und Auswahl** — „Lage" ist die Ereignisliste aus dem
   Snapshot (Lager zu klein, Hunger, ohne Arbeit, Beeren an der Staude), jeder
   Eintrag führt zur Ursache. „Auswahl" ist der Kontextinspektor: bei Personen
   Tätigkeit, Arbeitsplatz, Rezept, Erfahrung, Hunger und Erholung; bei Stätten
   Bestand und Arbeiterzahl; bei Räumen Art, Größe und Feld.
4. **Werkzeugleiste unten** — Arbeit, Bauen, Weltkarte, Raster, Sicht, Zeit,
   Neustart. Die Bauliste ist zu, bis „Bauen" sie öffnet; auf der Weltkarte
   immer zu.

Auf schmalen Geräten wird die rechte Spalte zur Schublade mit dem Griff „Lage"
und einer Zahl offener Punkte. Keine winzigen Ziehgriffe, kein Desktop-Fenster
im Telefonformat.

## 3. Regeln, die im Code gelten

- Die UI liest Snapshots und sendet Commands. Keine Simulationswahrheit in JS:
  Bestände, Hunger, Handlungen und Tagesfortschritt kommen aus dem Kern.
- Handlungsnamen stehen einmal in `preview/lib/state.js` (`ACTIONS`) und sind
  die Reihenfolge von `simcore_citizen_action_t`. Vorher lagen sie doppelt in
  `selection.js` und im Inspektor.
- Ein leerer Wert wird als leer benannt („Rezept: keins", „Arbeitsplatz: ohne
  Arbeit"), nicht als `0` ausgegeben.
- Abgelehnte Commands zeigen ihren Status; die Meldung ist Daten, kein Techniktext.
- **Bauen liest den Kern, nicht eine zweite Regel.** `simcore_get_room_type` nennt
  Maße und Preis je Typ, `simcore_plan_room` prüft eine Stelle als Trockenlauf
  derselben Funktion, die `simcore_build_room` benutzt (`room_rule()` in
  `simcore/src/world_rooms.c`). Die Seite fragt `POST /api/plan` beim Wählen und
  nach jedem Bau; das Zeichenraster (`.` baubar, `o` belegt/außerhalb, `m`
  Material fehlt, `s` kein Lager) malt die Punkte und liefert den Ablehnungsgrund.
- **Gelände prüft die Seite allein, weil der Kern es nicht kennt.** Wasser, Fels
  und Wald entstehen als Darstellung aus dem Seed (`preview/lib/world-look.js`);
  `terrainProblem` in `preview/lib/rooms.js` sagt das im Kommentar. Sobald das
  Gelände im Kern liegt, fällt diese Sonderprüfung weg.

## 4. Batch-Plan

| Batch | Inhalt | Stand |
| --- | --- | --- |
| 0 | Grundfläche: Statusleiste, Welt, Werkzeugleiste, Bühne ohne Streckung | erledigt (Zyklus 21) |
| 1 | Welt und Interaktion: Auswahl, Kontextinspektor, Lage/Ereignisse, Bauliste als Klappe | erledigt (Zyklus 22) |
| 2 | Bauen: Platzierungsvorschau, Rasterregeln, Rauminspektor mit Belegung | erledigt (Zyklus 23) |
| 3 | Bevölkerung und Arbeit: Zuweisung je Person, Ursachen bei ausbleibender Produktion | offen |
| 4 | Wirtschaft: Lagerkapazität, Transporte, Engpässe als Kette | offen |
| 5 | Fenster und Tastatur: andockbare Panels, Mehrfachauswahl, Kürzel | offen |
| 6 | Grafik und Qualität: Geländeübergänge, Silhouetten, Kontrast, Regressionen | offen |
| 7 | Native Oberfläche auf denselben Snapshots | entfällt für Defold (D-79); Raylib-Host ist M5 |

## 5. Belege zu Batch 2

Die drei Bilder stammen aus der laufenden `preview/` gegen den echten Kern
(Seed 20261128, Tag 1). Sie liegen im Baum, nicht in einem Arbeitsordner:

![Platzierungsmodus mit markierten Feldern und Kosten aus dem Kern](bilder/batch2-1-platzierung.png)

![Angenommene Platzierung: Raum im Snapshot, Inspektor zeigt Art, Größe und Feld](bilder/batch2-2-angenommen.png)

![Abgelehnte Platzierung: Grund „Belegt oder außerhalb der Region — sagt der Kern."](bilder/batch2-3-abgelehnt.png)

## 6. Offene Punkte, klar benannt

- **Native Defold-GUI fehlt.** `main/main.script` führt Ticks und Touch aus, hat
  aber noch keine GUI-Szenen. D-79 erklärt Defold zum Archiv; die fehlende
  Spiel-UI ist M5 im Raylib-Host ([m5-scope.md](m5-scope.md)), nicht ein
  Defold-Batch.
- **Bauen ist da, Belegung je Raum noch nicht:** Seit Zyklus 23 liefern
  `simcore_get_room_type` und `simcore_plan_room` Maße, Preis und Zellbelegung.
  Was weiter fehlt, sind Arbeiter je Raum und laufende Produktion je Werkstatt —
  eigene Read-Views, bevor der Rauminspektor sie zeigt (Batch 3).
- **Gelände steht nur in der Darstellung.** Wasser, Fels und Wald sind aus dem
  Seed gezeichnet, nicht Teil des Kernzustands. Deshalb prüft die Seite diese
  Zellen selbst, während Belegung, Grenze und Material aus dem Kern kommen. Ein
  eigener Batch muss das Gelände in den Kern holen; bis dahin ist die Trennung
  hier benannt und nicht versteckt.
- **Desktop-Breite ist geprüft.** Mit `page.setViewportSize(1280, 800)` misst
  die Seite die breite Spalte: Welt links, „Lage" rechts, Werkzeugleiste in
  einer Zeile, `.goal` sichtbar. Die Belege in Abschnitt 8 sind in dieser
  Breite aufgenommen; auf Telefonbreite bleibt die rechte Spalte die Schublade
  mit dem Griff „Lage".
- **Kein Fenstermanager.** Die rechte Spalte ist bewusst eine Spalte, kein
  frei schwebendes Fenstersystem: erst wenn Batch 5 kommt, wird daraus ein Dock.
- **Keine Zeitstufen im Kern.** `Schritt`, `Tag`, `Rasch`, `Eilig` ändern nur den
  Befehlstakt der Seite; der Kern kennt keine Geschwindigkeit.

## 7. Belege zu Zuwanderung und Vorratslage

Drei Bilder aus der laufenden `preview/` gegen den echten Kern (Seed 20261128),
aufgenommen auf Telefonbreite (rund 408 CSS-Pixel). `.goal` ist dort
ausgeblendet, die Aussage steht deshalb in Panel und Lage.

![Zuwanderungsleiste am Start: 48 aufnehmbar, 0,9 Vorrat je Person](bilder/batch3-1-zuwanderung.png)

![Drei Zuwanderer sind angekommen: acht Personen, Lager von 42,0 auf 39,4](bilder/batch3-2-ankunft.png)

![Vorrat leer, Stufe „Sterben", kein Spielende: Tag 2, Lager 0,0, Lage nennt den Tod am Tageswechsel](bilder/batch3-3-hunger-kein-ende.png)

## 8. Belege zu Druck und Besatzung

Vier Bilder aus der laufenden `preview/` gegen den echten Kern (Seed 20261128),
aufgenommen in Desktop-Breite (1280 × 800). Jede Zahl kommt aus dem Snapshot;
die Lage nennt beide Drücke in einer Zeile.

![Expansion erzeugt Druck: eine eigene Region, Garnison 23 gegen Verteidigung 7, Stufe „überdehnt"](bilder/batch4-1-expansion.png)

![Stagnation eskaliert: 13 Tage ohne neue Region, Stufe „kritisch", Vorrat gedeckt](bilder/batch4-2-stagnation.png)

![Vorrat leer, fünf Tote, Tag 5 — kein Spielende: Status bleibt „playing", das Overlay bleibt aus](bilder/batch4-3-vorrat-leer.png)

![Historischer Beleg vor D-73: Besatzung als Overlay. Seit D-73 ist Besatzung kein Spielende; das Overlay erscheint nur noch bei null Bewohnern.](bilder/batch4-4-eroberung.png)


## Weltbild: Systemzustände ohne Verwaltungsmenü erklären

Die RTS-Oberfläche bleibt weltzentriert. Die Karte ist nicht nur ein Hintergrund für Panels: Bewohner, Arbeitsplätze, Möbel, Lager, Waren, Wege, Transporte und Armeen sind direkt auswählbare und verständliche Weltobjekte.

- Eine Arbeitsmeldung führt zum Arbeitsplatz und zeigt den tatsächlichen Engpass.
- Eine Transportmeldung führt zu Lot, Träger, Quelle oder Ziel.
- Ein militärischer Hinweis führt zur Formation oder zum Ort der Schlacht.
- Auswahl und Inspektor erklären Zustand, Ursache und mögliche Befehle; sie ersetzen nicht die sichtbare Handlung.
- Stadtbau, Produktion, Marsch und Kampf bleiben gleichzeitig im Weltbild aktiv. Ein Panel darf die Simulation nicht in einen separaten Modus schalten.

Kleine Sprites und niedrige LOD-Stufen sind Teil des Konzepts. Auf weiter Sicht dürfen Details vereinfacht und viele Figuren visuell verdichtet werden; wichtige Bewegungsrichtungen, Formationen, Ladungen und Engpässe müssen erkennbar bleiben. Beim Heranzoomen werden dieselben Weltentitäten aufgelöst. Die Regeln dafür stehen im [visuellen Stil- und Lesbarkeitsvertrag](../01-vision/visual-style-contract.md).

Die UI führt keine Regeln ein. Sie liest Kern-Snapshots und sendet Commands. Ein sichtbarer Zustand muss aus denselben Weltzuständen stammen wie seine Buchung und sein Event.
