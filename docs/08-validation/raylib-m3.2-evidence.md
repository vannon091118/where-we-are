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
SIMCORE_CMD_BUILD_ROOM(raum=1, typ=Weg, x=61, y=38)
-> Raum #1, Feld 61,38, 1×1, Kosten 1 Ast / 0 Stein
```

Feld 8,0 ist im heutigen Kern nicht bebaubar (Terrain). Der M3.2-Raum steht
deshalb am Siedlungsrand auf 61,38; der Inspektor im Belegbild zeigt genau
diese Lage (`Lage: Feld 61,38 · 1×1`), und der Pixel-SHA bindet das Bild.
```

Der Raum entsteht über `SIMCORE_CMD_BUILD_ROOM`; der Host erfindet keinen
Raumzustand. Der Start-Hash der M3.2-Welt ist deshalb nicht der
commandfreie S0-Hash, sondern:

```text
1e6982f9228f232135747bd2b4b18557d7c14e113bee0e8f47c52a62c29e41f6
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
Kernhash 33a48ac08eff8b9b7c92ad1632664f7c351f003a2ba1582f833b2b56f4d18bde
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
Bei vollem Hunger läuft die Arbeit mit 2 Punkten je Tick: Die 42 Punkte sind
21 Ticks, der Zyklus schließt bei Tick 165. S2 läuft bis Tick 194, danach
stehen 58 Punkte im nächsten Zyklus. S2 belegt genau einen Zyklusabschluss,
nicht eine zweite Simulationsregel:

```text
Tick 194, Tag 1
Kernhash 9abc1f802a7157ccf4f50ac039f4ded7dfbb42da8fc0c6eb356801887995e63c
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
| S1 | Figur | 960×540 | `e97f1a73004cc6082426ffd78d99245a824fb756585ad583eae8782ef8d1846b` |
| S1 | Figur | 1280×720 | `04b87dc08d5d3a321ffb8f818cde349e39ac80d42298553f694d18b3a28789b0` |
| S1 | Figur | 1920×1080 | `389b8c55be81460f15933fbeaf64797650b39c989aebb4c30288d452e1d199fa` |
| S1 | Site | 960×540 | `a5c55726335d0e2d880ce0bf73ee85960d39852f547112f08785561a3c361480` |
| S1 | Site | 1280×720 | `5c49090bd3ecca7c8f06cce60d80318a6010b081b954138aa9f6d92aed8ea94c` |
| S1 | Site | 1920×1080 | `899864e06ded6dfd6c5280b7cf75b357ce368538f1ce10f0c7bbbdb9f5614ffa` |
| S1 | Raum | 960×540 | `65a6a81802d017a0bf2c392bc7f6768fd285c7ff8c80ad844641552d06928689` |
| S1 | Raum | 1280×720 | `f6a8106208a7ae922ff0e51601f6118fa8c826c6b7af6dbe9b6d93de9a48d757` |
| S1 | Raum | 1920×1080 | `c149c5e97e3f7f3461f03ee029c8445c75f4abc2d310218b44e47566a296c104` |
| S2 | Figur | 960×540 | `29c6ed1f7e27a420c77355e499dc746dadadeac61c0091450453fa01b49efe3c` |
| S2 | Figur | 1280×720 | `5c0d0377a24c083f3240b547738c04e948d84bb51e5636f5381ba9cf3e6936c6` |
| S2 | Figur | 1920×1080 | `6c99eed53f935565eb8d16df323638cf59d1ae32176148a2d48abe48d25750bf` |
| S2 | Site | 960×540 | `332f5bfc4e4714827715acd62d009b57e1ae29246bf3b044249a1389da83deae` |
| S2 | Site | 1280×720 | `931a56c796b69ab1468791d11dab5aae931d954ec956b79a5217f2b18f4109fd` |
| S2 | Site | 1920×1080 | `696f46b0fe0299a27b82b5eb84ed4a17c744366308e09d7955f3adf398989a82` |
| S2 | Raum | 960×540 | `42aff99600bd54830a89fa16bb7a4b50cf5f344b8e52d58f919caf6991145e8c` |
| S2 | Raum | 1280×720 | `17c077eca37c39c38109da91e74887155e5594cf85022e399a725d5b8bf65fd9` |
| S2 | Raum | 1920×1080 | `e1e2690f28aeb370f91f2720581cbb5483159645b8c837e56f97504852a4f0cb` |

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
