# M3-Beleg: UI-Schale mit Status, Auswahl, Arbeit und Ereignissen

> **Historisch.** Der Host-Modus M3 wurde bei der Repo-Hygiene entfernt.
> Die Parität unten galt für den damaligen Kern; der heutige Kern erzeugt
> andere Hashes. `scripts/verify_m3.py` prüft stattdessen die bitgleiche
> Reproduktion der CLI-Sequenz gegen die Regressionsbasis
> `docs/09-planning/bilder/raylib-cli-baseline.json`; sie wurde am Commit
> `3c60ee0` aus der damaligen CLI erzeugt und belegt Determinismus, nicht
> Host-Parität.

**Stand:** 28.11.2026. Dieser Beleg gilt für den Raylib-Desktop-Host auf
`raylib-host-m3`. Er belegt die M3-UI-Schale aus Kern-Views, die
Arbeitszuweisung über das C-ABI und die Ereignisliste nach zwei Spieltagen.
Er belegt keine Android-/Browser-Abnahme und keine Kamera oder Karte. Der
Lauf ist historisch; seit M3.2 verweigert `--demo` das Überschreiben des
archivierten M3.1-Stands, und `scripts/verify_sequence.py` prüft S1/S2.

## Was läuft

1. `scripts/gen_host_content.py` schreibt neben Header, M1- und M2-Sequenz die
   M3-Sequenz `host/m3_commands.txt`. Die M3-Zahl (288 Ticks = zwei Spieltage),
   die 24 `+12`-Klicks und die Arbeitsstätte #4 stehen als Generatorwerte im
   Header; der Host enthält keine eigenen Simulationszahlen.
2. `host/world.c` baut die Welt über `simcore_*` auf. `host/sim_host.c` hält
   Fenster und Hauptloop; `host/session.c` führt Auswahl, Arbeitszuweisung und
   Ticks über das C-ABI aus; `host/demo.c` schreibt die Belege.
3. `host/view.c` bleibt der M2-Renderpfad: 480×270-`RenderTexture2D`,
   Nearest-Neighbor, ganzzahlige Skalierung und Letterbox. `host/ui.c` und
   `host/ui_events.c` (historisch) zeichnen die M3-Schale: Status, Auswahl, Arbeit und
   Ereignisse.
4. Jede Anzeige liest eine Kern-View: `simcore_get_provisions`,
   `simcore_get_status`, `simcore_get_citizen`, `simcore_get_event_count` und
   `simcore_get_event`. Die Arbeitsstätte wird mit
   `SIMCORE_CMD_ASSIGN_WORK` gesetzt; die Auswahl mit `SIMCORE_CMD_SELECT`.

## M3-Demo

Die Demo benutzt denselben Bildschirm-→Virtuell-Klickpfad wie die Maus:

| Schritt | Virtuell | Bildschirm bei 1280×720 | Wirkung |
|---|---:|---:|---|
| Klick `P2` | 360, 94.5 | 881, 280 | Auswahl P2 |
| Klick `#4 Busch` | 47, 117.5 | 255, 326 | Arbeit P2 an Stätte 4 |
| 24× Klick `+12 Ticks` | 111, 233 | 383, 557 | 288 Ticks, Tag 2 |

Der Startzustand hat keine Ereignisse. Nach zwei Spieltagen liefert der Kern
genau ein Ereignis: `Zuflucht`, Region 1, Tick 288. P2 bleibt ausgewählt, hat
Arbeitsplatz #4 und vier abgeschlossene Arbeitszyklen.

## Echte Ausgaben

| Größe | Start | Nach Auswahl/Arbeit | Ende |
|---|---:|---:|---:|
| Tick / Tag | 0 / 0 | 0 / 0 | 288 / 2 |
| Auswahl | keine | P2 | P2 |
| Arbeitsplatz P2 | ohne | #4 | #4 |
| Ereignisse aus dem Kern | 0 | 0 | 1 |
| Bürger / Stätten | 5 / 9 | 5 / 9 | 5 / 9 |
| `gameOver` | 0 | 0 | 0 |

| Lauf | Start-Hash | Hash nach Arbeit | End-Hash |
|---|---|---|---|
| Host `--demo` | `528ecc797ecb4382dbb4220cbc9e6911df717ac08bd63aca347a5b66e751cb67` | `aa34c30e762e7a86a71a13f0f30a6147678b253757ab14368190128178402f19` | `e7cf2fa4d3cb3eb45710e8f4d80965af4c0d073b8be97b063abe778685675b3a` |
| `simcore_cli` mit `host/m3_commands.txt` | `528ecc797ecb4382dbb4220cbc9e6911df717ac08bd63aca347a5b66e751cb67` | `aa34c30e762e7a86a71a13f0f30a6147678b253757ab14368190128178402f19` | `e7cf2fa4d3cb3eb45710e8f4d80965af4c0d073b8be97b063abe778685675b3a` |

Die drei Hashes sind gleich. Die 24 Demo-Klicks auf `+12 Ticks` entsprechen
den 24 `tick 12`-Zeilen der CLI-Sequenz; die Auswahl selbst ist Anzeigezustand
und ändert keinen Hash, die Arbeitszuweisung schon.

## Fenstergrößen und Mausabbildung

`run.json` hält drei Prüfungen derselben virtuellen Arbeitsfläche fest:

| Fenster | Scale | Offset | Virtuell | Zurück abgebildet |
|---|---:|---:|---:|---:|
| 960×540 | 2 | 0, 0 | 47, 117.5 | 47, 117.5 |
| 1280×720 | 2 | 160, 90 | 47, 117.5 | 47, 117.5 |
| 1920×1080 | 4 | 0, 0 | 47, 117.5 | 47, 117.5 |

Die Abbildung läuft je Bild über `host_layout_for` und
`host_screen_to_virtual`; Klicks außerhalb des Viewports werden verworfen.

## Bilder

- [M3-Schale](../09-planning/bilder/raylib-m3-shell.png): Tick 0, Status,
  Auswahl, Arbeit und leere Ereignisliste aus dem Kern.
- [M3-Interaktion](../09-planning/bilder/raylib-m3-interaction.png): P2
  ausgewählt, Arbeitsplatz #4 gold markiert, Detailwerte im Auswahlbereich.
- [M3-Ereignisse](../09-planning/bilder/raylib-m3-events.png): Tick 288, Tag 2,
  P2 weiterhin ausgewählt und bei #4, ein Ereignis aus dem Kern sichtbar.
- [Laufzeitdaten](../09-planning/bilder/raylib-m3-run.json): Hashes, Auswahl,
  Arbeitsplatz, Ereignis, Klickfolge, Layoutprüfungen und Fenstergeometrie.
- [M3-Sequenz](../../host/m3_commands.txt) und
  [Generator](../../scripts/gen_host_content.py) sind die gemeinsame Quelle.

Die Bilder stammen aus dem echten Fensterpuffer (`LoadImageFromScreen` +
`ExportImage`) und sind 1280×720. Sichtprüfung: 480×270-Inhalt vollständig im
960×540-Viewport, keine abgeschnittenen Panels, keine Textüberlappung,
Letterbox an allen vier Seiten sichtbar. Die Umlaute der Ressourcennamen werden
für Raylibs Default-Font transliteriert; der Kern behält UTF-8.

## Prüfbefehle

```bash
export PATH="$PWD/tools/w64devkit/bin:$PATH"
make -C host
# historisch: ./host/build/where-we-are-host.exe --demo
# (seit M3.2 verweigert, um den M3.1-Stand nicht zu überschreiben)
python scripts/verify_m3.py
```

`verify_m3.py` meldet `M3 PASS` für die drei echten CLI-/Host-Hashes, Tick 288,
P2, Arbeitsplatz #4, ein Kernereignis, die drei Layoutprüfungen, die
Klickfolge und alle drei 1280×720-PNGs. Die Bilder sind historisch und werden
nicht neu erzeugt.

Zusätzlich: Der damalige Host-Build und `--demo` endeten mit Exit 0, der Kern
meldete **304 bestanden, 0 fehlgeschlagen**, und `preflight.py --strict` sowie
`preflight.ps1 -Strict` meldeten PASS ohne WARN.

## Abgrenzung

- Keine Kamera, keine Karte, kein Touch, kein Save-Roundtrip; das ist nicht
  Teil von M3.
- Die Arbeitsliste zeigt die Stätten aus `content/`; ob eine Stätte Arbeit
  annimmt, entscheidet der Kern. Eine Ablehnung erscheint als Kernmeldung.
- Der M1- und M2-Beleg wurde nicht erneut ausgeführt; M2 bleibt gültig.
- Der Preview-Prüflauf (`66/66`) wurde nicht neu ausgeführt.
- Android und Browser bleiben ohne Build und ohne Abnahme.
