# Messung: Neue Welt bis Jahr 300 und Laden

**Stand:** d91ae07 (Kern-, Mess- und Bugfix-Commit; die Zahlen entstanden auf genau diesem Stand)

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
| Lauf bis Jahr 300 (`jahr300`) | **3.102 ms** | 3.075 / 3.087 / 3.102 / 3.170 / 3.215 ms |
| Laden eines Saves (`laden`) | **0.383 ms** | 0.375 / 0.383 / 0.383 / 0.388 / 0.402 ms |
| Weltaufbau mit Vorgeschichte (`weltaufbau`) | 2.578 ms | 2.549 / 2.562 / 2.578 / 2.694 / 2.807 ms |

Zustand am Ende desselben Laufs:

| Größe | Wert |
|---|---|
| Jahr | 300 |
| Geschichtszeilen | 244 (Start 24, nach 50 Jahren 72, nach 300 Jahren 244) |
| Save-Größe | 95.118 Byte |

Der Lauf schreibt seine Zeilen selbst: `simcore_longterm_run` legt je Jahr und
Region eine Zeile an, wenn sich Siedlungen oder Herrschaft geändert haben oder
der Ledger einen Bevölkerungsverlust mit Ursache bucht. Die Zahl wächst mit den
Jahren (24 → 244); sie ist nicht durch die Vorgeschichte gedeckelt.

## Nachweis, dass die Zahl etwas bedeutet

Der Benchmark prüft nach dem Laden Hash und Chronik: `simcore_get_hash` der
geladenen Welt muss dem gespeicherten Stand gleichen, `simcore_get_history_count`
muss dieselbe Zahl liefern und das Jahr muss 300 sein. Ohne diesen Nachweis
endet der Lauf mit `BLOCK` und Exit 1 statt mit `ERGEBNIS: PASS`.

Die Chronik selbst ist im Kerntest belegt:
`cpp-core/tests/test_new_world.c` prüft, dass die Zeilenzahl von 50 auf 300
Jahre wächst, dass gespielte Zeilen Jahre zwischen 1 und 300 tragen, dass die
Vorgeschichte negativ zählt und dass Save plus Laden Liste und Hash unverändert
lassen (`./cpp-core/build/test_simcore`, Exit 0).

## Grenzen

- Die Zahlen gelten für diese Maschine und diesen Commit. Ein anderer Rechner
  liefert andere Millisekunden; die Größenordnung (wenige Millisekunden für 300
  Jahre) ist der Punkt, nicht die letzte Stelle.
- Gemessen wird der Kern, nicht der Host. Ob ein Frame pünktlich erscheint,
  belegt der Frame-Lauf (`--new-world-frames`, siehe
  [native-engine](../07-engine/native-engine.md#neue-welt-sichtbar-starten)).
- Der Lauf bis Jahr 1000 ist nicht separat gemessen; die Rechenzeit wächst
  linear mit den Jahren, die Chronik bleibt bei 2048 Zeilen gedeckelt.
