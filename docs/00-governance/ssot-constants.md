# SSOT-Konstanten

Diese Datei ist der Vertrag für Zeit und Zustand. Sie gilt wie eine
physikalische Konstante: Mechaniken dürfen eigene Regeln haben, aber jede Zeit
und jeder Zustand hat genau eine Quelle. Zwei Quellen dürfen kombiniert werden;
dieselbe Größe wird nie aus beiden addiert.

## Eine Uhr

- `world->tick` ist die einzige Simulationszeit des Kerns. Init setzt sie auf
  null, der Tick-Befehl erhöht sie, Load übernimmt sie. Kein anderes Feld zählt
  die Zeit mit.
- Die Dauer eines Ticks und die Tickzahl je Tag stehen in
  `content/kernel.json`. Der Kern rechnet mit `ticks_per_day`; Minuten sind
  Darstellung und werden nicht als zweiter Zustand gespeichert.
- Der Kern liest keine Wanduhr. `GetTime()` und die Bildrate gehören dem Host
  und dürfen nur Anzeige, Animation und Belege steuern. Sie fließen in keinen
  Tick, keinen Hash und kein Save.
- Sonderregeln (Schlaf, Reise, Mahlzeit, Arbeitszyklus, Geschossflug,
  Überfallankunft) sind Tickzahlen aus demselben Takt. Sie sind Zeitfenster,
  keine eigenen Uhren.

## Ein Normalizer

- `world_day_of_tick()` in `simcore/src/world_core.c` ist die einzige
  Umrechnung Tick zu Tag. `simcore_get_day`, Wissen, Druck, Garnison und
  Überfall fragen dort.
- Keine Regel teilt selbst durch `ticks_per_day`. Das gilt auch für neue
  Mechaniken: erst den Normalizer erweitern, dann aufrufen.
- Der Tageswechsel läuft genau einmal, wenn `tick % ticks_per_day == 0`.
  `world_step_day` wird nur vom Tick-Pfad aufgerufen.

## Keine zweite Zeit im Save

- Save-Slot 24 trug früher den RNG-Zähler. Er ist heute ein Spiegel des Ticks:
  `serialize_world` schreibt den Tick, `simcore_load` verlangt Gleichheit. Ein
  abweichender Wert ist ein defekter Stand, kein zweiter Zeitstand.
- Es gibt kein `rng_counter`-Feld mehr im Weltzustand. Ein späterer Counter-RNG
  darf je Stream einen Zähler führen; der ist kein Zeitstand und wird nicht als
  Tick interpretiert.

## Ein Zustand, eine Quelle

- Die Tagesration bucht genau ein Lager (`settlement_store`). Ein zweites
  Vorratszelt wird bei `create_site` abgewiesen; auch `world_load_sites` weist
  einen manipulierten Save mit zwei Zelten ab. Der Laufzeittest in
  `cpp-core/tests/test_store.c` durchläuft diesen Save samt Prüfsumme.
- Was Bürger seit dem letzten Tageswechsel gegessen haben, steht in
  `citizens_fed_milli` und wird gegen die Tagesration verrechnet. Der
  Tageswechsel bucht nur den Rest.
- Wissen bucht eine Erkenntnis und ihr Experimentmaterial einmal;
  `test_knowledge.c` prüft `known == events` und den einmaligen Materialabzug.
- Garnison ist Basis plus ein Wachstumsschritt je sechs Tage; `test_pressure.c`
  prüft den Schritt genau, nicht nur steigend.
- Arbeit bucht eine Ladung genau einmal: am Ort weg, im Lager dazu. Bestände
  mehrerer Stätten werden für Anzeigen summiert, nicht als zwei Buchungen
  desselben Transfers.

## Tot ist tot

- Hunger und Überfall entfernen den Bürger aus dem Zustand; `deaths` zählt ihn
  genau einmal. Es gibt keine Wiederbelebung und keinen zweiten Tod.
- `cpp-core/tests/test_raid.c` lässt erst den Überfall und danach den Hunger
  schreiben: `deaths` entspricht genau der Zahl der entfernten Bürger.
- Ein zweiter Tageswechsel findet den Toten nicht mehr. Das Spielende hängt an
  `citizen_count == 0`, nicht an einem zweiten Todesfeld.
- `cpp-core/tests/test_migration.c` prüft Tod, Entfernung, Bilanz über Save und
  Load sowie den Satz „Ein Toter bleibt tot“.

## Durchsetzung

| Prüfung | Ort |
| --- | --- |
| Zeitkonstanten und Quellregeln | `scripts/verify_ssot.py` |
| Verhalten von Tag, Ration und Tod | `make -C cpp-core test` |
| Mehrquellen-Laufzeit | `test_store.c` (zweiter Lager-Save), `test_raid.c` (Überfall und Hunger), `test_pressure.c` (Druck je Region, Garnisonsschritt) |
| Pflicht vor jedem Commit | `scripts/preflight.py` ruft den SSOT-Verifier |
| Dauerwache | CI-Schritt „SSOT-Konstanten prüfen“ |

Der Verifier ist absichtlich klein: Er liest `content/kernel.json` und die
Kernquellen, baut nichts und braucht kein Netz. Ein Verstoß ist BLOCK.
