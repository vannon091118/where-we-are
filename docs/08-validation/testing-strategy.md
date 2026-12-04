# Tests

Pre-0.1 prüft Dokumente, JSON und den C11-Kern. Ein erfolgreicher Dokumenten-Preflight ist kein Spiel und kein Engine-Build. Ein grüner Parser ist kein Fenster.

## Stehende Regel

Jeder Test muss die Umsetzung belegen **und widerlegen**. Ein grüner Happy Path allein ist kein Beleg.

- **Gegenprobe:** Happy Path grün (Exit 0), injizierter Fehler rot (Exit ungleich 0) mit spezifischem Marker, Rückbau wieder grün (Exit 0).
- **Einhängen:** Jeder neue Test wird als eigener Fall in `scripts/redteam.py` eingetragen und damit Teil von `make redteam`.
- **Marker-Pflicht:** Der Marker muss die konkrete Meldung sein (zum Beispiel `Paritaet contentDigest`, `StartHash weicht ab`). Ein Marker, der schon im Happy Path vorkommt, macht den Fall BAD.
- **Traceback ist kein Fang:** Ein Absturz oder Traceback zählt nicht als Fangerfolg; ohne Marker ist der Fall BAD.
- **Goldwerte:** Schreiben nur `make parity` und `make golden`. Jeder Goldwechsel ist ein eigener Commit mit Grund. Ohne Kernänderung darf sich kein Wert bewegen; mit Kernänderung muss der Ergebnis-Hash abweichen; der Startzustand bleibt Pflicht-Invariante.
- **Reihenfolge:** Vor jeder Anpassung eines Goldwerts läuft der Gegenbeweis (`make redteam`), danach die volle Kette.
- **Vor Merge:** `python scripts/adversarial_review.py` (oder `scripts/pre_merge_gate.py <befehl>`) prüft Preflight, Parity, Golden und ausgewählte Red-Team-Fälle in einem Lauf; beide sind Standalone-Werkzeuge ohne automatische Verdrahtung.
- **Umgebung:** eigener Git-Worktree auf HEAD, Arbeitsbaum unberührt, lokal, kein CI, kein Workflow.

## Patch-Validatoren und Mirror

Jeder Patch wird nach betroffenen Sprachen geprueft
(`scripts/patcher/patch_validators.py`): Python (Syntax, lokale Importe), JSON
(Parser), Markdown (Ueberschrift, lokale Links), HTML (Tag-Ausgleich),
JavaScript (`node --check`), C (nur nativer Build). Fehlende Werkzeuge melden
`TOOLCHAIN_REQUIRED`, unbekannte Endungen `UNSUPPORTED`; kein Typ gilt still als
bestanden. `scripts/patcher/patch_check.py` fuehrt zusaetzlich Basis-, Hash- und
Impact-Pruefung aus (`config/patch-contracts.json`).

Die native Referenz (`docs/08-validation/patch-mirror.json`,
`scripts/patcher/patch_mirror.py`) entsteht nur aus echten C-Laeufen. Gegenproben
in `scripts/redteam.py`: verdrehter `referenzHash` (`MIRROR_INVALID`), geaenderte
Kernquelle (`MIRROR_STALE`) und kaputtes JSON (`json_syntax`). Die Draw-Paritaet
vergleicht nur `id`, `x`, `y`, `frame`, `layer`; Pixelgleichheit und
Desktop-/Browser-Paritaet sind damit nicht belegt.

## Patch-Workflow-Tests

Die Pruefungen des Patch-Workflows haben eigene Suiten ohne Netz:
`scripts/patcher/patch_tests.py`, `patch_validators_tests.py`,
`patch_mirror_tests.py`, `patch_impact_tests.py`,
`patch_tests_rollback.py` und `patch_bundle_tests.py`. `scripts/ci_lokal.sh`
prueft zuerst das Buendel (`patch_bundle.py --check`), faehrt dann die Suiten
und zuletzt die Erwartungsliste; `patch_tests_rollback.py` ruft es nicht auf.

`patch_bundle_tests.py` deckt zusaetzlich ab:

- Generatorhaertung: eine fremde Datei plus `--schreiben` endet mit Exit 1, der
  SHA-256 der Liste bleibt gleich; `--neu` uebernimmt, `--check` ist danach
  gruen; geloeschte Datei reduziert die Liste korrekt.
- Schmuggel: falsch benannte Dateien in `.agents_factory/`, `cpp-core/build/`,
  `build/assets/` und `artifacts/`, Bytecode fremder Interpreterversionen,
  Symlinks und manipulierte Listen werden je mit Pfad gemeldet; Wildcards,
  `..`, absolute Pfade und eine leere Liste sind BLOCK.
- Ebenentrennung: `patch_bundle` endet in der Kopie mit Exit 1 und nennt den
  Pfad; `scripts/ci_lokal.sh` prueft das Buendel als ersten Schritt, `make gate`
  endet mit Exit 2 und nennt `BUNDLE: BUNDLE_FAIL` samt Pfad; Preflight laeuft
  danach nicht mehr (`Ergebnis:` fehlt in der Ausgabe). Der Test misst genau
  das und behauptet keine Kausalitaet darueber hinaus.

Der Stempel (`scripts/preflight_run_evidence.py --stempel`) startet dieselbe
Suite und uebernimmt Exit und `Ran N tests`; ein gebrochener Testfall bricht mit
`BLOCK` ab und laesst den Beleg unveraendert. Die Zahlen im Beleg stammen damit
aus einem Lauf, nicht aus dem Quelltext.

## Gate 0: Desktop-Host

Gate 0 ist für den Desktop bestanden. Der Beleg besteht aus vier Dingen, nicht aus einer Behauptung:

1. Der Host baut aus dem gepinnten Raylib 5.5 und dem aktuellen `libsimcore.a`.
2. `host/build/where-we-are-host` öffnet ein Fenster mit 1280×720.
3. `artifacts/evidence/M0/window.png` ist ein echtes 1280×720-PNG aus dem Fensterpuffer; die Sichtprüfung ist erfolgt.
4. `artifacts/evidence/M0/run.json` nennt Raylib 5.5, OpenGL 2.1, Fenstergröße und `core: linked`.

Der Kern-Testlauf ist grün, 0 fehlgeschlagen (Zahl und Stand: [task-status](../09-planning/task-status.md)); M1–M3.4 meldeten historisch 304 (Changelog 2026-11-28). Gate 0 belegt nur Fenster und Link; den ersten Simulationsframe liefert M1.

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

1. Der Lauf ist historisch; `--demo` verweigert seit M3.2 das Überschreiben des archivierten M3.1-Stands. Die Dateien `raylib-m2-scaled.png`, `raylib-m2-interaction.png` und `raylib-m2-run.json` bleiben unverändert im Baum.
2. `python scripts/verify_m2.py` führt `host/m2_commands.txt` einmal mit `simcore_cli` aus und vergleicht Start-, 12-Tick- und 24-Tick-Hash.
3. `run.json` nennt 480×270-Renderziel, 1280×720-Fenster, Scale 2, Offsets 160/90, Viewport 960×540, drei Klickkoordinaten und die Auswahl P2.
4. Beide PNGs sind 1280×720, nicht identisch und wurden visuell auf Letterbox, Überlappung und Abschneiden geprüft.

Beleg: [raylib-m2-evidence.md](raylib-m2-evidence.md). M1 und der Preview-Prüflauf werden in diesem Slice nicht wiederholt. Der Host ist bedienbar, aber noch keine vollständige Spiel-UI.

## M3: UI-Schale mit Kernwerten

M3 ist bestanden, wenn Status, Auswahl, Arbeit und Ereignisse ausschließlich aus Kern-Views stammen, die Arbeitszuweisung über `SIMCORE_CMD_ASSIGN_WORK` läuft und dieselbe Klickfolge dieselben Hashes wie `simcore_cli` ergibt:

1. Der Lauf ist historisch; `--demo` verweigert seit M3.2 das Überschreiben des archivierten M3.1-Stands. Die Dateien `raylib-m3-shell.png`, `raylib-m3-interaction.png`, `raylib-m3-events.png` und `raylib-m3-run.json` bleiben unverändert im Baum.
2. `python scripts/verify_m3.py` führt `host/m3_commands.txt` einmal mit `simcore_cli` aus und vergleicht Start-, Arbeits- und End-Hash.
3. `run.json` nennt 288 Ticks/Tag 2, P2, Arbeitsplatz #4, ein Kernereignis und die drei Layoutprüfungen für 960×540, 1280×720 und 1920×1080.
4. Die drei PNGs sind 1280×720, paarweise verschieden und wurden visuell auf Letterbox, Überlappung und Abschneiden geprüft.

Beleg: [raylib-m3-evidence.md](raylib-m3-evidence.md). M1/M2 und der Preview-Prüflauf werden in diesem Slice nicht wiederholt. M3 ist eine UI-Schale, keine vollständige Spiel-UI.

## M3.1: Commandfreie Grund-UI in S0

M3.1 ist bestanden, wenn die Grund-UI ausschließlich aus Kern-Views gezeichnet
wird, S0 keinen Command sendet und alle drei Zielauflösungen sowie der
UI-Dump geometrisch sauber sind:

1. Der historische Lauf liegt als drei PNGs, drei UI-Dumps, `run.json` und `state.json` vor; er wird in M3.2 nicht neu erzeugt.
2. Der damalige Verifier prüfte Kernhash, Tick 0, leere Commands, 5/9/23/12 State-Views, alle drei PNG-Größen, Pixel-SHA über dekodierte RGBA und die Wiederholung. Der aktuelle `scripts/verify_sequence.py` prüft S1/S2.
3. Der UI-Dump hat 75 Widgets; alle Texte `fits: true`, alle Rects im Clip `[0,0,480,270]`, Panels/Karten/Werkzeuge ohne Überlappung, Werkzeug-Hitboxen gleich ihren Rects, genau ein Fokus (`toolbar.4`) und vier Disabled-Gründe.
4. Die drei PNGs sind exakt 960×540, 1280×720 und 1920×1080; Letterbox 0/0, 160/90, 0/0; Skala 2, 2, 4. Sie wurden visuell geprüft; Umlaute sind sichtbar.

Beleg: [raylib-m3.1-evidence.md](raylib-m3.1-evidence.md). M3.1 ist eine
commandfreie Grund-UI; der aktuelle Verifier prüft seit M3.2 die Sequenzen
S1/S2. Der S0-Lauf bleibt als archivierter Beleg erhalten und wird nicht
neu erzeugt.

## M3.2: Auswahl/Lage mit S1 und S2

M3.2 ist bestanden, wenn Figur, Site und Raum per Klick auswählbar sind,
der Inspektor aus Kern-Views gespeist wird und S1/S2 als echte Sequenzen
inklusive Wiederholung belegt sind:

1. `make -C host all` baut gegen `libsimcore.a`; das interaktive Fenster
   öffnet den M3.2-Zustand ohne Command.
2. `./host/build/where-we-are-host --sequence S1` und `--sequence S2`
   schreiben je `run.json`, `state.json`, neun PNGs und neun UI-Dumps.
3. `python scripts/verify_sequence.py` prüft Seed, Command-Allowlist,
   Tick-Summe, erwartete Diffs, Start-/End-Hashes, State↔Inspektor,
   Trefferflächen, Screen→Virtual, Textgrenzen, Pixel-SHA und alle 18
   Zielbilder.
4. `python scripts/verify_sequence.py --repeat` fährt beide Sequenzen erneut
   und verlangt byte-identische Belege.
5. Die 18 PNGs sind exakt 960×540, 1280×720 oder 1920×1080; alle wurden
   visuell auf Auswahl, Inspektor, Ursache am Objekt, Letterbox und
   Abschneiden geprüft.

Beleg: [raylib-m3.2-evidence.md](raylib-m3.2-evidence.md). S1 belegt Tag 1
und die Tagesration, S2 den 100-Punkte-Arbeitszyklus mit Transfer und
Mahlzeit. Karte und Kamera liefert M4; Save und Touch bleiben offen.

## M3.3: Arbeit und Bauen mit S3

M3.3 ist bestanden, wenn die Werkzeugleiste eine gewählte Person einer
Arbeits-Site zuweist und den ausgewiesenen Bauplatz 7,0 als Weg baut,
jeweils über echte Kern-Commands und mit byte-identischer Wiederholung:

1. `make -C host all` baut gegen `libsimcore.a`; das interaktive Fenster
   öffnet den M3.3-Zustand ohne Command.
2. `./host/build/where-we-are-host --sequence S3` spielt sechs sichtbare
   Klicks und neun Shots über `host/s3_commands.txt` und schreibt
   `raylib-m3.3-s3-run.json`, `-state.json`, neun PNGs und neun UI-Dumps.
3. `python scripts/verify_m33.py` prüft Seed, Command-Datei, Start-/End-Hash,
   Arbeitsplatz 2→4, Räume 1→2, Weg 7,0, Ast 59→58, Klickpfade,
   Screen→Virtual, UI-Fokus/Disabled/Grund, Inspektor, Textgrenzen und
   Pixel-SHA.
4. `python scripts/verify_m33.py --repeat` fährt S3 erneut und verlangt
   byte-identische Belege.
5. Die neun PNGs (Arbeit, Bau, Raum in 960×540, 1280×720, 1920×1080)
   wurden visuell auf Werkzeugfokus, Bauplatz, Raum 2, Skalierung/Letterbox
   und Abschneiden geprüft; die 1280×720-Dateien blieben byte-identisch.
6. `python scripts/verify_sequence.py --repeat` bleibt für S1/S2 grün; der
   M3.2-Auswahlmodus wird nicht neu interpretiert.

Beleg: [raylib-m3.3-evidence.md](raylib-m3.3-evidence.md). M3.3 endet bei
Arbeit/Bauen und dem festen Bauplatz; Karte, Kamera und Raumtyp-Auswahl
bleiben offen.

## M3.4: Bedürfnisse/Wissen sichtbar mit S4

M3.4 ist sichtbar bestanden, wenn die S4-Fläche Bedürfnisse, Mahlzeit und
Wissen aus echten Kern-Views zeigt und die neun Bilder in drei Auflösungen
sauber sind:

1. `make -C host all` baut den M3.4-Modus gegen `libsimcore.a`.
2. `./host/build/where-we-are-host --sequence S4` spielt
   `host/s4_commands.txt`: Person wählen, Ticks, Arbeit an Busch/Baum/Stein,
   Rezepte 19/15/10/12, Erzgräber an Site #5. Jede Zeile ist ein echter
   Kern-Command; es gibt keine gesetzten Pools oder direkten Zustandsgriffe.
3. `python scripts/verify_m34_visible.py` prüft Start-/End-Hash, Tick 4.490,
   Tag 31, drei Erzgräber, zwei Buscharbeiter, Ressourcen, Extraktionspool,
   Erkenntnis id 4, Rezept 14, alle neun PNGs/UI-Dumps, Textgrenzen,
   Klickpfade und Pixel-SHA.
4. `python scripts/verify_m34_visible.py --repeat` verlangt byte-identische
   Belege. `python scripts/verify_m33.py --repeat` bleibt für S3 PASS; die
   M3.1–M3.3-PNGs/UI-Dumps werden nicht neu geschrieben.
5. Die drei Ansichten in 960×540, 1280×720 und 1920×1080 wurden visuell auf
   Status, fünf Bedürfniszeilen, Wissenspanel, Fokus, Letterbox und
   Abschneiden geprüft.

Die headless S5/S6-Prüfung bleibt zusätzlich bestehen:
`python scripts/verify_m34.py --repeat` prüft die Mahlzeitkette und die
physische Kette inklusive Barren und Freischaltung.

Belege: [m34-visible-evidence.md](m34-visible-evidence.md) und
[m34-headless-evidence.md](m34-headless-evidence.md). Kamera, Karte und eine
frei bedienbare Rezeptauswahl bleiben offen.

## M4: Feldkarte, Weltbild und HUD

M4 ist bestanden, wenn Gelände und Stätten aus dem Kern stammen und vier
getrennte Belege aus dem echten Host vorliegen:

1. `python scripts/build_gelaende_atlas.py` und
   `python scripts/build_asset_atlas.py` bauen `build/assets/atlas.png` und
   `atlas.bin` aus 226 Zeichnungen; `--assets` schreibt P1 und den
   Animationsstreifen.
2. `--map` baut dieselbe M4-Welt wie P4 und schreibt die 128×80-Feldkarte mit
   Anker 64/40, Zählung je Feldart und Digest.
3. `--world` fährt die Sichten 20/100/450 %, das Abendlicht und den Klick auf
   Stätte #1; der Hash bleibt vor und nach Kamera/Auswahl gleich.
4. `--hud` zeigt dieselbe Welt mit HUD in 1280×720 und 1920×1080; die Texte
   kommen aus `content/strings.json` über `HOST_STRINGS`.
5. `python scripts/verify_m4.py` prüft Maße, Feldzählung, Digest-Gleichheit
   zwischen P2 und P4, Hash-Stabilität, Sichtleiter, Klick, HUD-Texte, den
   Beleg-Takt gegen `host/evidence_time.h` und alle zehn Belegbilder per
   Pixel-SHA.
6. Die statischen Modi sind byte-reproduzierbar: zwei direkt aufeinanderfolgende
   Läufe von `--assets`, `--map`, `--world`, `--hud` und `--sequence S1/S2`
   liefern dieselben Bytes. `--world-live` bleibt bewusst an der Wanduhr.

Die Feldkarte ist opt-in: `simcore_generate_terrain` erzeugt sie,
`simcore_enable_field_map` schaltet Footprint-Prüfung und Stempel. Welten
ohne Karte behalten Save-Version 12 und ihre Hashes; der Kern-Test prüft
beide Pfade (1.422 zu 11.686 Byte, Version 12 zu 13).

Beleg: [raylib-m4-evidence.md](raylib-m4-evidence.md).

## M5: Arbeit, Platzierung, Räume und Inspektor

M5 ist belegt, wenn die Live-Pfade echte Kern-Commands senden und der eigene
Verifier die Belege fail-closed prüft. M5.1 bis M5.5 sind belegt:

1. `make -C host` baut gegen `libsimcore.a`; `--m51-check` und
   `--m52-check` schreiben die M5-Belege.
2. `--m51-check` prüft zuerst den Kernfehler `-18` an Stätte 1, wählt dann
   Person 2, sendet `SIMCORE_CMD_ASSIGN_WORK(2, 4)` und belegt Arbeitsplatz
   0 → 4 mit Hash `267a11f7…`.
3. `--m52-check` baut Haus 63/39, Feld 66/38 und Werkstatt 65/42 über
   `SIMCORE_CMD_BUILD_ROOM`, bucht die Kosten, prüft die drei `-15`-Fälle
   und belegt Hash `da86f357…`.
4. `python scripts/verify_m5.py` prüft Klickpfade, Hashes, Raumfelder,
   Panels (inklusive gefüllter Ereigniszeile im PNG), die M5.3-Dachokklusion
   und die First-/Traufenflächen in 480×270/960×540/1920×1080.
   `python scripts/verify_roof_lod.py` prüft zusätzlich Dachokklusion und die
   aktuellen M6-LOD-Stufen 20/45/100/450;
   `python scripts/verify_roof_negative.py --negative first|eave` entfernt
   First oder Traufe und muss fehlschlagen;
   `python scripts/verify_m50.py` prüft den M5.0-Tick gegen `simcore_cli`.
5. `python scripts/preflight.py` meldet PASS; der Kern-Testlauf ist grün (Zahl und Stand: [task-status](../09-planning/task-status.md)).
   `python scripts/verify_m5.py`, `python scripts/verify_roof_lod.py` und
   `python scripts/verify_save_store.py` enden mit Exit 0.

First und Traufe sind belegt; offen ist M7. Details und Grenzen:
[m5-evidence.md](m5-evidence.md).

## M6: Wege, Agenten, Transport und LOD

`scripts/verify_m6.py` prüft den M6-Kernbeleg und den Host-LOD-Beleg
fail-closed: Route und 20 Agenten, Wear-Kosten, Trägerkapazität/Cargo,
Save-Parität und die vier Zoomstufen 20/45/100/450 %. Der Host-Hash ist
`d43fac48f6f8…`; die Bilder liegen unter
`docs/09-planning/bilder/m6-agents-*.png`. Die M6-LOD-Welt hat keine Haeuser;
sie belegt Agenten-LOD, nicht Dachokklusion. Deshalb bleibt die M5.3-Dachpruefung
im M5-Verifier und zusaetzlich als eigene `scripts/verify_roof_lod.py`-Abnahme
erhalten; die Zusatzabnahme prueft Dach plus die aktuellen M6-Zoomstufen. M5.3 blockiert M6 nicht mehr.

## SaveStore (Phase 6)

`host/save_store.c` schreibt den kanonischen Kern-Save in drei Slots. Jeder
Schreibvorgang geht in eine Temp-Datei, wird gespuelt und erst dann atomar
ersetzt; ein Abbruch vor dem Ersatz laesst den alten Slot stehen, und eine
liegengebliebene Temp-Datei aendert den Slot nicht. `--save-check`
prueft den Hash-Roundtrip, einen zweiten Save ohne Verdopplung, einen
beschaedigten Slot, den Abbruch und das Live-Menue (F5, Slot 1-3, S/L).
`python scripts/verify_save_store.py` wiederholt den Lauf gegen dasselbe
Datenverzeichnis, prueft alle Flags, die Slot-Dateien, das Fehlen von
Temp-Dateien und mindestens 200 Textpixel im Menuebild. Beleg:
[save-store-check.json](../09-planning/bilder/save-store-check.json) und
`docs/09-planning/bilder/save-store-menu-1920x1080.png`. Der M5.1-Hash bleibt
unberuehrt; Android, Browser und Cloud sind nicht Teil dieses Belegs.

## Android und Browser

Android und Browser sind **nicht** gebaut und nicht abgenommen. Defold ist Archiv (D-79); ein Defold-Build ist kein Ziel mehr. Wenn diese Ziele wieder aufgenommen werden, brauchen sie ein eigenes Gate:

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

## Zeilenenden der Belege

`.gitattributes` checkt die Beleg-JSONs unter `docs/09-planning/bilder/` mit LF aus. Die Verifier verlangen byte-identische Belege; CRLF aus einem Windows-Checkout würde `--repeat` schon beim ersten Lauf nach dem Auschecken als geänderte Dateien blockieren, obwohl der Inhalt gleich ist.

## Was ein Lauf nicht belegt

- Ein PASS des Preflights belegt keine Spielbarkeit.
- Ein Fensterbild belegt keinen Tick und keine Wirtschaft.
- Ein Preview-Check belegt keinen Android- oder Browser-Build.
- Der SaveStore-Beleg gilt fuer den Desktop-Adapter, nicht fuer Android- oder
  Browser-Speicher.
- Der grüne Kern-Testlauf belegt die geprüften Kernregeln, nicht die noch fehlenden Personen-, Kohorten- und Produktionsketten.
