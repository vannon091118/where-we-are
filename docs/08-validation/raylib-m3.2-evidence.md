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
db185850c2f0942424dea6b525aad5cb86684639bbeb1d59589dc7ea96cc2c6b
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
Kernhash b399511cda3dcc5ad015f754d6f085dc53db2a28ecb2145f5485782229cb3fc4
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
Kernhash aaaac9dc06ef496af49ab90b0b1f41678c37b5090e23e0df73638ab6c750cc8b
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
| S1 | Figur | 960×540 | `6b5e8c0b0118d6a1e0526eda1ed78e22fe82d7296dc842bebdd29ff1dfb2b1a1` |
| S1 | Figur | 1280×720 | `02aee5372c972740e77db42caec7c9ccdb7582e5e9b7c1eecf5745eb1c856a39` |
| S1 | Figur | 1920×1080 | `ccf6aff527c1d464325ef52910457a03e88c930f799716b1894082b0ebcf57d2` |
| S1 | Site | 960×540 | `9b41b5a43aa26e65158dc86fa25c15844b281239419581a2c7326773a269d1d1` |
| S1 | Site | 1280×720 | `a0e836f5a9a12c4dcda893478d409da327332ae5ce37641b6de19e3ab594897f` |
| S1 | Site | 1920×1080 | `cfef25b1ac6829539c1c6a2a810a6b1e631de71d83d3f52655a079664d2841d6` |
| S1 | Raum | 960×540 | `110dceb691fbade939080e2078a34016d2427527e90bfcbbbd35a6b0f2fdae99` |
| S1 | Raum | 1280×720 | `e50230193aeb51a6b624c1c08fb8598dbedb040adcf7873fc2dd8b937fbf033a` |
| S1 | Raum | 1920×1080 | `4df359e69a3f72df84531bd00cab124b5b1fe34939c0a8ca38f323a5b5086e69` |
| S2 | Figur | 960×540 | `d86e48e5e572b4f6837f01e77ea3c52639b551a9ff7d130c2986f4a873a535a2` |
| S2 | Figur | 1280×720 | `c2014fb1adc9abd8f082e77555d459e1eba4ec4581528a223bc31a3995d78a4a` |
| S2 | Figur | 1920×1080 | `158262190323283b2c4fcf244ac54f77337d6872b429c769d99b3b672761deff` |
| S2 | Site | 960×540 | `d03fddc932db34454d28f7fc795441820026ce66f1f0e0860a503dbbde423add` |
| S2 | Site | 1280×720 | `39b7294e37a010824e1939f95776585a1ffbfb17a7dcbaef6a448c3be319f1bb` |
| S2 | Site | 1920×1080 | `f3cd513cc55e421051ee2debdf99fb551ef7451a5d612376195151e8a9b0a70b` |
| S2 | Raum | 960×540 | `ac03cf210cf0de028d02291d0c5d2c10051fe2a4806f6981df5ac3013cf93bb6` |
| S2 | Raum | 1280×720 | `b7084e9899281e1b03cf2ec7b71299c34a15c3eb996f35378106ad577b94c5d9` |
| S2 | Raum | 1920×1080 | `19ba3d390c17d643548a3b53507ee0453de2f2edae7471117fd458c59f90c44b` |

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
