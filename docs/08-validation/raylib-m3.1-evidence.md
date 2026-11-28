# M3.1-Beleg: Grund-UI in S0

Stand 28.11.2026, Branch `raylib-host-m3`. Dieser Beleg deckt genau den
Grundzustand S0 ab: **kein Command, Tick 0, keine Auswahl, keine
Simulationsänderung**. Er ist historisch; der interaktive Nachfolger ist
[M3.2](raylib-m3.2-evidence.md). M3.2 (Auswahl/Lage), M3.3 (Arbeit/Bauen)
und die weiteren Slices sind nicht Teil dieses Belegs.

## Archivstand

Der Lauf wurde mit dem damaligen Host erzeugt. Der aktuelle Host zeichnet
M3.2; `--demo` wird für neue M3.1-Belege nicht verwendet. Die Dateien
`raylib-m3.1-s0-*.png`, die drei UI-Dumps, `run.json` und `state.json`
bleiben als historische Evidenz unverändert im Baum.

Der Host linkt `cpp-core/build/libsimcore.a` und die gepinnte Raylib 5.5.
`host/font.c` lädt `PixelOperator8.ttf` bei 8 px und `PixelOperator.ttf` bei
16 px über den expliziten Latin-1-Bereich U+0020–U+00FF (224 Codepunkte).
Damit sind `ÄÖÜäöüß`, `·` und `×` echte Glyphen; die Dateien stehen unter
CC0 in `assets/fonts/`. Beide Texturen benutzen `TEXTURE_FILTER_POINT`.

Der Build ist `-Wall -Wextra -Werror -std=c11` und endet mit Exit 0.

## S0-Sequenz und Kernzustand

`host/m3_1_commands.txt` enthält nur den Weltaufbau, `hash` und `quit`. Es
gibt **keinen** `tick`-, `work`-, `select`-, `migrate`- oder `claim`-Befehl.
`run.json` führt deshalb `commands: []`; der Zustand bleibt beim Startstand.

Kernhash (aus `simcore_get_hash`, nicht aus der UI):

```text
528ecc797ecb4382dbb4220cbc9e6911df717ac08bd63aca347a5b66e751cb67
```

`state.json` liest ausschließlich Kern-Views: 5 Bürger, 9 Stätten,
23 Ressourcen, 12 Regionen, 0 Räume, 8 Entdeckungskandidaten, 0 Erkenntnisse,
Versorgungsstufe 0, Status `gameOver: 0`. Der S0-Hash ist derselbe wie im
M1-Start; M3.1 fügt keine Regel und keine Zahl im Host hinzu.

## UI und Layout

Die 480×270-Grundfläche ist in Statusleiste, Welt, Inspektor und
Werkzeugleiste geteilt. `ui.json` wird nach dem Frame geschrieben und enthält
pro Widget ID, Rolle, Rect, Text, Schriftgröße, Textbounds, `fits`, Fokus,
Disabled samt Grund, Clip sowie bei Werkzeugen die Trefferfläche. Zusätzlich
stehen Auflösung, Skalierung, Letterbox und Viewport im Dump.

- Status: Tag/Tick, Bürger, Lager, Lage, deutsche Texte.
- Welt: 3×3-Stättenkarten mit Typ, Vorrat und Feldposition.
- Inspektor: Auswahlzustand, Bürger/Stätten, Lager und Wissensstand.
- Werkzeugleiste: fünf Werkzeuge; Hilfe hat Fokus, die vier S0-fremden
  Werkzeuge sind disabled und nennen ihren Grund.
- Footer: Start-Hash-Präfix, S0/Tick, Font, Renderziel und Skalierung.

Alle 75 Widgets liegen im Clip `[0, 0, 480, 270]`; alle Texte passen
(`fits: true`). Die vier Panels überlappen nicht, die neun Karten liegen
innerhalb der Welt und überlappen nicht, die fünf Werkzeuge liegen innerhalb
der Leiste und haben `hitbox == rect`. Die UI ist **nicht bedienbar**; S0
sendet keinen Command.

## Drei Auflösungen

| Auflösung | Skala | Letterbox | Viewport | Pixel-SHA (RGBA) |
|---|---:|---:|---:|---|
| 960×540 | 2 | 0/0 | 960×540 | `57780632c21fb88254a8d43c30637c384d9d7a8e7cf247225cc3f591658aedaa` |
| 1280×720 | 2 | 160/90 | 960×540 | `22cddbd15e1fb6083becb2c831bdc2b0a24482b875f0372279f2c9ef5328ff95` |
| 1920×1080 | 4 | 0/0 | 1920×1080 | `470eaf47fb9e0106b0eb7bf8b8bb0f5203d7ede75d698c139387c49ac6ef1b54` |

Die Bilder entstehen aus dem 480×270-Renderpuffer und werden für die Belege
mit ganzzahliger Nearest-Neighbor-Skalierung und Letterbox in ein exakt
960×540, 1280×720 bzw. 1920×1080 großes RGBA-Bild gesetzt. Der Pixel-SHA
wird über die dekodierten RGBA-Bytes berechnet (Standard-SHA-256), nicht über
die PNG-Datei. Die 1920×1080-Ausgabe wurde ausdrücklich gegen die
Fenstergröße geprüft: das Fenster kann kleiner sein, der Beleg ist exakt
1920×1080.

Sichtprüfung (alle drei Ziel-PNGs tatsächlich angesehen):

- **960×540:** voller Viewport, Status/Welt/Inspektor/Werkzeugleiste
  vollständig, keine abgeschnittenen Zeilen, Umlaute lesbar.
- **1280×720:** Letterbox 160/90 mit sichtbarem Rand, 2×-Pixel, keine
  Überlappung; „BÜRGER“, „STÄTTEN“ und „GRUNDZUSTAND“ korrekt.
- **1920×1080:** 4×-Pixel, alle neun Karten und der Footer vollständig,
  keine geglätteten Pixel, kein Text außerhalb seines Rechtecks.

## Prüfung

```bash
python scripts/verify_sequence.py --repeat
```

Der Verifier prüft Seed, Kernhash, Tick/Tag, die leere Command-Liste, die
Sequenzdatei, 5/9/23/12 Kern-Views, alle drei PNG-Größen, die dekodierten
Pixel-SHAs, die drei UI-Dumps (Clip, Panels, Karten, Trefferflächen,
Textpassung, Fokus/Disabled/Grund, deutsche Umlaute) sowie die Wiederholung
mit identischen Belegbytes. `--repeat` führt den Host einmal erneut aus.

## Abgrenzung

Nicht belegt und nicht behauptet: Auswahl, Inspektor-Inhalt einer Person,
Arbeit, Rezepte, Bauen, Hunger/Essen, Wissen, Zuwanderung, Karte, Konflikt,
Save/Load, Kamera, Touch, Android, Browser, Packaging. Der S0-Stand ist eine
commandfreie Grund-UI, kein spielbarer Slice.
