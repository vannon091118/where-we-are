# Feature: Hauptmenü, Intro, dynamische Weltkarte

Branch: `feat/main-menue-intro-weltkarte-sicherheitsnachweise` (Git erlaubt
keine Leerzeichen und Kommas; das ist die Uebersetzung des Auftragsnamens).
Stand 03.12.2026. Dieser Plan ist die Arbeitsgrundlage des Branches; gemergt
wird erst, wenn alle Tasks ihr Abnahmekriterium erfuellen.

## Branch-Name

Der Branch heisst `feat/main-menue-intro-weltkarte-sicherheitsnachweise`. Der
Auftrag nannte ihn "Feat, Main menü, Intro, Dynamische Weltkarten intigration
und sichetnachweise"; Git erlaubt weder Kommas noch Leerzeichen noch Umlaute in
Ref-Namen, deshalb die ASCII-Kurzform. Gemeint ist derselbe Branch; `main`
bleibt unberuehrt, gemergt wird erst nach T1-T9.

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

### T2 — Planet-Wrap in der Karte (erledigt)

Die Karte ist eine Roehre: `x` laeuft am Rand auf die andere Seite, `y` nicht.
Die Anzeige projiziert sie als Oval (aufgeschnitten und ausgerollt).
Abhaengig von: nichts. Betroffen: `world_terrain`, Kartenansicht, Kamera.

Naht-Owner ist der Sampler: `simcore/src/world_field.c` mit
`simcore/include/simcore_field.h` wickelt `x` modulo der Breite, klemmt `y` auf
die Randzeile und liefert Hoehe, Material und Biom-Vorbereitung aus derselben
Basisfunktion. Kamera (`host/camera.c`) und Anzeige (`host/world_projection.c`)
nutzen die Helfer aus `host/field_geometry.c`, nicht eine eigene Karte. `FIELD_WORLD` hat einen Owner
(`host/field_geometry.h`); die sieben Kopien in `live_actions`, `live_build`,
`live_draw`, `world_chunks`, `world_entities.h`, `world_roof_view` und
`world_rooms_view` sind ersetzt. `grep -rn "define FIELD_WORLD"` findet genau
eine Zeile.

Abnahme (Stand 03.12.2026 erfuellt): `x = -1` liefert dasselbe Feld wie
`x = breite - 1`, `x = breite` dasselbe wie `x = 0`, inklusive Hoehe und
Material; ueber 80 Zeilen zeigt die Naht 31 Wechsel gegen 25 im Binnenraum
(Toleranz +12). `y = -1` und `y = hoehe` klemmen auf die Randzeilen, Nord und
Sued bleiben verschiedene Zeilen. `--field-check` prueft zusaetzlich den
Kamera-Umlauf (eine volle Breite bewegt nichts, ein Feld darueber landet
gegenueber), die Klemmung an beiden Polen, die Projektion (beide Schnittkanten
fallen auf denselben Punkt, der Aequator wird nicht gestaucht), Picking und den
Seed-Vertrag. Belege: [T2-Beleg](../08-validation/t2-planet-wrap.md),
`raylib-t2-seam.png`, `raylib-p4-world-20.png`.

Polar-Abnahme (T2/T3 gemeinsam): der Rand von `y` ist der Pol, kein Umlauf. T2
belegt die Klemmung und die Biom-Vorbereitung am Rand; T3 belegt Eis- und
Schneeguertel sowie die Gewichte. Kein Test darf `y` umlaufend sampeln.

Weil der Generator seine Form aendert, gehoert dazu die Generatorversion 2
(D-81) und das Neu-Binden von Paritaet, Golden und Belegen im selben Task
(V-47). Referenzlaeufe behalten den Referenzseed 20261128; `simcore_seed_player`
zieht einen eigenen Seed, die Welt-API nimmt ihn erst mit T3 an.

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

Mit T3 zu beheben (im T2-Audit gefunden, dort bewusst nicht gefixt, weil es
eine neue Generatorversion und die Neubindung von Paritaet/Golden/Belegen
braucht):

- Das Feuchte-Rauschen teilt die Breite durch 20 und 10; 128 geht darin nicht
  auf (120 von 128 Spalten), die letzten acht Spalten wiederholen Zelle 0.
- `smooth1000` in `world_terrain_noise.c` teilt durch 1e9 statt durch 1e6; das
  Rauschen ist dadurch stueckweise konstant je Zelle.
- Der Kommentar in `simcore/include/simcore_field.h` behauptet weiter, Kamera
  und Anzeige riefen den Sampler, und ein Spiel-Lauf ziehe schon einen eigenen
  Seed. Beides wird mit der naechsten Generatorversion richtiggestellt; als
  Teil des Kern-Quellstands loest eine Aenderung sonst eine Neubindung ohne
  Wirkung aus.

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
Der View des Langzeitlaufs ist eine Summe, keine Karte. Der Karten-Layer
liest deshalb je Kachel genau einen Regionszustand: die 12 Regionen liegen
im 4×3-Raster, Region `r` deckt die Feldspalten `(r % 4) * 32` bis
`(r % 4) * 32 + 31` und die Feldzeilen `(r / 4) * 27` bis `(r / 4) * 27 + 26`
(die letzte Zeile endet bei 79). Der Host faerbt die Kachel nach Bevoelkerung,
Siedlungen, Grenze und Kriegsstatus und schreibt nichts zurueck; der Kern
bleibt die einzige Quelle. Bei 20 % Zoom genuegt eine Kachel je Region, bei
100 % wird dieselbe Abbildung feiner gezeichnet. Das ist die Skizze fuer den
Karten-Layer; die Regionswerte selbst kommen aus dem Langzeit-View.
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
