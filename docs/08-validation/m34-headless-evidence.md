# M3.4 — Bedürfnisse und Wissen (headless belegt)

Stand 28.11.2026. M3.4 prüft zwei Dinge am echten Kern: **S5** die
Bedürfniskette Hunger → Essen → Ruhen, **S6** die physische Kette
Holz/Stein/Eisen bis zum Barren sowie Wissen → Tageswurf → Erkenntnis →
freigeschaltetes Rezept. Es gibt in diesem Lauf **keinen Fenster-, GPU- oder
Bildpfad**: Die Belege sind JSON-Zustände aus `simcore_cli`. Die M3.1–M3.3-
Artefakte und ihre PNGs bleiben unverändert.

## S5 — Hunger, Mahlzeit, Ruhe

Start: fünf Personen, Lager 42.000 Milli Beeren, Tick 0/Tag 0,
Starthash `221ebda24cef1a05cb4ed80feafcbcf136965b230433a7dc90c4d91d86724ddd`.

| Tick | Beobachtung | Beleg |
|---:|---|---|
| 10 | Person 5 ist von 250 auf über 300 Erholung gestiegen; Aktion `RESTING` (4) | `ruhe` |
| 90 | mindestens eine Person ist auf dem Weg zum Essen oder isst; `provisions.fed > 0`; Lager unter 42.000 | `essen` |
| 100 | alle fünf Personen haben eine Mahlzeit erhalten; `fed = 4.375`; Lager **37.625**; Tag 0 | `gesaettigt` |

Die Mahlzeit ist keine Spielereingabe: Der Kern wählt `TO_FOOD` aus dem
Hunger, bucht am Feuer eine Ration aus dem Lager und kehrt zur Arbeit zurück.
`citizens_fed_milli` wird neu als `provisions.fed` gelesen; es ist dieselbe
Buchung, die die Tagesration verrechnet, kein zweiter Speicher.

Endhash S5: `04911823e3ab0a8b5b3b57497a46c2678c14ec749f0c9ebeca3cd3be8e2a3c91`.

## S6 — physische Kette Holz, Stein, Eisen

Dasselbe Startlager, zusätzlich eine Schmiede #10. Alle acht Rezepte und
alle Materialposten kommen aus `content/`; der Kern prüft und bucht sie
gemeinsam. Es gibt keine `add`-Buchung nach Tick 0 und keinen direkten
Lots-Zugriff.

| Phase | Tick | Buchung |
|---|---:|---|
| Nahrung am Busch | 1.000 | fünf Personen arbeiten am Busch; Lager 42.000 → **76.125** Beeren |
| Rohstoffe sammeln | 1.340 | Äste 60 → **6.060**, Stein 80 → **6.080**, Feuerstein 10 → **5.010**; Ast/Stein von ihren Stätten getragen, Feuerstein über `hand_gather_flint` |
| Spitzhacke, Amboss, Holz | 1.405 | Ast 6.060 → **4.060**, Stein 6.080 → **80**, Feuerstein 5.010 → **4.010**; Holz **2.000**, Spitzhacke **1.000**, Amboss **1.000** |
| Holzkohle | 1.455 | Holz 2.000 → **0**, Holzkohle **1.000** |
| Erz hauen | 1.520 | Eisenerz **2.000**; die Spitzhacke bleibt Werkzeug |
| Barren schmieden | 1.600 | Erz 2.000 → **0**, Holzkohle 1.000 → **0**, Eisenbarren **1.000**; Amboss bleibt Werkzeug |
| Wissen | 3.400 | Extraktionspool **9.510**; Erkenntnis **Verzimmerter Schacht** (id 4, `known = 1`) |
| Rezept benutzen | 3.415 | Holz 23.000 → **17.000**, Eisenerz 58.000 → **67.680**; Rezept 14 ist frei, verbraucht sechs Holz und liefert bei Fähigkeit 384 statt der Basis zwei Erze **9.680** |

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

Endhash S6: `424a6c62fed1554c8c05b20eaed1c743374e0b525d8e069ac67646ed16a4b5bb`.

## Verifikation

```bash
python scripts/verify_m34.py --repeat
```

Der Verifier baut die Startwelt aus `content/`, definiert die acht Rezepte
über `recipe`/`recipe_input`, spielt S5 und S6, prüft jede Buchung, die
Hunger-/Ruheaktionen, `provisions.fed`, Wissenspool, Tagwurf,
Freischaltung und die beiden Hashes. `--repeat` verlangt byte-identische
JSON-Belege. Belege:
[m34-s5-headless.json](../09-planning/bilder/m34-s5-headless.json) und
[m34-s6-headless.json](../09-planning/bilder/m34-s6-headless.json).

## Grenze

S5/S6 sind **headless** belegt. Es gibt für M3.4 noch keine neuen
Raylib-PNGs, keine drei Auflösungen und keine visuelle M3.4-Oberfläche; die
Hardware-Vorgabe dieses Laufs schließt Fenster-/GPU-Tests aus. S1/S2/S3
wurden deshalb nicht erneut gerendert; ihre Artefakte bleiben unangetastet.
Die sichtbare Wissens-/Bedürfnisanzeige und die M3.4-Kamera-/Kartengrenze
bleiben offen und werden nicht als bestanden behauptet.
