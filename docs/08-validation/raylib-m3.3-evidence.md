# M3.3-Beleg: Arbeit und Bauen, S3

> **Historisch.** S3 wurde mit dem damaligen Host-Runner erzeugt. Der
> Runner wurde bei der Repo-Hygiene entfernt, und der Kern hat sich
> seither geändert (M3.2-Raum auf Feld 61,38). Die Werte unten sind der
> archivierte Stand; `scripts/verify_m33.py` prüft die Belege, erzeugt
> sie aber nicht neu.

Stand 28.11.2026, Grundlage `main` `e636fee`. Dieser Beleg deckt
ausschließlich M3.3 ab: Die Werkzeugleiste weist eine gewählte Person per
Klick einer Arbeits-Site zu und baut den ausgewiesenen Bauplatz 7,0 als Weg. Beide Pfade enden in echten
Kern-Commands; der Host erfindet keinen Arbeits-, Raum- oder Ressourcenzustand.
M3.5+ (Karte/Kamera), freie Raumtyp-Auswahl und mobile Gates sind nicht Teil
dieses Belegs. S3 liegt in 960×540, 1280×720 und 1920×1080 vor; die
1280×720-Dateien bleiben byte-identisch zum vorherigen Beleg.

## Bauen und starten

```bash
export PATH="$PWD/tools/w64devkit/bin:$PATH"
make -C host all
./host/build/where-we-are-host.exe
./host/build/where-we-are-host.exe --sequence S3
python scripts/verify_m33.py --repeat
```

Das interaktive Fenster öffnet den M3.3-Zustand auf dem M3.2-Startzustand.
`--sequence S3` spielt `host/s3_commands.txt` über dieselben UI-Klickpfade ab,
schreibt die Belege und beendet sich. S1/S2 bleiben der M3.2-Beleg und werden
nicht neu interpretiert.

## Startzustand und Commands

`host/world.c` baut unverändert 9 Stätten und 5 Bürger; der M3.2-Raum #1
(Weg, Feld 8,0) ist bereits über den Kern gebaut. Der M3.3-Start ist deshalb
genau der M3.2-Endzustand:

```text
Start-Hash 6df07a3a9a66e6b456403d91434aaeb450d80f49d2ea78a0689243767e404424
Räume 1, Ast 59, Stein 80, Person 1 an Baum #2, Tick 0
```

S3 nutzt nur die öffentliche UI:

| Schritt | Klick | Kernwirkung |
|---|---|---|
| 1 | Person 1 | Auswahl Person 1 |
| 2 | Werkzeug „Arbeit“ | Werkzeug `work`, Ziel Person 1 |
| 3 | Site #4 Staude | `SIMCORE_CMD_ASSIGN_WORK(1, 4)`, Meldung `Person 1 -> Site #4` |
| 4 | Bauplatz 7,0 | Auswahl `HOST_SELECT_BUILD` |
| 5 | Werkzeug „Bauen“ | Werkzeug `build`, Ziel Bauplatz |
| 6 | Bauplatz 7,0 | `SIMCORE_CMD_BUILD_ROOM(2, Weg, 7, 0)`, Meldung `Weg #2 gebaut · 1 Ast` |

`host/s3_commands.txt` enthält die sichtbaren Schritte
`select person 1`, `tool work`, `assign 4`, `select build`, `tool build`,
`build` sowie drei `shot`-Zeilen; der Lauf wiederholt sie auf einer frischen
M3.2-Welt in jeder Auflösung. `run.json` führt die neun Shots in der
Reihenfolge Ansicht × Auflösung (960, 1280, 1920). Es gibt keinen versteckten Host-Command:
`assign` und `build` lösen dieselbe Funktion aus wie ein Mausklick auf die
jeweilige Trefferfläche; der Command-Pfad ist `host_action_click` →
`SIMCORE_CMD_ASSIGN_WORK` bzw. `SIMCORE_CMD_BUILD_ROOM`.

## S3: Arbeit und Weg

```text
Tick 0, Tag 0
Kernhash c0f3e224eeed5a6bf5e4cb37e4effcb1b24fcc2ba84a2d38809806e71fe08dae
Person 1: Arbeitsplatz #2 Baum -> #4 Staude, Zyklen 0
Räume 1 -> 2
Raum 2: Weg, Feld 7,0, 1×1, Kosten 1 Ast / 0 Stein
Ast 59 -> 58, Stein 80 -> 80
```

Die Arbeitszuweisung ist eine Zustandsänderung ohne Tick: Person 1 steht
danach an Site #4, der Zyklus bleibt bei 0. Der Bau verbraucht genau 1 Ast;
der Weg ist 1×1 und liegt auf dem ausgewiesenen Feld 7,0. Es gibt keine
zweite Buchung und keine Host-Ressourcenregel.

## UI-Belege

Je Ansicht entsteht ein PNG mit UI-Dump in drei Auflösungen: 960×540
(Skala 2, Letterbox 0/0, Viewport 960×540), 1280×720 (2, 160/90,
Viewport 960×540) und 1920×1080 (4, 0/0, Viewport 1920×1080). Die
1280×720-Dateien bleiben byte-identisch zum vorherigen Beleg.

| Ansicht | Datei | Auswahl | Werkzeug | Interaktion |
|---|---|---|---|---|
| Arbeit | `raylib-m3.3-s3-arbeit-{960x540,1280x720,1920x1080}.png` | Person 1 | `work` | `toolbar.1` |
| Bau | `raylib-m3.3-s3-bau-{960x540,1280x720,1920x1080}.png` | Bauplatz 1 | `build` | `toolbar.2` |
| Raum | `raylib-m3.3-s3-raum-{960x540,1280x720,1920x1080}.png` | Raum 2 | `none` | `world.build.1` |

Pixel-SHA-256 über dekodiertes RGBA:

| Ansicht | 960×540 | 1280×720 | 1920×1080 |
|---|---|---|---|
| Arbeit | `1d0ffa6d9b299c964c3e8712dc2f98a8c71c529ddef9638bc2bfb339c7ca71b4` | `88a70779a050212e848d82500508f2c164399f08ca743df0e5d9243a489eea48` | `5d20c67a750c74e04bc7f80057ef74fe6b45431e36ce7fff4dfea749f0c14c57` |
| Bau | `ba2b88fd803e4dc56f28b1680cba1584e9d6920a9b432258b05bfa24e49fe4e2` | `37c2a263c212916cd6f867d9cd98ced7f2cba9771a8db759e3b5dbdcf2718d0d` | `648cd736a6d0e937f297885a2cac64d157b55b19d06f4e2ea0ba1a86e1e933cc` |
| Raum | `4a72fd5eb6a5b3218ba82664f3eeeee2e6dfdbd5e78dd46c52179abfabb0745e` | `5c3bafb28bbe6c37fe36c907f739e33896f76718b91f7445e5a03c26f9a1a525` | `f179844278f22b8e61ed9f6c835a0db47cbe86c3f45bef7770c9ad1dff3c40c0` |

Die UI-Dumps tragen `uiVersion: M3.3`, `sequence: S3`, Tick 0, Clip
`[0,0,480,270]` und den jeweiligen Klick als Screen- und Virtuell-Punkt.
Der ausgewählte Karten-Rect ist zugleich Hitbox und Fokus; der Bauplatz
verschwindet nach dem Bau, Raum 2 erscheint an seiner Stelle.
Der Footer nennt in allen neun Ansichten den echten Start-Hash `6df07a3a…`,
nicht den Zwischen- oder Endhash.

## Sichtprüfung

Alle neun PNGs wurden angesehen. 960×540 und 1920×1080 füllen den Viewport
ohne Letterbox (Skala 2 bzw. 4); 1280×720 behält die 160/90-Letterbox. Die
1280×720-PNGs und UI-Dumps sind byte-identisch zum vorherigen Beleg.

- **Arbeit:** Person 1 gold markiert, Werkzeug „Arbeit“ fokussiert, Toolbar
  meldet `ARBEIT: Site anklicken · Person 1`; der Personeninspektor zeigt
  Arbeitsplatz #2 Baum und Zyklus 0/100.
- **Bau:** Bauplatz 7,0 gold markiert, Werkzeug „Bauen“ fokussiert, Toolbar
  meldet `BAUEN: Bauplatz 7,0 anklicken`; der Inspektor zeigt `BAUPLATZ`,
  `Kosten: 1 Ast · 0 Stein` und Feld 7,0.
- **Raum:** Raum 2 gold markiert, kein Werkzeug fokussiert, Toolbar meldet
  `Weg #2 gebaut · 1 Ast`; der Inspektor zeigt Weg, Feld 7,0, 1×1 und die
  Kosten. Der Bauplatz ist nicht mehr sichtbar.

Es gibt keine abgeschnittenen Texte, keine Überlappung von Karten oder
Texten und keinen Bruch der 480×270-Skalierung in einer der drei Auflösungen.

## Prüfung

```bash
python scripts/verify_m33.py --repeat
python scripts/verify_sequence.py --repeat
```

`verify_m33.py` prüft:

1. S3-Datei, Seed 20261128, sechs sichtbare Aktionen und die neun Shots.
2. Start-/End-Hash, Tick/Tag, Person 1 an Site 4, zwei Räume (Raum 2 Weg
   auf 7,0), Ast 59→58, Stein 80 und `gameOver: 0`.
3. Die sechs Klickpfade: Widget, Auswahl, Werkzeug, Treffer, Screen→Virtual,
   Meldung und letzte Aktion.
4. Alle neun PNGs auf Größe und Pixel-SHA; 960×540, 1280×720 und
   1920×1080 mit Scale 2/2/4 und Letterbox 0/0, 160/90, 0/0.
5. Alle neun UI-Dumps: Auflösung, Skalierung, Viewport, Fokus,
   Disabled/Grund, Statusphase, Start-Hash im Footer, Bauplatz vor dem Bau
   bzw. Raum 2 danach, Inspektorwerte, Textgrenzen und Clip.
6. Byte-Wiederholung von Run, State, UI-Dumps und PNGs; die 1280er-Dateien
   bleiben zusätzlich gegen den vorherigen Stand identisch.

`verify_sequence.py --repeat` bleibt für S1/S2 grün und byte-identisch; die
M3.3-Änderungen berühren den M3.2-Auswahlmodus nicht.

## Grenzen

Nicht belegt und nicht behauptet: freie Kamera, Karte, Zellen, Mausziehen,
Raumtyp-Auswahl, mehrere Bauplätze, Rezeptverwaltung, Save/Load, Touch,
Android, Browser oder Packaging. M3.3 ist Arbeit/Bauen über genau den
ausgewiesenen Bauplatz 7,0 plus die Sequenz S3. M3.5+ (Karte/Kamera) bleibt
offen.
