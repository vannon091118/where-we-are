# Tests

Pre-0.1 prüft Dokumente, JSON und den C11-Kern. Ein erfolgreicher Dokumenten-Preflight ist kein Spiel und kein Engine-Build. Ein grüner Parser ist kein Fenster.

## Gate 0: Desktop-Host

Gate 0 ist für den Desktop bestanden. Der Beleg besteht aus vier Dingen, nicht aus einer Behauptung:

1. Der Host baut aus dem gepinnten Raylib 5.5 und dem aktuellen `libsimcore.a`.
2. `host/build/where-we-are-host.exe` öffnet ein Fenster mit 1280×720.
3. `artifacts/evidence/M0/window.png` ist ein echtes 1280×720-PNG aus dem Fensterpuffer; die Sichtprüfung ist erfolgt.
4. `artifacts/evidence/M0/run.json` nennt Raylib 5.5, OpenGL 2.1, Fenstergröße und `core: linked`.

Der Kern-Testlauf meldet **308 bestanden, 0 fehlgeschlagen**. Gate 0 belegt nur Fenster und Link; den ersten Simulationsframe liefert M1.

## M1: Host-Sequenz über das C-ABI

M1 ist bestanden, wenn eine feste Sequenz aus `content/` im Host und in `simcore_cli` denselben Hash ergibt und beide PNGs aus dem echten Fenster stammen:

1. `python scripts/gen_host_content.py` erzeugt Header und Befehlsdatei ohne zweite Zahlenquelle.
2. `make -C host` baut gegen den aktuellen `libsimcore.a`; `make -C host run` endet mit Exit 0 und schreibt `raylib-m1-start.png`, `raylib-m1-end.png` und `raylib-m1-run.json`.
3. `python scripts/verify_m1.py` führt die CLI-Sequenz einmal aus und vergleicht die zwei echten Hashes mit dem Host-Lauf.
4. Tick 0/Tag 0 → Tick 144/Tag 1, 5 Bürger, 9 Stätten, `gameOver: 0`; Ast und Beeren haben sich verändert.
5. Beide PNGs sind 1280×720, nicht identisch und wurden visuell auf Überlappung und Abschneiden geprüft.

Beleg: [raylib-m1-evidence.md](raylib-m1-evidence.md). Der Host ist noch nicht bedienbar; M1 prüft die Sequenz, nicht Eingabe oder Kamera.

## M2: 480×270 und erste Bedienung

M2 ist bestanden, wenn der Host aus dem 480×270-Renderpuffer in ein ganzzahlig skaliertes Letterbox-Fenster zeichnet, eine echte Klickfolge Zustand über das C-ABI ändert und dieselbe Tickzahl denselben Hash wie `simcore_cli` ergibt:

1. `make -C host` baut gegen den aktuellen `libsimcore.a`; `./host/build/where-we-are-host.exe --demo` endet mit Exit 0 und schreibt `raylib-m2-scaled.png`, `raylib-m2-interaction.png` und `raylib-m2-run.json`.
2. `python scripts/verify_m2.py` führt `host/m2_commands.txt` einmal mit `simcore_cli` aus und vergleicht Start-, 12-Tick- und 24-Tick-Hash.
3. `run.json` nennt 480×270-Renderziel, 1280×720-Fenster, Scale 2, Offsets 160/90, Viewport 960×540, drei Klickkoordinaten und die Auswahl P2.
4. Beide PNGs sind 1280×720, nicht identisch und wurden visuell auf Letterbox, Überlappung und Abschneiden geprüft.

Beleg: [raylib-m2-evidence.md](raylib-m2-evidence.md). M1 und der Preview-Prüflauf werden in diesem Slice nicht wiederholt. Der Host ist bedienbar, aber noch keine vollständige Spiel-UI.

## M3: UI-Schale mit Kernwerten

M3 ist bestanden, wenn Status, Auswahl, Arbeit und Ereignisse ausschließlich aus Kern-Views stammen, die Arbeitszuweisung über `SIMCORE_CMD_ASSIGN_WORK` läuft und dieselbe Klickfolge dieselben Hashes wie `simcore_cli` ergibt:

1. `make -C host` baut gegen den aktuellen `libsimcore.a`; `./host/build/where-we-are-host.exe --demo` endet mit Exit 0 und schreibt `raylib-m3-shell.png`, `raylib-m3-interaction.png`, `raylib-m3-events.png` und `raylib-m3-run.json`.
2. `python scripts/verify_m3.py` führt `host/m3_commands.txt` einmal mit `simcore_cli` aus und vergleicht Start-, Arbeits- und End-Hash.
3. `run.json` nennt 288 Ticks/Tag 2, P2, Arbeitsplatz #4, ein Kernereignis und die drei Layoutprüfungen für 960×540, 1280×720 und 1920×1080.
4. Die drei PNGs sind 1280×720, paarweise verschieden und wurden visuell auf Letterbox, Überlappung und Abschneiden geprüft.

Beleg: [raylib-m3-evidence.md](raylib-m3-evidence.md). M1/M2 und der Preview-Prüflauf werden in diesem Slice nicht wiederholt. M3 ist eine UI-Schale, keine vollständige Spiel-UI.

## M4: Gelände, Weltbild und HUD

M4 ist bestanden, wenn der Atlas aus den Zeichnungen gebaut wird, die Kernkarte in CLI und Host denselben Digest liefert, die neun Content-Stätten auf begehbaren Kernfeldern stehen, das Weltbild bei 20/100/450 ohne Weichzeichnen zeichnet und das HUD im Bildschirmraum liegt:

1. `python scripts/build_asset_atlas.py` schreibt `atlas.png`, `atlas.bin`, `manifest.json`; `host/assets.c` lädt sie einmal mit Point-Filter.
2. `./host/build/where-we-are-host.exe --map` schreibt `raylib-p2-map.json` mit 128×80 und Digest `f471a9e4…`.
3. `--demo` schreibt die M3-Hashes `de9fce07…` → `107e3228…` → `99138aeb…`; `verify_m3.py` vergleicht sie mit der CLI.
4. `--world` schreibt `raylib-p4-world.json`: Sichtleiter 20/100/450, Klick Feld 63/39 = Stätte #1, Hash vor/nach gleich, Gelände-Digest `87f1e7fc…`.
5. `--hud` schreibt 2×/4×-PNGs, Texte aus `content/strings.json`, Hash unverändert, kein Hash/Tick in der Spiel-UI.
6. `python scripts/verify_m4.py` prüft alle M4-PNGs, JSONs, den Klick gegen `simcore_get_site_at` und die Stringtabelle.

Beleg: [raylib-m4-evidence.md](raylib-m4-evidence.md). Die Sichtprüfung der PNGs ist erfolgt; Räume im Weltbild, Weltklick für Arbeit/Bauen und Touch bleiben offen.

## Android und Browser

Android und Browser sind **nicht** gebaut und nicht abgenommen. Ein Defold-Build mit echtem SDK/Build-Server ist nicht nachgewiesen. Wenn diese Ziele wieder aufgenommen werden, brauchen sie ein eigenes Gate:

1. Build und Start auf einem Android-ARM64-Ziel.
2. HTML5-Build in einem echten Browser, nicht-threaded als Pflichtpfad.
3. Dieselbe C-Quellbasis auf beiden Zielen.
4. Seed plus identische Command-Sequenz ergeben denselben kanonischen Hash.
5. Touch und Maus erzeugen denselben fachlichen Command.
6. Lokaler Save-Roundtrip und Offline-Fortsetzen.
7. Screenshots und Logs aus den echten Ziel-Builds.

Der Desktop-Beleg wird nicht auf Android oder Browser übertragen. Fehlende Plattformbelege bleiben BLOCK/NO-GO.

## Simulation nach Gate 0, M1, M2 und M3

1. Hash zweimal ohne Commands: identisch.
2. Dieselbe Command-Folge zweimal: identisch, einschließlich `SelectCohortMember`.
3. Kamera und UI ändern den Hash nicht.
4. Zählgleichheit nach Individualisieren und Zurücklegen.
5. Axt aus Startgütern ohne negative Lots.
6. Pflug ohne Erkenntnis `plow`: keine Herstellung.
7. Pflug mit Erkenntnis, aber ohne Schmiedekunst 40: keine Herstellung.
8. Der Praxispool hat keine persönliche Obergrenze; zwei Bauern addieren Beiträge.
9. Save mitten in `IN_TRANSIT` erhält den offenen Vorgang.
10. Beschädigtes Save-Segment wird erkannt; der letzte gültige Stand bleibt wiederherstellbar.
11. Zwei offline divergierte Saves überschreiben einander nicht.

## Profiling und Skalierung

Profile 5, 48, 150, 500, 10.000 und 100.000 Einwohner sind getrennte Läufe. Zu protokollieren sind Gerät/CPU, OS, Compiler/Build-Target, Median, p95, maximaler Tick, Speicher, Renderzeit, Ladezeit und Save-Größe. Auf Mobilgeräten zusätzlich Temperatur-/Throttling-Verhalten.

Für den Raylib-Host kommt die Bildrate und die tatsächliche Fenstergröße hinzu. Ein Screenshot belegt die Darstellung, nicht die Simulationskorrektheit. DOM-Tests und statische Vorschauen sind kein Simulationsbeweis.

## Spielscheibe im Browser

`python preview/server.py` startet Port 3000. Die Seite führt den echten Kern aus (`cpp-core/build/simcore_cli`); der Server rechnet nichts. Sie zeigt die Entwicklungsscheibe mit fünf Menschen und 42,0 Nahrung im Startlager (4.375 milli-Einheiten pro Tag). Ein Hungertag ist ein Zustand; die Sandbox endet nur, wenn alle Bewohner gestorben sind.

Die Seite zeichnet die Welt aus `assets/` (JSON plus Palette, ganzzahlig skaliert) und animiert Figuren, Feuer und Feld. Bürger zeigen Hunger und Erholung aus dem Kern. Die Karte kommt aus `assets/atlas` (Zelle 16 px, 2× gezeichnet); Wege rechnet A* auf den blockierten Zellen. Ein `POST /api/game` ist auf 300 Commands begrenzt; das ist eine Transportschranke, keine Simulationsregel.

Der Preview-Prüflauf aus Zyklus 35 meldet **66/66**. Er wurde im Gate-0- und im M1-Slice nicht neu ausgeführt, weil sich am Preview nichts geändert hat. Das ist kein Host-Beleg und keine Plattformabnahme.

## Was ein Lauf nicht belegt

- Ein PASS des Preflights belegt keine Spielbarkeit.
- Ein Fensterbild belegt keinen Tick und keine Wirtschaft.
- Ein Preview-Check belegt keinen Android- oder Browser-Build.
- „308/0" belegt die geprüften Kernregeln, nicht die noch fehlenden Personen-, Kohorten- und Produktionsketten.
