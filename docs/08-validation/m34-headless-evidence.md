# M3.4 — Bedürfnisse und Wissen (headless)

Stand 28.11.2026. M3.4 prüft zwei Dinge am echten Kern: **S5** die
Bedürfniskette Hunger → Essen → Ruhen, **S6** die physische Kette
Holz/Stein/Eisen bis zum Barren sowie Wissen → Tageswurf → Erkenntnis →
freigeschaltetes Rezept. S5/S6 sind JSON-Zustände aus `simcore_cli`; die
sichtbare Fläche und die drei Auflösungen werden separat in
[M3.4 sichtbar](m34-visible-evidence.md) belegt. Die M3.1–M3.3-Artefakte
und ihre PNGs bleiben unverändert.

## S5 — Hunger, Mahlzeit, Ruhe

Start: fünf Personen, Lager 42.000 Milli Beeren, Tick 0/Tag 0,
Starthash `78f2dc9806a5f732ce4bf2cb605e658918185b66fdad36c176292ce2916496a3`.

| Tick | Beobachtung | Beleg |
|---:|---|---|
| 10 | Person 5 ist von 250 auf über 300 Erholung gestiegen; Aktion `RESTING` (4) | `ruhe` |
| 90 | mindestens eine Person ist auf dem Weg zum Essen oder isst; `provisions.fed > 0`; Lager unter 42.000 | `essen` |
| 100 | alle fünf Personen haben eine Mahlzeit erhalten; `fed = 4.375`; Lager **37.625**; Tag 0 | `gesaettigt` |

Die Mahlzeit ist keine Spielereingabe: Der Kern wählt `TO_FOOD` aus dem
Hunger, bucht am Feuer eine Ration aus dem Lager und kehrt zur Arbeit zurück.
`citizens_fed_milli` wird neu als `provisions.fed` gelesen; es ist dieselbe
Buchung, die die Tagesration verrechnet, kein zweiter Speicher.

Endhash S5: `a8c296912707233c022f08076d489218c5879f727d3d8f48abf655e66bdea30c`.

## S6 — physische Kette Holz, Stein, Eisen

Dasselbe Startlager, zusätzlich eine Schmiede #10. Alle acht Rezepte und
alle Materialposten kommen aus `content/`; der Kern prüft und bucht sie
gemeinsam. Es gibt keine `add`-Buchung nach Tick 0 und keinen direkten
Lots-Zugriff.

| Phase | Tick | Buchung |
|---|---:|---|
| Nahrung am Busch | 1.000 | fünf Personen arbeiten am Busch; Lager 42.000 → **86.125** Beeren |
| Rohstoffe sammeln | 1.340 | Äste 60 → **6.060**, Stein 80 → **6.080**, Feuerstein 10 → **5.010**; Ast/Stein von ihren Stätten getragen, Feuerstein über `hand_gather_flint`; Baum 24.000 → **18.000** Äste |
| Spitzhacke, Amboss, Holz | 1.405 | Ast 6.060 → **4.060**, Stein 6.080 → **80**, Feuerstein 5.010 → **4.010**; Holz **2.000**, Spitzhacke **1.000**, Amboss **1.000**; zwei Fällungen am Baum 18.000 → **16.000** Äste |
| Holzkohle | 1.455 | Holz 2.000 → **0**, Holzkohle **1.000** |
| Erz hauen | 1.520 | Eisenerz **2.000**; die Spitzhacke bleibt Werkzeug |
| Barren schmieden | 1.600 | Erz 2.000 → **0**, Holzkohle 1.000 → **0**, Eisenbarren **1.000**; Amboss bleibt Werkzeug |
| Wissen | 3.400 | Extraktionspool **9.510**; Erkenntnis **Verzimmerter Schacht** (id 4, `known = 1`) |
| Rezept benutzen | 3.415 | Der Verzimmerte Schacht verbraucht sechs Holz aus laufender Fällung; Eisenerz 58.000 → **67.680**; Rezept 14 ist frei, liefert bei Fähigkeit 384 statt der Basis zwei Erze **9.680**; die lange Fällphase zehrt den Baum von 16.000 auf **0** Äste |

Rezeptkette (Materialposten aus `content/recipes/*.json`):

| Rezept | Stätte | Werkzeug | Inputs | Output |
|---|---|---|---|---|
| `stone_pick` | `clear_ground` | — | Ast 1, Stein 2, Feuerstein 1 | Spitzhacke 1 |
| `anvil` | `clear_ground` | — | Stein 4, Ast 1 | Amboss 1 |
| `charcoal` | `firepit` | — | Holz 2 | Holzkohle 1 |
| `iron_bar` | `forge` | Amboss | Eisenerz 2, Holzkohle 1 | Eisenbarren 1 |
| `hand_gather_flint` | `stone_scatter` | — | — | Feuerstein 1 |

Der Stein wird vorher mit echter Arbeit von `stone_scatter` ins Lager
getragen; Holz entsteht am Baum, Erz an der Erzstätte. Die Spitzhacke ist
nach dem Bau im Lager und wird beim Erzhauen nicht verbraucht. Der
Verzimmerter Schacht ist erst nach Pool ≥ 8.000 und dem Tageswurf frei; erst
dann nimmt der Kern die Zuweisung an und verbraucht sechs Holz. Der Ertrag
ist nicht fest: `9.680` statt `2.000` kommen aus der Regel „Ertrag ×
(100 + Fähigkeit) / 100", hier Fähigkeit 384 (Können 4 + Pool 380); die Basis bleibt zwei Erze.

Endhash S6: `c2c712749289847dcb40625f0d174bc0116c446f7a142a2db91110b6f625bfe8`.

Diese Werte stammen aus dem Lauf vom 03.12.2026 mit dem aktuellen Kern; beide
Belege sind über `--repeat` byte-identisch. Der Baum startet mit 24.000 Ästen,
verliert bei jeder Fällung einen Ast und wächst nicht nach; `chop_log` verbraucht
den Ast am Baum, nicht aus dem Lager. Die früheren Werte
(`221ebda2…`/`04911823…`/`424a6c62…`) gehören zum Stand davor und stehen als
Historie in Roadmap und Änderungsprotokoll.

## Verifikation

```bash
python scripts/verify_m34.py --repeat
python scripts/verify_m34_visible.py --repeat
```

Der Verifier baut die Startwelt aus `content/`, definiert die acht Rezepte
über `recipe`/`recipe_input`, spielt S5 und S6, prüft jede Buchung, die
Hunger-/Ruheaktionen, `provisions.fed`, Wissenspool, Tagwurf,
Freischaltung und die beiden Hashes. `--repeat` verlangt byte-identische
JSON-Belege. Belege:
[m34-s5-headless.json](../09-planning/bilder/m34-s5-headless.json) und
[m34-s6-headless.json](../09-planning/bilder/m34-s6-headless.json).

## Grenze

S5/S6 bleiben **headless** belegt. Die sichtbare M3.4-Fläche ist ein eigener
Nachweis über S4 und ersetzt diese Läufe nicht. S1/S2/S3 wurden nicht neu
erzeugt; ihre Artefakte bleiben byte-identisch. Kamera, Karte und eine
+frei bedienbare Rezeptauswahl bleiben offen.
