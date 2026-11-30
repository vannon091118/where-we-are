# M3.4 — Bedürfnisse und Wissen (sichtbar belegt)

> **Historisch.** S4 wurde mit dem damaligen Host-Runner erzeugt. Der
> Runner wurde bei der Repo-Hygiene entfernt; die Werte unten sind der
> archivierte Stand. `scripts/verify_m34_visible.py` prüft die Belege,
> erzeugt sie aber nicht neu.

Stand 28.11.2026. Die sichtbare M3.4-Fläche zeigt dieselben Kernwerte wie
die headless belegten Sequenzen S5/S6 — jetzt als echter Raylib-Frame aus
dem 480×270-Puffer in **960×540, 1280×720 und 1920×1080**. Die Sequenz **S4**
treibt Arbeit, Rezeptzuweisung, Ticks und Auswahl ausschließlich über
`simcore_*`-Commands. Es gibt keine erfundenen Buchungen, keine gesetzten
Pools und keine direkte Änderung am Weltzustand.

Die M3.1–M3.3-PNGs, UI-Dumps, `run.json`/`state.json`-Belege und ihre
Renderpfade bleiben unverändert. M3.4 ist ein eigener Modus mit eigener
Fläche (`host/ui_m34.c`, historisch), eigener Sequenzdatei und eigenem Verifier.

## S4 — eine echte Sequenz

Start: frische M3.4-Welt aus `content/` mit zehn Stätten inklusive Schmiede
#10, fünf Personen, Lager 42.000 Milli Beeren. Starthash
`1a6d02ea5126b8341289f1b60d311749dc0093b5b7db83ff4c08af7d75b25d60`.

| Ansicht | Tick | echte Commands davor | sichtbarer Kernwert |
|---|---:|---|---|
| `bedarf` | 10 | `select person 5`, `tick 10` | Person 5 ruht; Hunger 337, Ruhe 823; Starthash im Footer |
| `mahlzeit` | 90 | `tick 80`, `select person 2` | Person 2 isst; Hunger 782; `provisions.fed` 2,6; Lager 39,3 |
| `wissen` | 4.490 | Busch-/Baum-/Steinarbeit, Rezepte 19, 15, 10 und 12, Ticks, `select person 1` | Extraktionspool 13,0; Erkenntnis **Verzimmerter Schacht**; Rezept 14 **FREI**; Picke 7,0, Holz 1,0; Lager 176,3 |

Die Rezeptkette ist dieselbe wie in S6: Feuerstein über
`hand_gather_flint` (19), Spitzhacke über `stone_pick` (15), Holz über das
Basisrezept 10 und Erz über `mine_ore` (12). Jede Zuweisung prüft Stätte,
Werkzeug und Material im Kern. Der Tageswurf erkennt die Erkenntnis id 4
erst nach Pool ≥ 8.000 und verbraucht sechs Holz; erst danach ist Rezept 14
frei. Die sichtbare Fläche liest genau diese Kern-Views.

Endzustand: Tick **4.490**, Tag **31**, Hash
`c8416f86c03e6531d310adf728ba37c55cb77f1cd83cd17a30e03bdec3f29064`.
Der Zustand hält 5 Personen, drei Erzgräber an Site #5 mit Rezept 12, zwei
Buscharbeiter an Site #4, 1.000 Holz, 7.000 Spitzhacken und 13.028
Extraktionspool. Der sichtbare Wissensstand ist damit keine Behauptung,
sondern der gelesene Kernzustand.

## Fläche

Die M3.4-Fläche zeigt in jeder Ansicht:

- Status: Tag, Bürger, Beerenlager, Versorgungslage und Phase
  (`BEDARF`, `MAHLZEIT` oder `WISSEN`).
- **BEDÜRFNISSE**: fünf echte Personenzeilen mit Hunger, Ruhe und Aktion;
  die gewählte Person ist gold markiert.
- **WISSEN**: Sammel- und Extraktionspool, Erkenntnis, Rezept 14,
  Mahlzeiten des Tages und Lagerbestand.
- Werkzeugleiste mit den drei Ansichten; „Karte“ und „Hilfe“ sind sichtbar
  gesperrt und nennen den Grund.
- Footer mit Start-Hash, Sequenz, Tick und Skalierung.

Die drei UI-Dumps je Auflösung halten Rects, Textgrenzen, Trefferflächen,
die Auswahl und den Screen→Virtual-Klickpfad fest. Die Auswahl der Person
läuft über die M3.4-Zeile als echte Trefferfläche; die Sequenz benutzt dafür
dieselbe Zeilen-Geometrie wie die Fläche. Rezept- und Arbeitszuweisungen
sind Command-Schritte der Sequenz, keine erfundenen UI-Knöpfe.

## Belege

Neun PNGs und neun UI-Dumps, jeweils
`raylib-m3.4-s4-{bedarf,mahlzeit,wissen}-{960x540,1280x720,1920x1080}.png`
beziehungsweise `-ui.json` unter `docs/09-planning/bilder/`. Dazu kommen
[run.json](../09-planning/bilder/raylib-m3.4-s4-run.json) und
[state.json](../09-planning/bilder/raylib-m3.4-s4-state.json).

Sichtprüfung: Die drei Ansichten wurden in allen drei Auflösungen geprüft;
die Statuszeile, die fünf Bedürfniszeilen, das Wissenspanel, die Tabs und
der Footer sind vollständig sichtbar. 960×540 und 1920×1080 füllen den
Viewport, 1280×720 trägt die 160/90-Letterbox; es gibt keine abgeschnittenen
oder überlappenden Texte. Die Pixel sind nicht geglättet.

## Verifikation

```bash
make -C host all
./host/build/where-we-are-host.exe --sequence S4
python scripts/verify_m34_visible.py --repeat
python scripts/verify_m33.py --repeat
```

`verify_m34_visible.py` prüft Seed, Command-Datei, Start-/End-Hash,
Tick/Tag, Auswahl, die drei Erzgräber, Ressourcen, Wissenspool,
Erkenntnis, Rezept 14, alle neun PNGs/UI-Dumps, Textgrenzen,
Klickpfade und die byte-identische Wiederholung. Der M3.3-Verifier bleibt
für S3 PASS; M3.1–M3.3-Belege werden nicht neu erzeugt oder verändert.

## Grenze

M3.4 zeigt Bedürfnisse und Wissen, aber noch keine freie Kamera, keine
Karte und keine frei bedienbare Rezeptauswahl. Die Sequenz ist der
Bedienpfad für die belegten Ansichten; das interaktive Fenster bleibt der
M3.3-Zustand. S5/S6 bleiben als headless Belege erhalten und werden durch
S4 nicht ersetzt. Details: [M3.4 headless](m34-headless-evidence.md).
