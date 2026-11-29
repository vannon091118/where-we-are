# M2-Beleg: 480×270-Renderpuffer und erste Bedienung

> **Historisch.** Der Host-Modus M2 wurde bei der Repo-Hygiene entfernt.
> Die Parität unten galt für den damaligen Kern; der heutige Kern erzeugt
> andere Hashes. `scripts/verify_m2.py` prüft stattdessen die bitgleiche
> Reproduktion der CLI-Sequenz gegen die Regressionsbasis
> `docs/09-planning/bilder/raylib-cli-baseline.json`; sie wurde am Commit
> `3c60ee0` aus der damaligen CLI erzeugt und belegt Determinismus, nicht
> Host-Parität.

**Stand:** 28.11.2026. Dieser Beleg gilt für den Raylib-Desktop-Host auf
`raylib-host-m2`. Er belegt Skalierung, Letterbox-Mausabbildung und eine echte
Interaktion über das simcore-C-ABI; er belegt keine Android-/Browser-Abnahme.
Historischer M2-Stand: Ab M3 schrieb der Generator zusätzlich
`host/m3_commands.txt`, und `--demo` startete die M3-UI-Schale. Seit M3.2
verweigert `--demo` das Überschreiben des archivierten M3.1-/M2-Stands; die
M2-Bilder und `run.json` bleiben unverändert. `verify_m2.py` prüft sie mit
der M2-Sequenz.

## Was läuft

1. `scripts/gen_host_content.py` liest `content/` und erzeugt
   `host/generated_content.h`, `host/m1_commands.txt` und
   `host/m2_commands.txt`. Die M2-Schrittweite (12 Ticks) und die M2-Länge
   (24 Ticks) stehen als Generatorwerte im Header; der Host enthält keine
   eigenen Tickzahlen.
2. `host/world.c` baut die Welt über `simcore_*` auf. `host/sim_host.c` führt
   Ticks und Auswahl über das C-ABI aus; `host/view.c` zeichnet ausschließlich
   in eine 480×270-`RenderTexture2D`.
3. Das Fenster ist 1280×720. Die Textur wird mit Nearest-Neighbor und
   ganzzahligem 2×-Faktor in einen 960×540-Viewport gezeichnet; links/rechts
   bleiben 160 px, oben/unten 90 px Letterbox.
4. `scripts/verify_m2.py` führt `host/m2_commands.txt` mit `simcore_cli` aus
   und vergleicht die echten Hashes nach 0, 12 und 24 Ticks.

## Interaktion

Die Demo benutzt denselben Klickpfad wie die Maus: Sie erzeugt
Bildschirmkoordinaten innerhalb des Viewports, wandelt sie mit
`host_screen_to_virtual` zurück und trifft die virtuelle Fläche. Klicks in der
Letterbox werden ignoriert.

| Schritt | Virtuell | Bildschirm bei 1280×720 | Wirkung |
|---|---:|---:|---|
| Klick `+12 Ticks` | 111, 233 | 383, 557 | Tick 12 |
| Klick `P2` | 400, 125 | 961, 341 | Auswahl P2 |
| Klick `+12 Ticks` | 111, 233 | 383, 557 | Tick 24 |

Im normalen Lauf sind `+1 Tick`/`+12 Ticks` und die fünf Bürgerzeilen klickbar;
`LEER`/`RECHTS` schrittweise, `1`–`5` wählen. Die M2-Demo schreibt den Beleg
und beendet sich.

## Echte Ausgaben

| Größe | Start | Nach 12 | Ende |
|---|---:|---:|---:|
| Tick / Tag | 0 / 0 | 12 / 0 | 24 / 0 |
| Auswahl | keine | P2 | P2 |
| P2 Hunger / Ruhe | 157 / 871 | – | 323 / 805 |
| Bürger / Stätten | 5 / 9 | 5 / 9 | 5 / 9 |
| `gameOver` | 0 | 0 | 0 |

| Lauf | Start-Hash | Hash nach 12 | End-Hash |
|---|---|---|---|
| Host `--demo` | `528ecc797ecb4382dbb4220cbc9e6911df717ac08bd63aca347a5b66e751cb67` | `7c21bb56f46eb9bda08573ecd137997b1333e26679bcda2b0ecb0c5af1470abe` | `007ad46e29e8322d6c5d320a87a8f4ab0919ef1a014b5263ef17d3d35a17b2f7` |
| `simcore_cli` mit `host/m2_commands.txt` | `528ecc797ecb4382dbb4220cbc9e6911df717ac08bd63aca347a5b66e751cb67` | `7c21bb56f46eb9bda08573ecd137997b1333e26679bcda2b0ecb0c5af1470abe` | `007ad46e29e8322d6c5d320a87a8f4ab0919ef1a014b5263ef17d3d35a17b2f7` |

## Bilder

- [Skaliertes Rendering](../09-planning/bilder/raylib-m2-scaled.png): Tick 0,
  480×270-Inhalt 2× in 1280×720, 160/90 Letterbox.
- [Interaktion](../09-planning/bilder/raylib-m2-interaction.png): Tick 24,
  P2 ausgewählt, Hunger/Ruhe und aktueller Hash sichtbar; im Fuß
  `START 528ecc79` / `JETZT 007ad46e`.
- [Laufzeitdaten](../09-planning/bilder/raylib-m2-run.json): Scale, Offsets,
  Viewport, Klickkoordinaten, Auswahl und drei Hashes.
- [M2-Sequenz](../../host/m2_commands.txt) und
  [Generator](../../scripts/gen_host_content.py) sind die gemeinsame Quelle.

Die Bilder stammen aus dem echten Fensterpuffer (`LoadImageFromScreen` +
`ExportImage`). Sichtprüfung: 1280×720, Inhalt vollständig im 960×540-Viewport,
keine abgeschnittenen Panels, keine Textüberlappung, Letterbox an allen vier
Seiten sichtbar. Die Umlaute der Ressourcennamen werden für Raylibs
Default-Font transliteriert; der Kern behält UTF-8.

## Prüfbefehle

```bash
export PATH="$PWD/tools/w64devkit/bin:$PATH"
make -C host
# historisch: ./host/build/where-we-are-host.exe --demo
# (seit M3.2 verweigert, um den M3.1-Stand nicht zu überschreiben)
python scripts/verify_m2.py
```

`verify_m2.py` meldet `M2 PASS` für die drei Hashes, Tick 24, Auswahl P2,
480×270-Renderziel, 2×-Letterbox, Klickfolge und beide 1280×720-PNGs.

## Abgrenzung

- Eine Interaktionsebene, keine fertige Spiel-UI: keine Kamera, keine Karte,
  kein Save-Roundtrip, keine Touch-Abnahme.
- Fenstergrößen werden je Frame neu in ganzzahlige Skalierung und zentrierten
  Offset übersetzt; die Demo belegt den Klickpfad bei 1280×720. Ein separates
  Resize-Bild ist nicht Teil dieses Belegs.
- Der M1-Beleg wurde nicht erneut ausgeführt; M1 bleibt gültig.
- Der Preview-Prüflauf (`66/66`) wurde nicht neu ausgeführt.
- Android und Browser bleiben ohne Build und ohne Abnahme.
