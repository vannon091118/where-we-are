# T2-Beleg: Planet-Wrap und Ovalprojektion

Stand 03.12.2026. Dieser Beleg gehört zu D-81 und zu Task T2 des
[Feature-Plans](../09-planning/feat-main-menue-intro-weltkarte.md). Er belegt
Naht, Umlauf, Klemmung an den Polen und die ovale Kartenansicht am echten Host,
nicht an einer Vorschau und nicht im Unit-Test allein.

## Vertrag

- `x` läuft um: Feldspalte `breite - 1` grenzt an Spalte `0`. Der Sampler rechnet
  den Spaltenindex modulo der Breite.
- `y` läuft nicht um: über den Pol hinaus wird auf die Randzeile geklemmt. Dort
  liegen die Eis- und Schneegürtel des Generators; die Abnahme dazu teilt sich
  T2 mit T3.
- Höhe, Material und die Biom-Vorbereitung kommen aus derselben Basisfunktion
  wie das Terrain. Über die Kante gibt es deshalb keinen Sprung und keine
  zweite Wahrheit.
- Feldversion 2 (`SIMCORE_FIELD_VERSION`). Ein Save mit Feldversion 1 wird beim
  Laden abgewiesen, weil sich die Kartenform geändert hat.
- Referenzseed 20261128 für Parität, Golden und Belege. `simcore_seed_player`
  zieht aus Entropie einen eigenen Seed, der nie der Referenzwert ist; die
  Welt-API (`simcore_create`) nimmt noch keinen Seed. Der Vertrag und seine
  Tests stehen hier, das Verdrahten des Startpfads ist T3.

## Ein Owner je Zuständigkeit

| Zuständig | Ort | Aufgabe |
|---|---|---|
| Naht (Kern) | `simcore/src/world_field.c`, `simcore/include/simcore_field.h` | Sampling, Wrap in `x`, Klemmung in `y`, Höhe/Material/Biom |
| Weltmaße | `host/field_geometry.h`, `host/field_geometry.c` | einziger `FIELD_WORLD`-Owner, Oval-Stauchung, Wrap-Helfer, Feldkoordinaten |
| Kamera und Eingabe | `host/camera.c` | Umlauf, Zoom-Anker, Klemmung, Picking-Abbildung |
| Anzeige | `host/world_projection.c` | Streifen je Feldzeile, Weltkopien ab 45 %, eine Übersicht bei 20 % |

`grep -rn "define FIELD_WORLD"` findet genau eine Zeile
(`host/field_geometry.h`). Vorher stand die Konstante in sieben Dateien:
`live_actions`, `live_build`, `live_draw`, `world_chunks`, `world_entities.h`,
`world_roof_view` und `world_rooms_view`.

## Prüfungen im Kern

`cpp-core/tests/test_field.c`, Gruppe `field`, 14 Prüfungen:

| Prüfung | Aussage |
|---|---|
| `sampling over the x seam returns the other side` | `x = -1` liefert Spalte `breite - 1`, `x = breite` Spalte `0`, jeweils mit Terrain, Höhe, Material und Biom |
| `the seam reports itself without moving the value` | das Sample markiert `wrapped_x` und die aufgelöste Spalte |
| `seam pair differs no more than an interior pair` | über 80 Zeilen: 31 Nahtwechsel gegen 25 Binnenwechsel, Toleranz +12 |
| `the poles clamp instead of wrapping` | `y = -1` und `y = höhe` liefern die Randzeilen, nicht die Gegenseite |
| `north and south stay different rows` | Nord- und Südpol sind nicht dieselbe Zeile |
| `height, material and biome derive from the sampled field` | abgeleitete Größen folgen demselben Sample |
| `the equator is tropical and the rim is polar` | die Biom-Vorbereitung passt zur Polarzone |
| `col wraps at the seam` | `simcore_field_col` rechnet für negative und zu große Werte um |
| `row clamps at the poles` | `simcore_field_row` klemmt an beiden Rändern |
| `the field carries generator version 2` | `SIMCORE_FIELD_VERSION == 2` |
| `the reference seed is stable` | Referenzseed ist 20261128 |
| `a player seed is never the reference seed` | gezogener Seed ist nie der Referenzwert |
| `different entropy gives a different player seed` | zwei Läufe ziehen verschiedene Seeds |
| `the same entropy replays the same player seed` | derselbe Spiel-Seed wiederholt sich deterministisch |

`cpp-core/tests/test_store.c` prüft zusätzlich den Ablehnungspfad: ein Save,
dessen Feldblock Version 1 trägt, wird mit `SIMCORE_ERR_SAVE_CORRUPT`
abgewiesen (Prüfung `a save from before the wrap is refused`).

## Prüfungen im Host

`--field-check`, 14 Prüfungen ohne Fenster und ohne Bild:

| Prüfung | Aussage |
|---|---|
| `camera wraps a full turn without moving` | eine volle Breite bewegt die Kamera nicht |
| `camera wraps past the edge onto the other side` | ein Feld über den Rand landet auf der Gegenseite |
| `camera clamps at the north pole` / `south pole` | über den Pol hinaus bleibt die Kamera am Rand |
| `the projection draws both cut edges at the same point` | beide Schnittkanten fallen auf denselben Punkt |
| `the equator is not squeezed` / `the poles are squeezed into the oval` | Stauchung `sqrt(1-lat²)` um die Mitte |
| `the oval is symmetric around the equator` | Nord- und Südhälfte sind gleich breit |
| `a click under the oval lands on the field it shows` | Picking über die Oval-Abbildung |
| `a click left of the map picks the last column` | Eingabe links respektiert den Umlauf |
| `a click above` / `below the map picks the north` / `south pole` | Eingabe über den Rand klemmt |
| `the content seed is the reference seed` | Referenzlauf ist deterministisch |
| `a player seed differs from the reference seed` | gezogener Seed ist ein eigener, kein Referenzlauf |

Ergebnis: `FIELD: PASS (0 offen)`, Exit 0; Gruppe `field: 14 passed, 0 failed`.

## Lauf und Bilder

```bash
./host/build/where-we-are-host.exe --field-check
./host/build/where-we-are-host.exe --map
./host/build/where-we-are-host.exe --world
```

- P2: 128 × 80 Felder, Version 2, Digest
  `eebc8aa3fcb757abcaa8266a2d14581b393a442b867ac8ee892b686b330a760b`
- P4: Hash vor und nach Kamera, Auswahl und Licht
  `5fe004eeddaf8afe035058135c977d74bd67a61c9b70d3a1961d3f37cb9cc421`;
  Klick auf Feld 63/39 liefert Stätte 1
- Nahtbild: [`raylib-t2-seam.png`](../09-planning/bilder/raylib-t2-seam.png),
  Kamera auf Spalte 127/0, 1280 × 720
- Oval bei 20 %: [`raylib-p4-world-20.png`](../09-planning/bilder/raylib-p4-world-20.png)
- `scripts/verify_m4.py` bindet die Bilder über den Pixel-SHA fail-closed;
  `scripts/parity.py` und `scripts/golden.py` binden Kernhash, Startzustand und
  Paritätsvektor im selben Task neu (Freigabe CHG-5).

## Grenzen

Biome mit Gewichten, Eis- und Schneegürtel als eigene Abnahme, Intro, Armeen,
Schlachtfeld-Narben und History-Log sind T3 bis T8 und hier ausdrücklich nicht
belegt. Alte Saves mit Feldversion 1 werden verworfen; das ist gewollt und steht
im Sampler-Vertrag.

## Offen für T3 (im Audit gefunden, hier nicht gefixt)

- Das Feuchte-Rauschen teilt die Breite durch 20 und 10; 128 geht darin nicht
  auf (120 von 128 Spalten). Die letzten acht Spalten wiederholen Zelle 0. Der
  Nahtvergleich toleriert das (+12 Wechsel), beweist aber keine
  Lattice-Kontinuität. Fix samt Generatorversion und Neubindung gehört in T3.
- `smooth1000` in `world_terrain_noise.c` teilt durch 1e9 statt durch 1e6; das
  Rauschen ist dadurch stückweise konstant je Zelle. Vorbestehend, nicht T2,
  aber ebenfalls nur mit neuer Generatorversion sauber zu beheben.
- Der Kern-Sampler hat keinen Produktionsaufrufer: Bake liest das periodische
  Feld direkt, Picking nutzt `host/field_geometry.c`. Das ist der dokumentierte
  Vertrag; ein Zusammenführen beider Wege ist ein eigener Task.
- Der Kommentar in `simcore/include/simcore_field.h` behauptet weiter, Kamera
  und Anzeige riefen den Sampler, und ein Spiel-Lauf ziehe schon einen eigenen
  Seed. Beides wird mit der nächsten Generatorversion richtiggestellt: als Teil
  des Kern-Quellstands löst eine Änderung sonst eine Neubindung ohne Wirkung
  aus.
