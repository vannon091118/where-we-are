# Messung: Neue Welt bis Jahr 300 und Laden

**Stand:** Wüstenphysik-Commit (Trockenheit als Regionszustand, Save-Version 16); die Zahlen entstanden auf genau diesem Arbeitsstand

Beleg für den sichtbaren Einstieg: wie lange der Kern von Jahr 0 bis Jahr 300
rechnet, wie lange das Laden eines gespeicherten Stands dauert und was der
Lauf dabei an Geschichte schreibt. Alle Zahlen kommen aus einem echten Lauf
auf dieser Maschine, nicht aus einer Schätzung.

## Messaufbau

| Punkt | Wert |
|---|---|
| Datum | 04.12.2026 |
| Kernel | `simcore`, C11, `-O2 -fno-fast-math -ffp-contract=off` |
| Befehl | `make -C cpp-core newworld-bench` (baut und startet `build/newworld_bench`) |
| Runden | 5 je Messung, Median der Runden; jede Runde baut die Welt neu |
| Seed | 31, `tick_length` 10, 144 Ticks je Tag, Vorgabe-Nahrung und Ration aus dem Testaufbau |
| Zieljahr | 300 |
| Maschine | Linux-Container (Cloud-VM), ohne Fenster, ohne Grafikbeschleunigung |

Was gemessen wird und was nicht:

- `jahr300` ist die Wanduhrzeit um `simcore_start_world(world, &cfg, 300, &view)`:
  Weltaufbau samt Vorgeschichte und 300 Jahresläufe.
- `laden` ist die Wanduhrzeit um `simcore_load(world, buffer, size)` **ohne**
  Weltaufbau; Aufbau und Vorgeschichte stehen in `weltaufbau` und sind bewusst
  getrennt, weil sie nicht zum Laden eines Stands gehören.
- Der Kern rechnet unverändert ganzzahlig; die Uhr steht außerhalb der
  Simulation. Gemessen wird die CPU-Zeit des Prozesses auf einer ruhigen VM,
  nicht die Bildrate des Hosts.

## Ergebnis vom 04.12.2026

| Messung | Median | Streuung der 5 Runden |
|---|---|---|
| Lauf bis Jahr 300 (`jahr300`) | **3.426 ms** | 3.403 / 3.425 / 3.426 / 3.483 / 3.615 ms |
| Laden eines Saves (`laden`) | **0.390 ms** | 0.384 / 0.388 / 0.390 / 0.390 / 0.393 ms |
| Weltaufbau mit Vorgeschichte (`weltaufbau`) | 2.873 ms | 2.863 / 2.871 / 2.873 / 2.877 / 2.923 ms |

Zustand am Ende desselben Laufs:

| Größe | Wert |
|---|---|
| Jahr | 300 |
| Geschichtszeilen | 219 (Start 25, nach 30 Jahren 57, nach 300 Jahren 219) |
| Save-Größe | 95.166 Byte (Save-Version 16, Regionenblock RGN4) |

Der Lauf schreibt seine Zeilen selbst: `simcore_longterm_run` legt je Jahr und
Region eine Zeile an, wenn sich Siedlungen oder Herrschaft geändert haben oder
der Ledger einen Bevölkerungsverlust mit Ursache bucht. Die Zahl wächst mit den
Jahren (25 → 219); sie ist nicht durch die Vorgeschichte gedeckelt.

## Nachweis, dass die Zahl etwas bedeutet

Die Trockenheit ändert die Zahlen, nicht die Messung: dieselbe Welt trägt seit
Save-Version 16 ein Regionsfeld mehr (12 Regionen × 4 Byte), deshalb wächst der
Save um 48 Byte. Zum Vergleich derselbe Befehl für die sichtbare Welt:
`newworld 20261128 300` endet bei Jahr 300 mit
`hashBefore` `8688a138b39fd37777e98595197b5fa406b1d770f6589392aefec96331652833` und `hashAfter` `f28192da1c81a58af6421bd003cca20e18f5bc8dfe89907330dffbc87aa9ac10` (Seed 31: `0b5ccfddf83592cdf966a782f67b637f35376dad2da1a12d7a1957ce0322c2dc` / `108fa910c932da6bac21ca98352bb2f40e415be9283aa3467918fe94ecb60184`).

Der Benchmark prüft nach dem Laden Hash und Chronik: `simcore_get_hash` der
geladenen Welt muss dem gespeicherten Stand gleichen, `simcore_get_history_count`
muss dieselbe Zahl liefern und das Jahr muss 300 sein. Ohne diesen Nachweis
endet der Lauf mit `BLOCK` und Exit 1 statt mit `ERGEBNIS: PASS`.

Die Chronik selbst ist im Kerntest belegt:
`cpp-core/tests/test_new_world.c` prüft, dass die Zeilenzahl von 50 auf 300
Jahre wächst, dass gespielte Zeilen Jahre zwischen 1 und 300 tragen, dass die
Vorgeschichte negativ zählt und dass Save plus Laden Liste und Hash unverändert
lassen (`./cpp-core/build/test_simcore`, Exit 0, 414 bestanden).
Der Altblock-Test `cpp-core/tests/test_world_save_legacy.c` baut einen RGN2-Save
mit zwölf Zeilen, lädt ihn und vergleicht Jahr, Anzahl und jede Zeile; zwei
Gegenproben halten ihn: dreizehn Zeilen müssen als `SIMCORE_ERR_SAVE_CORRUPT`
abgelehnt werden, und eine geänderte Art im Altblock muss nach dem Laden
ankommen.

## Host-Beleg: die Chronik im Bild

Der Frame-Lauf zeigt die Chronik, nicht nur den Kern:
`host/history_panel.c` zeichnet unten links „CHRONIK Jahr … N Zeilen“ und die
sechs jüngsten Einträge aus `simcore_get_history`; dieselbe Funktion schreibt
sie als JSON (`chronik`, `chronikZeilen`) in
`docs/09-planning/bilder/raylib-newworld-frames.json`. Lauf vom 04.12.2026,
Seed 20261128, Zieljahr 300 (`--new-world-frames 300`, Exit 0):

| Jahr | Bevölkerung | Siedlungen | Chronikzeilen | Pixel-Hash |
|---|---:|---:|---:|---|
| 0 | 2211 | 32 | 29 | `fc4d4d94eb972a09` |
| 30 | 2997 | 39 | 47 | `a93d2ec531395924` |
| 300 | 2862 | 44 | 218 | `ede6eb0a8334060c` |

Die Chronikzahlen sind gegen den Kern geprüft: `newworld 20261128 300` meldet
für dieselben Jahre 29, 47 und 218 Zeilen und dieselben Bevölkerungs- und
Siedlungszahlen. Die Pixel-Hashes haben sich mit dem Panel gegenüber dem Lauf
ohne Chronik geändert; die alten Werte (`5a880d20…`, `4477bf74…`, `858e257f…`)
gelten nicht mehr.

## Grenzen

- Die Zahlen gelten für diese Maschine und diesen Commit. Ein anderer Rechner
  liefert andere Millisekunden; die Größenordnung (wenige Millisekunden für 300
  Jahre) ist der Punkt, nicht die letzte Stelle.
- Gemessen wird der Kern, nicht der Host. Ob ein Frame pünktlich erscheint,
  belegt der Frame-Lauf (`--new-world-frames`, siehe
  [native-engine](../07-engine/native-engine.md#neue-welt-sichtbar-starten)).
- Der Lauf bis Jahr 1000 ist nicht separat gemessen; die Rechenzeit wächst
  linear mit den Jahren, die Chronik bleibt bei 2048 Zeilen gedeckelt.
