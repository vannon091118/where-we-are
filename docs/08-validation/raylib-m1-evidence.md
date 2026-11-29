# M1-Beleg: Host-Sequenz über das C-ABI

> **Historisch.** Der Host-Modus M1 wurde bei der Repo-Hygiene entfernt.
> Die Parität unten galt für den damaligen Kern; der heutige Kern erzeugt
> andere Hashes. `scripts/verify_m1.py` prüft stattdessen die bitgleiche
> Reproduktion der CLI-Sequenz gegen die Regressionsbasis
> `docs/09-planning/bilder/raylib-cli-baseline.json`; sie wurde am Commit
> `3c60ee0` aus der damaligen CLI erzeugt und belegt Determinismus, nicht
> Host-Parität.

**Stand:** 28.11.2026. Dieser Beleg gilt für den Raylib-Desktop-Host auf
`raylib-host-m1`. Er belegt eine feste, nicht bedienbare Sequenz; er belegt
keine Platform-Abnahme für Android oder Browser.

## Was läuft

1. `scripts/gen_host_content.py` liest `content/` und erzeugt
   `host/generated_content.h` sowie `host/m1_commands.txt`.
2. `host/sim_host.c` baut dieselbe Welt über `simcore_*` auf: 4 Rezepte,
   8 Entdeckungen, 9 Stätten, 5 Bürger, Arbeit von Bürger 1 am Baum.
3. Der Host führt 144 Ticks aus (ein Tag), rendert Start und Ende und schreibt
   die beiden PNGs plus `raylib-m1-run.json`.
4. `scripts/verify_m1.py` führt `host/m1_commands.txt` mit `simcore_cli` aus
   und vergleicht die echten Hashes mit dem Host-Lauf.

Es gibt keine zweite Simulation im Host. Die Startverteilung steht in
`content/start-state.json` (`startDistribution`); der Preview-Seed und der
Generator lesen dieselben Werte.

## Echte Ausgaben

| Größe | Start | Ende |
|---|---:|---:|
| Tick / Tag | 0 / 0 | 144 / 1 |
| Bürger | 5 | 5 |
| Beeren im Lager (milli) | 42.000 | 87.625 |
| Ast im Lager (milli) | 60 | 6.060 |
| Status | spielt | spielt (`gameOver: 0`) |

| Lauf | Start-Hash | End-Hash |
|---|---|---|
| Host `where-we-are-host` | `528ecc797ecb4382dbb4220cbc9e6911df717ac08bd63aca347a5b66e751cb67` | `19fdcd869ce048993a66972898168e8345dadd58cf6a5d41ed1f85e03e2010a6` |
| `simcore_cli` mit `host/m1_commands.txt` | `528ecc797ecb4382dbb4220cbc9e6911df717ac08bd63aca347a5b66e751cb67` | `19fdcd869ce048993a66972898168e8345dadd58cf6a5d41ed1f85e03e2010a6` |

## Bilder

- [Startzustand](../09-planning/bilder/raylib-m1-start.png): Tick 0, fünf
  Bürger, 42,0 Beeren, 0,1 Ast; Panelraster 3×3, keine Überlappung.
- [Endzustand](../09-planning/bilder/raylib-m1-end.png): Tick 144, Tag 1,
  87,6 Beeren, 6,1 Ast, P1 mit zwei Arbeitszyklen; End-Hash im Fuß.
- [Laufzeitdaten](../09-planning/bilder/raylib-m1-run.json): dieselben Werte
  maschinenlesbar, inklusive Seed, Sequenzdatei und PNG-Pfaden.
- [Sequenz](../../host/m1_commands.txt) und
  [Generator](../../scripts/gen_host_content.py) sind die gemeinsame Quelle.

Die Bilder stammen aus dem echten Fensterpuffer des Hosts
(`LoadImageFromScreen` + `ExportImage`), nicht aus einer Vorschau. Sichtprüfung
erfolgt: 1280×720, keine abgeschnittenen Panels, keine Textüberlappung; die
Umlaute der Ressourcennamen werden für Raylibs Default-Font transliteriert.

## Prüfbefehle

```bash
export PATH="$PWD/tools/w64devkit/bin:$PATH"
python scripts/gen_host_content.py
make -C cpp-core all
make -C host
make -C host run
python scripts/verify_m1.py
```

`verify_m1.py` meldet `M1 PASS` für Hash-Parität, Tick/Tag, Bürger-/Stättenzahl,
`gameOver: 0`, veränderte Ressourcen und beide 1280×720-PNGs.

## Abgrenzung

- Keine Maus-, Tastatur- oder Touch-Bedienung; die Sequenz läuft fest.
- Kein 480×270-Renderpuffer; der folgt in M2.
- Kein Save-Roundtrip in diesem Slice.
- Der Preview-Prüflauf (`66/66`) wurde hier nicht neu ausgeführt; er ist kein
  M1-Beleg.
- Android und Browser bleiben ohne Build und ohne Abnahme.
