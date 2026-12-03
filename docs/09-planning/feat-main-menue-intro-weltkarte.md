# Feature: Hauptmenü, Intro, dynamische Weltkarte

Branch: `feat/main-menue-intro-weltkarte-sicherheitsnachweise` (Git erlaubt
keine Leerzeichen und Kommas; das ist die Uebersetzung des Auftragsnamens).
Stand 03.12.2026. Dieser Plan ist die Arbeitsgrundlage des Branches; gemergt
wird erst, wenn alle Tasks ihr Abnahmekriterium erfuellen.

## Bestand (nicht neu bauen)

- `simcore_longterm_run` rechnet Regionen, Bevoelkerung, Vorraete, Handel,
  Krieg, Beute, Schaden, Siedlungswachstum und Wanderung ueber bis zu 100.000
  Jahre, mit Spur je Jahr und Regionsbilanz. Ein 100-Jahres-Intro ist ein
  Aufruf mit `years = 100`, kein zweites Modell. Belegt am 03.12.2026:
  `init` + `longterm 61 100 15` liefert Jahr 61 bis 161, 28 Kriege, 47
  Handelsfahrten, 12 Wanderungen, 2 Siedlungen, 32 Umweltlagen,
  `traceDigest 033f168f956b415e`, 1200 Regionen-Jahre.
- `world_terrain.c` erzeugt Gelaende aus Seed und Wertrauschen, inklusive
  Fluessen. Eine neue Karte je Lauf ist ein neuer Seed, kein neuer Generator.
- Der Host besitzt Kamera, Karte, HUD, Auswahl und ein Save-Menue
  (`host/save_menu.c`). Das Hauptmenue ist eine Erweiterung dieses Pfads.
- `world_history.c` und `world_regions.c` halten Vorgeschichte und Regionen.
- Details stehen dort, nicht hier: [Langzeit-Welt](../05-simulation/longterm-world.md),
  [Ressourcen](../06-data/resource-inventory.md),
  [Gelaende und Karte](../07-engine/native-engine.md).

## Arbeitsweise

- Ein Task je Commit, Commit-Body als Changelog, Identitaet VANNON091118.
- Jeder Task: Owner, betroffene Zustaende, Abhaengigkeit, Abnahmekriterium.
- Belege entstehen im Task, nicht am Ende: Verifier, Bild aus der Engine,
  Eintrag in `docs/08-validation/`.
- Kein Parallelsystem: neue Werte gehoeren in `content/`, neue Zustaende in
  den Kern, die Anzeige liest nur.

## Tasks

### T1 — Plan und Branch (erledigt)

Branch angelegt, Altbestaende geprueft und entfernt, Plan geschrieben.
Abnahme: Branch existiert, `main` bleibt unberuehrt.

### T2 — Planet-Wrap in der Karte

Die Karte ist eine Roehre: `x` laeuft am Rand auf die andere Seite, `y` nicht.
Die Anzeige projiziert sie als Oval (aufgeschnitten und ausgerollt).
Abhaengig von: nichts. Betroffen: `world_terrain`, Kartenansicht, Kamera.
Die Naht gehoert dem Sampler in `world_terrain`, nicht der Anzeige: die Kamera
fragt nur, die Karte zeichnet nur. `FIELD_WORLD` liegt heute in sieben Dateien
(`live_actions`, `live_build`, `live_draw`, `world_chunks`, `world_entities.h`,
`world_roof_view`, `world_rooms_view`); T2 gibt der Konstante einen Owner
(geplant: eine eigene Kopfdatei unter `host/`, Name `field_geometry.h`) und
zieht alle sieben nach.
Abnahme: eine Abfrage an `x = -1` liefert dasselbe Feld wie `x = breite - 1`;
zwei Nachbarfelder ueber die Naht haben zusammenhaengendes Gelaende; ein
Verifier prueft die Naht an allen Zeilen; Bild der Naht. Weil der Generator
seine Form aendert, gehoert dazu eine Generatorversion (D-77) und das
Neu-Binden von Paritaet, Golden und Belegen im selben Task (V-47).

### T3 — Neue Karte je Lauf

Jeder Lauf zieht einen Seed; Biom- und Materialgewichte verteilen Gelaende,
Wald, Wasser und Erz. Nord- und Suedrand werden Eis und Schnee, die Mitte
gemaessigt. Baeume tragen Holz, Wasser traegt Fisch.
Abhaengig von: T2. Betroffen: `world_terrain`, `content/resources.json`,
`content/sites.json`, Kartenansicht.
Abnahme: zwei Seeds erzeugen verschiedene Karten; jede Karte hat Eis an beiden
Raendern; Holz nur an Baeumen, Fisch nur an Wasser; Verteilungstest ueber
mindestens 16 Seeds mit Toleranzband. Die Pole sind zugleich der Rand von `y`:
dort darf kein Wrap entstehen, und der Test prueft Eisband und `y`-Grenze
gemeinsam, damit T2 (nur `x` laeuft um) und T3 sich nicht widersprechen.

### T4 — Unterirdisches Erz und Vertikalitaet

Erz ist auch ohne Berge findbar, aber teurer und langsamer: Tiefe, Weg und
Zeit gehen in den Preis ein. Abhaengig von: T3. Betroffen: `world_work`,
`content/recipes.json`, Erzabbau.
Abnahme: ein Erzvorkommen ohne Berg ist abbaubar; die Kosten liegen ueber
einem gleich grossen Vorkommen an der Oberflaeche; ein Test belegt beides.

### T5 — 100-Jahres-Intro

Beim Start laeuft `simcore_longterm_run` mit `years = 100` ueber die neue
Karte, bevor der Spieler eingreift. Die sichtbaren Weltveraenderungen
(Bevoelkerung, Siedlungen, Grenzen, Kriege) stammen aus diesem Lauf.
Abhaengig von: T3. Betroffen: Startpfad im Host, `world_longterm`.
Der View des Langzeitlaufs ist eine Summe, keine Karte. T5 braucht deshalb
einen ausdruecklichen Datenpfad: Regionen und ihre Zustaende werden auf
Kartenkacheln abgebildet (Region je Kachel, Werte gelesen, nicht neu
gerechnet), und die Anzeige liest nur diese Abbildung.
Abnahme: derselbe Seed ergibt denselben Zustand und dieselbe Kette; der
Startzustand des Spielers bleibt unberuehrt; die Karte nach 100 Jahren zeigt
die Regionen aus dem View (Stichprobe: Bevoelkerung je Region gleich View);
ein Bild zeigt die Welt nach 100 Jahren.

### T6 — Armeen und Schlachten sichtbar

Kriege aus dem Langzeitlauf werden als ziehende Armeen und Schlachtfelder
dargestellt; nach einer Schlacht veraendert sich das Gelaende (Narben,
zerstoerte Baeume, verwuestete Felder). Abhaengig von: T5. Betroffen:
Kartenansicht, `world_terrain`, Spur.
Abnahme: jede Schlacht im Trace hat eine sichtbare Spur; die Gelaendenaht
bleibt zusammenhaengend; Determinismus unveraendert.

### T7 — Dorf zu Stadt

Siedlungen wachsen mit der Bevoelkerung sichtbar von Dorf ueber Markt zu
Stadt; die Darstellung liest den Regionszustand, sie erzeugt ihn nicht.
Abhaengig von: T5. Abnahme: drei Stufen im Bild, Stufe folgt der
Bevoelkerungszahl aus dem Kern.

### T8 — History-Log

Jedes Ereignis des Laufs ist als lesbarer Eintrag verfuegbar: Jahr, Region,
Art, Wirkung. Der Log ist aus der Spur abgeleitet und im Spiel lesbar.
Abhaengig von: T5. Abnahme: der Log deckt jedes Jahr mit Ereignissen ab; ein
Test vergleicht Logsumme und Trace-Zaehler; Bedienung ueber eine Taste.

### T9 — Hauptmenue und Intro-Szene

Hauptmenue mit Neuer Lauf (Seed), Fortsetzen, Optionen, Beenden; die
Beschriftungen kommen aus `content/strings.json` (`ui.main.new_game`). Die
Intro-Szene zeigt den 100-Jahres-Lauf als bewegte Karte mit Jahreszahl und
Log-Auszug, ueberspringbar.
Abhaengig von: T5, T8. Betroffen: `host/save_menu.c`, neuer Menuezustand.
Abnahme: Menue erreichbar, ein neuer Lauf startet, Intro laeuft und
laesst sich ueberspringen, Fortsetzen laedt den Save; Bild je Zustand.

### T10 — Nachweise und Doku

Verifier fuer Naht, Seed-Streuung, Intro-Determinismus und Log-Abgleich;
Bilder in `docs/08-validation/`; Doku in `docs/07-engine` und
`docs/05-simulation` nachgezogen.
Abhaengig von: T2 bis T9. Abnahme: alle Verifier Exit 0, Preflight PASS,
Belege im Register gebunden.

## Globale Abnahme

- `main` bleibt unveraendert, bis alle Tasks gruen sind.
- Determinismus: gleicher Seed und gleicher Plan ergeben denselben Hash.
- Kein Zustand in der Anzeige, keine zweite Simulationswahrheit.
- Preflight PASS, Tests gruen, Belege vorhanden.

## Offene Entscheidungen

Nicht hier gefuehrt, sondern im [Entscheidungsregister](open-decisions.md):
V-44 (Kartengroesse und Wrap), V-45 (Narbenstufen), V-46 (History-Log nicht
speichern), V-47 (Referenzseed gegen Spielerseed, Generatorversion). Sie
blockieren nur den Task, der sie braucht.
