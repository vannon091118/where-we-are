# M3.2-Beleg: Auswahl/Lage, S1 und S2

Stand 28.11.2026, Branch `raylib-host-m3`. Dieser Beleg deckt ausschließlich
M3.2 ab: Figur, Site und Raum sind im 480×270-Host per Klick auswählbar; der
Inspektor liest die Kern-Views, und die Ursache steht direkt am gewählten
Weltobjekt. S1 und S2 laufen als echte Sequenzen durch den Verifier.
M3.3 (Arbeit/Bauen), M3.4/M3.5 (Karte/Kamera) und alle mobilen Gates sind
nicht Teil dieses Belegs.

## Bauen und starten

```bash
export PATH="$PWD/tools/w64devkit/bin:$PATH"
make -C cpp-core all
make -C host all
./host/build/where-we-are-host.exe
./host/build/where-we-are-host.exe --sequence S1
./host/build/where-we-are-host.exe --sequence S2
python scripts/verify_sequence.py --repeat
```

Das interaktive Fenster öffnet den M3.2-Zustand ohne Command. `--sequence`
fährt genau die angegebene Sequenz, schreibt Belege und beendet sich. Der
M3.1-`--demo`-Stand ist ein archivierter historischer Beleg und wird für
M3.2 nicht neu erzeugt.

## Welt und Startzustand

`host/world.c` baut weiterhin dieselben 9 Stätten und 5 Bürger aus
`generated_content.h`. Für M3.2 kommt genau ein echter Kernraum hinzu:

```text
SIMCORE_CMD_BUILD_ROOM(raum=1, typ=Weg, x=8, y=0)
-> Raum #1, Feld 8,0, 1×1, Kosten 1 Ast / 0 Stein
```

Der Raum entsteht über `SIMCORE_CMD_BUILD_ROOM`; der Host erfindet keinen
Raumzustand. Der Start-Hash der M3.2-Welt ist deshalb nicht der
commandfreie S0-Hash, sondern:

```text
6df07a3a9a66e6b456403d91434aaeb450d80f49d2ea78a0689243767e404424
```

Der S0-Beleg aus M3.1 bleibt unverändert archiviert. M3.2 zeigt zusätzlich
einen gebauten Raum; der Auswahlzustand selbst ist nur Anzeigezustand und
liegt außerhalb des Kern-Hashs.

## Sequenzmatrix

| Sequenz | Stand | Inhalt | Beleg |
|---|---|---|---|
| S0 | bestanden (M3.1, archiviert) | Tick 0, keine Commands, commandfreie Grund-UI | [M3.1-Beleg](raylib-m3.1-evidence.md) |
| S1 | **bestanden (M3.2)** | Tick 144/Tag 1, Tagesration 4.375 Milli, Mahlzeit-/Versorgungsbuchung, drei Auswahlansichten | dieser Beleg |
| S2 | **bestanden (M3.2)** | Tick 144, Arbeit an der Staude, ein 100-Punkte-Arbeitszyklus, Transfer 1.000 Milli, Einzelmahlzeit 875 Milli | dieser Beleg |
| S3–S10 | offen | Arbeit/Bauen, Karte, Kamera und weitere Scheiben | nicht Teil von M3.2 |

S1 und S2 liegen als `host/s1_commands.txt` und `host/s2_commands.txt` vor.
Die Allowlist ist bewusst klein: nur `tick N` und `work BÜRGER SITE`. Der
Generator schreibt beide Dateien aus derselben `content/`-Quelle wie den
Host-Header.

## S1: Tag 1 und Tagesration

```text
tick 144
```

Der Tageswechsel bucht die Siedlungsration: 5 Bürger × 875 Milli =
**4.375 Milli**. Der Lagerbestand fällt von 42.000 auf **37.625 Milli**; die
Staude trägt nach der Tagesproduktion **50.000 Milli** Beeren. Der Endstand:

```text
Tick 144, Tag 1
Kernhash 85fca85fe3a8410771b0ea0eea0ef6eb40ce0fb79e1b8fddfeae60fb43658606
Lager 37.625, Staude 50.000
Person 1: Hunger 320, Erholung 500, Arbeitsplatz #2 Baum, 58/100, 2 Zyklen
Person 5: Hunger 466, 2 Zyklen
5 Bürger / 9 Stätten / 1 Raum / 23 Ressourcen / 12 Regionen
Versorgungsstufe 0, gameOver 0
```

Die Tagesration ist im Kern die Mahlzeit der Siedlung; S2 belegt zusätzlich
eine individuelle Mahlzeit mit 875 Milli. Es gibt in S1 keinen erfundenen
Hungerwert und keine Host-Regel.

## S2: Staude, Arbeitszyklus und Transfer

```text
tick 144
work 1 4
tick 50
```

Der Kernzyklus ist `CITIZEN_WORK_CYCLE = 100` **Arbeitspunkte**. Person 1
bringt aus der Baumzuweisung 58 Punkte mit; 42 Punkte vollenden den Zyklus.
Bei vollem Hunger läuft die Arbeit mit 2 Punkten je Tick, deshalb sind es
50 Ticks. S2 belegt genau einen Zyklusabschluss, nicht eine zweite
Simulationsregel:

```text
Tick 194, Tag 1
Kernhash 88af5503e9d2a9c2bdb54caeefba3bb92472a2a7e280949fcb37d849513fcab5
Arbeitsplatz #4 Staude, Zyklen 2 -> 3, Fortschritt 58/100
Staude 50.000 -> 49.000: Transfer 1.000 Milli ins Lager
Lager vor der Arbeit 37.625; nach Zyklus und Mahlzeit 37.750
Mahlzeit: 37.625 + 1.000 - 37.750 = 875 Milli
Person 5: Hunger 466 -> 14 (Mahlzeit gebucht)
```

Der Transfer ist genau eine Buchung: 1.000 Milli verlassen die Staude und
erscheinen im Lager. Die Mahlzeit von Person 5 ist eine zweite, getrennte
Buchung; deshalb ist der Lagerendstand nicht einfach `+1.000`.

## Auswahl und Ursache

Die Weltfläche zeichnet 9 Stättenkarten, 5 Personenkarten und den gebauten
Raum. Die Trefferfläche ist exakt das gezeichnete Rect. Der Klick geht durch
`host_screen_to_virtual`; damit gelten Letterbox und Skalierung auch für die
Auswahl:

| Ansicht | Objekt | Rect | Klickziel |
|---|---|---|---|
| Figur | Person #1 | `[12,162,52,20]` | Karte Person 1 |
| Site | Staude #4 | `[12,88,90,34]` | Karte #4 Staude |
| Raum | Raum #1 | `[12,185,88,20]` | Karte Raum 1 |

Der Inspektor liest je nach Auswahl:

- **Person:** Name/Rolle, Hunger, Aufgabe, Arbeitsplatz, Rezept/Fortschritt,
  Zyklen und Erholung.
- **Site:** Typ/Arbeitsplatzstatus, Vorrat, Arbeiter, Rezept/Fortschritt und
  Feldposition.
- **Raum:** Typ, Status, Feld/Größe, Kosten und Fläche.

Die **Ursache steht zusätzlich direkt am Objekt**: `world.<typ>.<id>.cause`
liegt innerhalb des gewählten Karten-Rects. Beispiele aus den Belegen:
`Arbeit` an Person 1, `kein Arbeiter` an Site #4 in S1, `Arbeit läuft` an
Site #4 in S2, `gebaut/frei` am Raum. Der Inspektor wiederholt dieselbe
Ursache ausführlicher. Fokus liegt genau auf der gewählten Karte; alle fünf
Werkzeuge sind disabled und nennen ihren Grund.

## Zielauflösungen

Je Sequenz entstehen drei Ansichten (Figur, Site, Raum) in drei Auflösungen,
also 9 PNGs und 9 UI-Dumps pro Sequenz:

| Auflösung | Skala | Letterbox | Viewport |
|---|---:|---:|---:|
| 960×540 | 2 | 0/0 | 960×540 |
| 1280×720 | 2 | 160/90 | 960×540 |
| 1920×1080 | 4 | 0/0 | 1920×1080 |

Die UI-Dumps haben 89–90 Widgets. Jeder Klick wird als Screen- und
Virtuell-Punkt, getroffenes Widget, Objekt und Hitbox festgehalten. Der
Verifier prüft `hitbox == rect`, Screen→Virtual, keine Überlappung der
Trefferflächen, alle Textgrenzen (`fits`), keine Textüberlappung, den Clip
`[0,0,480,270]` und die Übereinstimmung der Inspektor-Felder mit `state.json`.

## Pixel-SHA über dekodiertes RGBA

| Sequenz | Ansicht | Auflösung | Pixel-SHA-256 |
|---|---|---|---:|
| S1 | Figur | 960×540 | `5e6f254591a914ef7145e13a857c58da2f480862b6f4fb2332d62cb38c814a15` |
| S1 | Figur | 1280×720 | `f8fc7741ae136004554bed83fb46eb4177efdb423f324620fa2f05af14c36cb0` |
| S1 | Figur | 1920×1080 | `86ba6ee626c453319084d2e235665b09cd4c0179763cb73b336a9f896cc22da6` |
| S1 | Site | 960×540 | `d7302d251f5a5302d30229ce175a6c0e5083510b44aacbbd64ca2ea65f97e90d` |
| S1 | Site | 1280×720 | `ca97637f10252e1938f70214a722df28bd64c91b62089a7cbbd012ab9513f3ff` |
| S1 | Site | 1920×1080 | `1d1b049cfc985cc105131e08edb025e3ae1cd760b7876b9f24c3ab0da26610c5` |
| S1 | Raum | 960×540 | `18d3c328a12f92312ea5c74477f9fa919e3601dd5a0da4b6eb1120549f535c06` |
| S1 | Raum | 1280×720 | `ee3323d2f2326786aac35a34e96c1bcd2c6b5c5a1e312883884bfc4d720cffb2` |
| S1 | Raum | 1920×1080 | `5c309a86f1bb45e989bd171b0df9dcd026be3f2b5c29797c68f035b71bcd4f05` |
| S2 | Figur | 960×540 | `fe4d69ff1e83fd772bf473b6a05621cb9784b0ad42b3157234c89ff9e354b1cb` |
| S2 | Figur | 1280×720 | `ab87e9185a0508d124cfda5db7ac0aa9f76103251c76ac7b083b3109eaefdc06` |
| S2 | Figur | 1920×1080 | `1a5c59909ca34e271c9277ebd445d43ef529fd11348243de20aefcbf1d27df6b` |
| S2 | Site | 960×540 | `6bb9da4691d982ccff1fba68e7f63e549e0d162015c0878a35ee668767d6d9c2` |
| S2 | Site | 1280×720 | `d5edd772e5cb3ebd0095b112a9d20583cef130b3bc409c3c940dc7f41510e16d` |
| S2 | Site | 1920×1080 | `74f1fb29e3cf660b60c27872609727fe054fab49c7e05d3785473b0479de2b32` |
| S2 | Raum | 960×540 | `70685e14146bd128299d508e1dda59e77b2888eaa481c7595d83e13811305580` |
| S2 | Raum | 1280×720 | `bd9e15a7c1855d656e4011a47cc000deb35fff107e831b21732960c84b4b4370` |
| S2 | Raum | 1920×1080 | `ac2b1bdbfa6f43db0019398c58702c3212c7665dfe0177e40e44be5d7fce7a39` |

## Sichtprüfung

Jedes der 18 Ziel-PNGs wurde tatsächlich angesehen. Die Bilder sind
`raylib-m3.2-<s1|s2>-<figur|site|raum>-<breite>x<hoehe>.png`.

| Sequenz | Ansicht | Auflösung | Gesehen |
|---|---|---|---|
| S1 | Figur | 960×540 | P1 gold markiert; Inspektor Hunger 320, Rolle Sammler, Zyklus 58/100; „Arbeit“ an der Person. |
| S1 | Figur | 1280×720 | Dasselbe Bild mit sichtbarer 160/90-Letterbox; keine abgeschnittenen Zeilen. |
| S1 | Figur | 1920×1080 | 4×-Pixel, P1 ausgewählt, Inspektor und Footer vollständig. |
| S1 | Site | 960×540 | #4 Staude gold markiert, Vorrat Beeren 50,0, „kein Arbeiter“ am Objekt und im Inspektor. |
| S1 | Site | 1280×720 | Letterbox korrekt; Site-Karte, Ursache und Inspektor ohne Überlappung. |
| S1 | Site | 1920×1080 | 4×-Pixel; Site #4, Arbeiter: keiner, Lage Feld 3,0 lesbar. |
| S1 | Raum | 960×540 | Raum 1 gold markiert, Status gebaut, Weg 1×1, „gebaut/frei“ am Objekt. |
| S1 | Raum | 1280×720 | Letterbox sichtbar; Raumkarte und Inspektor vollständig. |
| S1 | Raum | 1920×1080 | 4×-Pixel; Raumstatus, Kosten 1 Ast/0 Stein und Fläche 1×1 lesbar. |
| S2 | Figur | 960×540 | P1 ausgewählt, Hunger 667, Arbeitsplatz #4, Zyklen 3; P2/P3/P4 zeigen Essen/isst. |
| S2 | Figur | 1280×720 | Dasselbe Bild mit Letterbox; „arbeitet · Zyklus 58/100“ im Inspektor. |
| S2 | Figur | 1920×1080 | 4×-Pixel, alle fünf Personenkarten und Ursache vollständig. |
| S2 | Site | 960×540 | #4 Staude ausgewählt, Beeren 49,0, Arbeiter Person 1, „Arbeit läuft“ am Objekt. |
| S2 | Site | 1280×720 | Letterbox korrekt; Ursache „Person 1 · Zyklus 58/100“ im Inspektor. |
| S2 | Site | 1920×1080 | 4×-Pixel; Site-Vorrat und Transferstand sichtbar. |
| S2 | Raum | 960×540 | Raum 1 ausgewählt, Status gebaut, „gebaut/frei“ am Objekt. |
| S2 | Raum | 1280×720 | Letterbox sichtbar; Raumstatus und Kosten vollständig. |
| S2 | Raum | 1920×1080 | 4×-Pixel; Raum, Inspektor und Footer ohne Abschneiden. |

In keiner Ansicht überlappen Panels, Karten oder Texte; kein Text ragt aus
seinem Rect; die Umlaute `BÜRGER`, `STÄTTEN`, `Fläche` und `×` sind sichtbar.

## Prüfung

```bash
python scripts/verify_sequence.py
python scripts/verify_sequence.py --repeat
```

Der Verifier prüft für S1 und S2:

1. Seed 20261128, Sequenzdatei, Command-Allowlist, Tick-Summe und die
   erwarteten Command-Diffs.
2. Start-/End-Hash, Tick/Tag, 5 Bürger, 9 Stätten, 1 Raum, 23 Ressourcen,
   12 Regionen, 8 Kandidaten und `gameOver: 0`.
3. Tagesration 4.375, Lager-/Staudenbestände, Zyklus 2→3, Transfer 1.000
   und Mahlzeit 875.
4. Alle 18 PNGs auf echte Größe und dekodierten Pixel-SHA.
5. Alle 18 UI-Dumps: Auswahlblock, Trefferfläche, Screen→Virtual, Fokus,
   Disabled/Grund, Inspektor gegen `state.json`, Ursache am Objekt,
   Textbounds, Textüberlappung und Clip.
6. `--repeat` fährt S1 und S2 erneut und verlangt byte-identische Run-,
   State-, UI- und PNG-Dateien.

## Grenzen

Nicht belegt und nicht behauptet: freie Kamera, Karte, Zellen, Mausziehen,
Bauen per Werkzeug, Rezeptverwaltung im UI, Save/Load, Touch, Android,
Browser oder Packaging. M3.2 ist Auswahl/Lage plus die zwei Sequenzen S1/S2;
die Werkzeuge bleiben gesperrt, und der Raum ist ein einzelner gebauter Weg.
