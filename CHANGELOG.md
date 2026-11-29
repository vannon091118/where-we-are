# Änderungsprotokoll

## Bedienbare Weltansicht und Stättenkoordinaten, 29.11.2026

- **Host & Content:** `host_build_world()` setzt die M4-Stätten wieder auf die Kartenkoordinaten; `--world-live` zoomt um den Zeiger, verschiebt die Kamera zoomabhängig, wählt Stätten per Klick und zeigt ein HUD. Streuung liegt gebacken im Chunk, Figuren stehen am Arbeitsplatz aus der Kern-View, P2 und P4 teilen eine Welt (Digest `87f1e7fc…`, P4-Hash `bea0b0df…`). Die Clip-Registry liegt einheitlich als sechs Einzelclips unter `content/animations/`, wandert über `scripts/gen_host_clips.py` in `HOST_CLIPS` und steuert Sprite und Frame der Figuren. S1/S2 sind mit dem aktuellen Kern neu erzeugt (Start `1e6982f9…`, S1 `33a48ac0…`, S2 `9abc1f80…`); die M1–M3.4-Belege sind als historisch gekennzeichnet, `verify_m1/m2/m3.py` prüfen die CLI-Reproduktion gegen die Regressionsbasis `raylib-cli-baseline.json` (aus der CLI am Commit `3c60ee0`, keine Host-Parität). Belege: 335/0 Kern-Tests, alle sieben Verifier PASS, Preflight PASS; Details im [M4-Beleg](docs/08-validation/raylib-m4-evidence.md).

## M4 auf den M3.4-Stand portiert, 29.11.2026

- **Merge statt Neubau:** `m4/visual-systems` ist in `main` gemergt. Die neun Konflikte lagen in Doku, `host/Makefile` und `host/sim_host.c`; die M3.1–M3.4-Dateien bleiben erhalten.
- **Gelände ist opt-in:** `simcore_init` erzeugt keine Karte mehr. `simcore_generate_terrain` baut sie, `simcore_enable_field_map` schaltet Footprint-Prüfung und Stempel vor dem Anlegen der Stätten ein. Welten ohne Karte schreiben Version 12 mit 1.422 Byte; die M4-Welt Version 13 mit 11.686 Byte. S1–S4 und S5/S6 bleiben byte-identisch (S5 `04911823…`, S6 `424a6c62…`).
- **Content:** `content/site-instances.json` trägt `x`/`y` für das M3-Raster und `mapX`/`mapY` für die 128×80-Region; `scripts/gen_host_content.py` erzeugt beide Reihen. Keine zweite Zahlenquelle im Host.
- **Host:** `--assets`, `--map`, `--world` und `--hud` sind wieder erreichbar; `host/map_demo.c` zeichnet dieselbe M4-Welt wie P4. `--sequence S1` bis `S4` und das interaktive Fenster sind unverändert.
- **Belege:** P1 Atlas 125 Zeichnungen; P2/P4-Feldkarte 128×80 v1, Anker 64/40, Digest `87f1e7fc…`; P4-Weltbild 20/100/450 % und Abendlicht mit Hash `de9fce07…`; P5 HUD in 1280×720 und 1920×1080. `scripts/verify_m4.py` prüft Maße, Digest-Gleichheit, Hash-Stabilität, Sichtleiter, Klick und Strings.
- **Kern:** `make -C cpp-core test` meldet **314 bestanden, 0 fehlgeschlagen**, davon zehn neue Geländeprüfungen (Save-Größe, Version, Digest, Roundtrip).
- **Grenze:** Arbeit, Bauen und Inspektor bleiben in der M3.3-Schale; das M4-Weltbild ist eine eigene Ansicht, keine zweite Spiel-UI. Räume erscheinen dort noch nicht.

## Gate und Arbeitsbaum stabilisiert, 29.11.2026

- **Zeilenenden:** `.gitattributes` checkt die Beleg-JSONs unter `docs/09-planning/bilder/` mit LF aus. Die `--repeat`-Prüfungen von S1–S4 vergleichen Belege byteweise; CRLF aus dem Windows-Checkout blockierte sie beim ersten Lauf nach dem Auschecken als geänderte Dateien, obwohl der Inhalt gleich war.
- **Lokales Archiv:** `legacy/` steht jetzt in `config/preflight.json` unter `exclude_directories`. Der Ordner ist ein nicht versionierter Stand und lieferte Marker, tote Links und eine doppelte Phasenreihenfolge in den Scan; der Vertrag nennt die Ausnahme.
- **Belege:** `make -C cpp-core test` meldet 304/0. `verify_sequence.py --repeat`, `verify_m33.py --repeat`, `verify_m34_visible.py --repeat` und `verify_m34.py --repeat` melden PASS; S5/S6 sind byte-identisch.

## Worktree-Setup: lokale Artefakte und Abhängigkeiten, 28.11.2026

- **Lokale Ablagen ignoriert:** `.claude/`, `.cloud-attachments/`, `.freebuff/`, `.temp/`, `.xyz/` und `*.xyz` stehen jetzt in `.gitignore`. Worktrees, Tool-Zustand und temporäre Ablagen bleiben damit aus dem Basis-Repository.
- **Requirements:** `requirements.txt` dokumentiert, dass die Python-Werkzeuge nur die Standardbibliothek ab Python 3.12 nutzen; `python -m pip install -r requirements.txt` ist der direkte Worktree-Einstieg. Die echten C-Abhängigkeiten bleiben der lokale w64devkit und das gepinnte Raylib, das `scripts/fetch_raylib.py` nach `build/vendor/` zieht.
- **README:** eigener Abschnitt „Abhängigkeiten“ mit Python-Version, Toolchain und Raylib-Weg.

## M3.4: Bedürfnisse und physische Ressourcenkette, 28.11.2026

- **S5 Bedürfnisse:** `provisions.fed` liest `citizens_fed_milli` als echte Mahlzeitbuchung; der Kern führt weiterhin `TO_FOOD → EATING → Arbeit/Ruhe`. S5 belegt nach 100 Ticks fünf Mahlzeiten (4.375 Milli), Lager 42.000 → 37.625, Ruhe bei Person 5, Hash `04911823…`; Start `221ebda2…`.
- **S6 physische Kette:** Rezepte können jetzt bis zu drei Zusatzmaterialposten tragen (`simcore_add_recipe_input`, `recipe_input`). Der Kern prüft und bucht alle Posten gemeinsam; kein Ertrag ohne Werkzeug oder Material. Die M3.4-Welt meldet `stone_pick` (Ast/Stein/Feuerstein), `anvil` (Stein/Ast), `charcoal` (Holz) und `iron_bar` (Erz/Holzkohle/Amboss) aus `content/` an und ersetzt dafür nur in dieser Welt das nicht benötigte Kohle-Rezept durch `hand_gather_flint`. S6 trägt Äste/Stein von den Stätten, sammelt Feuerstein, baut Hacke/Amboss, macht Holzkohle, haut Erz und schmiedet einen Barren; nach Tick 0 gibt es keine `add`-Buchung. Endstand Tick 3.415: Barren 1.000, Extraktionspool 9.510, Erkenntnis id 4; das freigeschaltete Schacht-Rezept verbraucht sechs Holz und liefert bei Fähigkeit 384 **9.680** Erz (Basis 2.000), Hash `424a6c62…`.
- **Headless statt GPU:** `scripts/verify_m34.py --repeat` spielt beide Sequenzen über `simcore_cli` und prüft Buchungen, Aktionen, Wissen, Freischaltung und Bytegleichheit. Es gibt in diesem Lauf bewusst keine neuen Raylib-PNGs und keine Fenstermessung; S1–S3 bleiben unangetastet. Die sichtbare M3.4-Anzeige und drei Auflösungen bleiben offen.
- **Grenze:** M3.4 ist headless belegt, nicht visuell abgenommen. M3.5 (Karte/Kamera) bleibt der nächste Schnitt.

## M3.3: Arbeit und Bauen mit S3, 28.11.2026

- **Werkzeuge:** Die M3.2-Werkzeugleiste ist jetzt funktional. „Arbeit“ weist die gewählte Person per Klick an einer Arbeits-Site zu (`SIMCORE_CMD_ASSIGN_WORK`); „Bauen“ baut den ausgewiesenen Bauplatz 7,0 als Weg (`SIMCORE_CMD_BUILD_ROOM`, Raum 2, 1 Ast). `host/actions.c` hält Werkzeugzustand, Trefferpfad und Meldungen; `host/m33.c`/`host/m33_io.c` fahren S3 und schreiben die Belege.
- **S3:** `host/s3_commands.txt` klickt Person 1, Werkzeug „Arbeit“, Site #4, Bauplatz, Werkzeug „Bauen“ und den Bauplatz. Ergebnis: Arbeitsplatz 2 → 4, Räume 1 → 2, Weg #2 auf Feld 7,0, Ast 59 → 58, Stein 80. Tick 0, Tag 0, Endhash `c0f3e224eeed5a6bf5e4cb37e4effcb1b24fcc2ba84a2d38809806e71fe08dae`; Start bleibt `6df07a3a…`.
- **UI:** Bauplatz als eigenes Weltobjekt mit Kern-Trockenlauf und Inspektor; nach dem Bau verschwindet er, Raum 2 erscheint, „Bauen“ wird disabled. Fokus, Disabled/Grund, Statusphase und Toolbar-Meldung sind im UI-Dump belegt. `host/ui_build.c` und `host/ui_cards.c` teilen die Zeichenpfade; M3.2 bleibt byte-identisch.
- **Belege:** Je Ansicht Arbeit, Bau und Raum ein PNG plus UI-Dump in 960×540, 1280×720 und 1920×1080 (neun PNGs/UI-Dumps), dazu `raylib-m3.3-s3-run.json` und `-state.json`. Pixel-SHAs 960/1280/1920: Arbeit `1d0ffa6d…`/`88a70779…`/`5d20c67a…`, Bau `ba2b88fd…`/`37c2a263…`/`648cd736…`, Raum `4a72fd5e…`/`5c3bafb2…`/`f1798442…`. Alle neun Bilder wurden gesichtet: Werkzeugfokus, Bauplatz/Inspektor, Raum 2, Letterbox bzw. Vollbild und der echte Start-Hash im Footer ohne Überlappung oder Abschneiden; die sechs 1280×720-Dateien blieben byte-identisch.
- **Verifier:** `scripts/verify_m33.py` prüft Seed, Command-Datei, sechs Klickaktionen, neun Shots in drei Auflösungen, Start-/End-Hash, Arbeitsplatz, Räume, Weg 7,0, Ressourcen, UI-Auswahl/Fokus/Disabled, Screen→Virtual, Textgrenzen, Pixel-SHA und `--repeat` byte-identisch. Der Generator erzeugt zusätzlich `host/s3_commands.txt`.
- **Geprüft:** Host-Build grün; `python scripts/verify_m33.py --repeat` PASS; `python scripts/verify_sequence.py --repeat` PASS für S1/S2 mit unveränderten 18 Bildern; M3.3-Doku in README, Roadmap, Testing, RTS-Konzept und neuem [M3.3-Beleg](docs/08-validation/raylib-m3.3-evidence.md).
- **Grenze:** keine Kamera, Karte, freie Raumtyp-Auswahl, mehrere Bauplätze, Save/Load oder Touch; diese bleiben für M3.5 ff. offen. M3.4 (Bedürfnisse/Wissen) ist der nächste Schnitt.

## M3.2: Auswahl/Lage mit S1 und S2, 28.11.2026 (Zyklus 41)

- **Auswahl/Lage:** Figuren, Stätten und ein gebauter Raum sind im 480×270-Host per Klick auswählbar. `host/selection.c` hält Trefferflächen und Auswahlmodell; die Trefferfläche ist exakt das gezeichnete Rect. Der Klick läuft durch `host_screen_to_virtual`, damit Letterbox und Skalierung in 960×540, 1280×720 und 1920×1080 gleich gelten. Person wählt über `SIMCORE_CMD_SELECT`; Site und Raum sind reine Anzeigeauswahl.
- **Inspektor:** Person, Site und Raum lesen ihre Felder aus den Kern-Views: Name/Rolle, Hunger, Aufgabe, Arbeitsplatz, Site-Vorrat, Rezept/Fortschritt, Zyklen, Raumstatus, Lage und Kosten. Die Ursache steht zusätzlich direkt am gewählten Weltobjekt (`world.<typ>.<id>.cause`) und wird im Inspektor ausführlicher wiederholt. Fokus liegt auf der Auswahl; alle fünf Werkzeuge sind disabled und nennen ihren Grund.
- **M3.2-Welt:** Ein echter Weg-Raum (#1, damals Feld 8,0, 1×1, 1 Ast/0 Stein; seit 29.11. Feld 61,38, weil 8,0 nicht bebaubar ist) entsteht über `SIMCORE_CMD_BUILD_ROOM`; der Start-Hash ist `6df07a3a9a66e6b456403d91434aaeb450d80f49d2ea78a0689243767e404424` (am 29.11. neu erzeugt: `1e6982f9228f232135747bd2b4b18557d7c14e113bee0e8f47c52a62c29e41f6`). Der M3.1-S0-Beleg bleibt archiviert.
- **S1:** `host/s1_commands.txt` führt `tick 144`. Tagesration 5 × 875 = 4.375 Milli; Lager 42.000 → 37.625, Staude 50.000; Tick 144/Tag 1, Hash `85fca85fe3a8410771b0ea0eea0ef6eb40ce0fb79e1b8fddfeae60fb43658606` (am 29.11. neu erzeugt: `33a48ac08eff8b9b7c92ad1632664f7c351f003a2ba1582f833b2b56f4d18bde`). Die Siedlungsration ist die Mahlzeitbuchung des Tages.
- **S2:** `host/s2_commands.txt` führt `tick 144`, `work 1 4`, `tick 50`. Ein 100-Punkte-Arbeitszyklus (`CITIZEN_WORK_CYCLE`) wird abgeschlossen: Zyklen 2 → 3, Staude 50.000 → 49.000 (Transfer 1.000), Mahlzeit 875, Lager 37.750; Tick 194/Tag 1, Hash `88af5503e9d2a9c2bdb54caeefba3bb92472a2a7e280949fcb37d849513fcab5` (am 29.11. neu erzeugt: `9abc1f802a7157ccf4f50ac039f4ded7dfbb42da8fc0c6eb356801887995e63c`).
- **Belege:** Je Sequenz `raylib-m3.2-s1-run.json`, `-state.json`, neun PNGs und neun UI-Dumps für Figur/Site/Raum in 960×540, 1280×720 und 1920×1080. Pixel-SHA über dekodiertes RGBA; alle 18 Bilder gesichtet, 89–90 Widgets je Dump, keine Textüberlappung oder Abschneidung.
- **Verifier:** `scripts/verify_sequence.py` prüft jetzt S1 und S2 mit Seed, Command-Allowlist, erwarteten Diffs, Kernwerten, State↔Inspektor, Trefferflächen, Screen→Virtual, Textgrenzen, Pixel-SHA und `--repeat` byte-identisch. Der Generator erzeugt zusätzlich `host/s1_commands.txt` und `host/s2_commands.txt`.
- **Geprüft:** Host-Build grün; `python scripts/verify_sequence.py --repeat` PASS mit unveränderten 18 Pixel-SHAs; Sichtprüfung ohne Überlappung/Abschneiden. Die Hotzone wurde für den Strict-Preflight geteilt (`ui_inspector.c`, `ui_chrome.c`, `m32_io.c`, `m32_geometry.py`, `m32_ui_checks.py`); Python- und PowerShell-Preflight melden PASS ohne WARN. M3.1 S0, M1/M2/M3 und der Kern-Testlauf wurden nicht wiederholt; Android/Browser bleiben ohne Build.
- **Grenze:** keine Kamera, Karte, Bau-/Arbeitswerkzeuge, Save/Load oder Touch; M3.3 ff. bleiben offen.

## M3.1: Commandfreie Grund-UI mit Pixel Operator, 28.11.2026 (Zyklus 40)

- **Grund-UI:** Statusleiste, Welt mit 3×3-Stättenkarten, Inspektor und Werkzeugleiste füllen den 480×270-Puffer ohne Überlappung oder Abschneiden. Deutsche Texte, Fokus auf „Hilfe“, vier disabled Werkzeuge mit Grund; S0 sendet keinen Command. `host/ui.c` zeichnet nur Kern-Views, `host/session.c` rendert/hasht, `host/demo.c` schreibt die Belege.
- **Pixel Operator:** `host/font.c` lädt `PixelOperator8.ttf` (8 px) und `PixelOperator.ttf` (16 px) über U+0020–U+00FF (224 Glyphen), `TEXTURE_FILTER_POINT`; `ÄÖÜäöüß`, `·` und `×` sind damit sichtbar. CC0-Quellen und Lizenz liegen in `assets/fonts/`; `.ttf/.otf` sind von der Preflight-Binärprüfung ausgenommen.
- **Belege:** `raylib-m3.1-s0-960x540.png`, `-1280x720.png`, `-1920x1080.png`, je ein `-ui.json`, `raylib-m3.1-s0-run.json` und `raylib-m3.1-s0-state.json`. 75 UI-Widgets, alle Texte `fits: true`, Panels/Karten/Werkzeuge ohne Überlappung; die drei PNGs wurden visuell geprüft. Pixel-SHA über dekodierte RGBA mit Standard-SHA-256: `57780632…`, `22cddbd1…`, `470eaf47…`.
- **Determinismus:** S0/Tick 0, Seed 20261128, Kernhash `528ecc79…`; `commands: []`, keine Wanduhr im Hash. `host/m3_1_commands.txt` enthält nur Aufbau, `hash` und `quit`.
- **Verifier:** neu `scripts/verify_sequence.py` prüft Seed, Hash, Tick/Tag, Command-Allowlist, State-Views, UI-Geometrie/Textbounds/Hitboxen, drei Auflösungen, Pixel-SHA und `--repeat`; der Generator erzeugt zusätzlich `host/m3_1_commands.txt`.
- **Geprüft:** Host-Build und `--demo` Exit 0; `scripts/verify_sequence.py --repeat` PASS; alle drei PNGs exakt 960×540/1280×720/1920×1080; Sichtprüfung ohne Überlappung/Abschneiden. M1/M2/M3-Belege und der Preview-Prüflauf wurden nicht wiederholt; Android/Browser bleiben ohne Build.
- **Grenze:** keine Auswahl, Arbeit, Karte, Kamera, Save oder Bedienung; das ist M3.2 ff.

## M3: UI-Schale mit Status, Auswahl, Arbeit und Ereignissen, 28.11.2026 (Zyklus 39)

- **UI-Schale:** Statusleiste mit Tag/Tick, Bürgern, Vorratslage und Lager; Auswahlbereich mit fünf Personen und Kernwerten (Aktion, Hunger, Erholung, Arbeitsplatz, Zyklen, Rezept); Arbeitsbereich mit allen Stätten aus `content/`; Ereignisbereich mit den jüngsten Kernereignissen. `host/ui.c` und `host/ui_events.c` zeichnen nur Views, `host/view.c` bleibt der 480×270-Renderpfad; `host/session.c` führt Eingabe/Commands, `host/demo.c` schreibt die Belege. Keine Simulationsregel und keine erfundenen Zahlen im Host.
- **Interaktion:** Klick auf P2 wählt über `SIMCORE_CMD_SELECT`; Klick auf eine Stätte setzt `SIMCORE_CMD_ASSIGN_WORK`; `OHNE ARBEIT` hebt sie auf. Ob eine Stätte Arbeit annimmt, entscheidet der Kern; Ablehnungen erscheinen als Kernmeldung. Der Bildschirm-→Virtuell-Pfad und die Letterbox-Behandlung aus M2 bleiben unverändert.
- **Deterministischer Beleg:** P2 auswählen, Arbeitsplatz #4 setzen, 24× `+12` = 288 Ticks/Tag 2. Host und `simcore_cli` mit `host/m3_commands.txt` liefern Start `528ecc797ecb4382dbb4220cbc9e6911df717ac08bd63aca347a5b66e751cb67`, nach Arbeit `aa34c30e762e7a86a71a13f0f30a6147678b253757ab14368190128178402f19` und Ende `e7cf2fa4d3cb3eb45710e8f4d80965af4c0d073b8be97b063abe778685675b3a`. Der Kern meldet danach ein Ereignis (`Zuflucht`, Region 1, Tick 288).
- **Layout:** `run.json` prüft die Mausabbildung für 960×540 (2×, kein Offset), 1280×720 (2×, 160/90) und 1920×1080 (4×, kein Offset) mit identischem virtuellen Rückweg. Die Fenstergröße wird weiterhin je Frame neu übersetzt.
- **Belege:** `raylib-m3-shell.png`, `raylib-m3-interaction.png`, `raylib-m3-events.png`, `raylib-m3-run.json` und [M3-Beleg](docs/08-validation/raylib-m3-evidence.md). `scripts/verify_m3.py` prüft drei echte CLI-Hashes, Tick/Tag, Auswahl, Arbeitsplatz, Ereignis, Layoutprüfungen und alle drei PNGs.
- **Geprüft:** Host-Build und `--demo` Exit 0; `scripts/verify_m3.py` PASS für drei echte Hash-Vergleiche, Tick 288/Tag 2, P2/#4, ein Kernereignis, drei Layoutprüfungen und alle drei PNGs; Kern **304/0**; `preflight.py --strict` und `preflight.ps1 -Strict` PASS ohne WARN. M1/M2-Belege und Preview-Prüflauf wurden nicht wiederholt; Android/Browser bleiben ohne Build.
- **Grenze:** keine Kamera, keine Karte, kein Touch, kein Save-Roundtrip.

## M2: 480×270-Renderpuffer und erste Bedienung, 28.11.2026 (Zyklus 38)

- **Renderpfad:** `host/sim_host.c` zeichnet in eine 480×270-`RenderTexture2D`; `host/view.c` präsentiert sie mit Nearest-Neighbor und ganzzahliger Skalierung zentriert im Fenster. Bei 1280×720 ist das 2× mit einem 960×540-Viewport und 160/90-Letterbox. Die Fenstergröße wird je Frame neu in Skalierung und Offset übersetzt; Klicks außerhalb des Viewports werden ignoriert.
- **Erste Bedienung:** `+1 Tick`, `+12 Ticks` und die fünf Bürgerzeilen sind klickbar; `LEER`, `RECHTS` und `1`–`5` sind Tastaturäquivalente. Ticks und Auswahl laufen über `simcore_tick` und `SIMCORE_CMD_SELECT`, nicht über Host-Regeln. Die Demo benutzt denselben Bildschirm-→Virtuell-Pfad wie die Maus.
- **Deterministischer Beleg:** Klickfolge `+12` → `P2` → `+12`, also 24 Ticks. Host und `simcore_cli` mit `host/m2_commands.txt` liefern Start `528ecc797ecb4382dbb4220cbc9e6911df717ac08bd63aca347a5b66e751cb67`, nach 12 `7c21bb56f46eb9bda08573ecd137997b1333e26679bcda2b0ecb0c5af1470abe` und nach 24 `007ad46e29e8322d6c5d320a87a8f4ab0919ef1a014b5263ef17d3d35a17b2f7`.
- **Belege:** `docs/09-planning/bilder/raylib-m2-scaled.png`, `raylib-m2-interaction.png` und `raylib-m2-run.json` (Scale 2, Offsets 160/90, Viewport 960×540, P2, drei Hashes, Klickkoordinaten). `scripts/verify_m2.py` prüft die echten CLI-Hashes und beide PNGs.
- **Struktur:** Weltaufbau nach `host/world.c` getrennt; Generator erzeugt zusätzlich `host/m2_commands.txt` und die M2-Schrittweite/-Länge. Kein Kernverhalten geändert, keine erfundenen Simulationszahlen im Host.
- **Geprüft:** Host-Build und `--demo` Exit 0; `scripts/verify_m2.py` PASS für 0/12/24-Hashes, P2, Scale 2 und beide 1280×720-PNGs; Kern **304/0**; Python-Preflight vor der Änderung und PowerShell-Preflight `-Strict` nach der Änderung jeweils PASS ohne WARN. M1-Beleg und Preview-Prüflauf wurden nicht wiederholt; Android/Browser bleiben ohne Build.

## M1: Host-Sequenz über das C-ABI, 28.11.2026 (Zyklus 37)

- **Content-Generator statt Host-Zahlen:** `scripts/gen_host_content.py` liest Rezepte, Entdeckungen, Stätten, Lots, Erträge und die neue `startDistribution` aus `content/` und schreibt `host/generated_content.h` plus `host/m1_commands.txt`. Preview-Seed und Host-Generator teilen die Startverteilung.
- **Host fährt eine echte Sequenz:** `host/sim_host.c` baut 4 Rezepte, 8 Entdeckungen, 9 Stätten und 5 Bürger ausschließlich über `simcore_create`/`simcore_dispatch`/`simcore_tick` auf, weist Bürger 1 dem Baum zu, führt 144 Ticks aus und liest alle Anzeigewerte aus Views; `host/view.c` zeichnet Start und Ende. Keine zweite Simulation, keine fachlichen Regeln im Host.
- **Sichtbarer Start und Endzustand:** `docs/09-planning/bilder/raylib-m1-start.png` und `raylib-m1-end.png` (1280×720) zeigen Tick 0/Tag 0 bzw. Tick 144/Tag 1; `raylib-m1-run.json` hält Tick, Tag, Bürger, Stätten, Beeren, Ast, Status, Hashes und PNG-Pfade fest. Sichtprüfung: keine Überlappung, keine abgeschnittenen Panels; Umlaute werden für die Default-Font transliteriert.
- **Hash-Parität mit echten Ausgaben:** Host und `simcore_cli` mit `host/m1_commands.txt` liefern Start `528ecc797ecb4382dbb4220cbc9e6911df717ac08bd63aca347a5b66e751cb67` und Ende `19fdcd869ce048993a66972898168e8345dadd58cf6a5d41ed1f85e03e2010a6`. Ast 60 → 6.060 milli, Beeren 42.000 → 87.625 milli, `gameOver: 0`.
- **Prüfung:** `scripts/verify_m1.py` prüft CLI-Hashes gegen Host-`run.json`, Tick/Tag, Bürger/Stätten, Ressourcenänderung und beide PNG-Größen. Der Host-Lauf endet mit Exit 0; Kern-Testlauf **304/0**. Der alte Gate-0-Testframe `host/main.c` ist durch `host/sim_host.c` ersetzt.
- **Doku:** neuer [M1-Beleg](docs/08-validation/raylib-m1-evidence.md); README, Roadmap, Testing, Visual Truth, Render-Snapshot, Native Engine, Determinismus und Entscheidungslog nachgezogen. Android/Browser bleiben ohne Build und Abnahme; kein Preview-Lauf in diesem Slice.

## Sandbox-Regel und Raylib-Gate 0, 28.11.2026 (Zyklus 36)

- **Sandbox ist die Wahrheit (D-73):** Die Siedlung endet nur, wenn kein Bewohner mehr lebt. `simcore_get_status` führt weiter `status` (0 spielt, 1 besetzt) und meldet zusätzlich `game_over` nur bei `citizen_count == 0`. Eroberung der Heimat ist Besatzung, kein Spielende; Hunger, einzelne Tote und verlorene Regionen beenden nichts.
- **Anzeige folgt der Regel:** `state_json` gibt `status.gameOver` aus, `preview/snapshot.py` reicht es durch, `preview/lib/pressure-ui.js` zeigt das Overlay nur noch bei null Bewohnern. Die Prüfung „Besatzung ist kein Spielende“ fragt `gameOver is False`; der Kern-Test prüft `game_over == 1` nach dem Tod aller Bewohner.
- **Raylib-Gate 0:** `host/main.c` öffnet 1280×720, zeichnet einen Testframe, linkt `libsimcore.a` direkt und schreibt `artifacts/evidence/M0/window.png` (1280×720) plus `run.json` (Raylib 5.5, OpenGL 2.1, `core: linked`). Bild kopiert nach `docs/09-planning/bilder/gate0-window.png`.
- **Build:** w64devkit 2.11.0 portabel, `EXE`-Suffix im Makefile, Preflight baut Test, CLI, `.so` und `.a` und findet `test_simcore.exe`; `tools/` ist aus Scan und Git. `EVALUATION_HOST_ALTERNATIVES.md` liegt unter `artifacts/`.
- **Raylib-Pin:** 5.5, Commit `c1ab645ca298a2801097931d1079b10ff7eb9df8`, Tarball-SHA `aea98ecf5bc5c5e0b789a76de0083a21a70457050ea4cc2aec7566935f5e258e`; Abruf `scripts/fetch_raylib.py`, Doku `docs/07-engine/third-party.md`.
- **Entscheidungen und Doku:** D-71 Raylib-Desktop-Host, D-73 Sandbox-Ende; D-34/D-49 `ERSETZT`; D-30/31/32 als Duplikate markiert; D-65 bleibt Lücke; D-24 auf 5 Personen und D-29 auf zwei Tage/4.375 milli geeicht; native-engine, platform-architecture, README, INDEX, Roadmap, Testing, Visual Truth und RTS-Konzept nachgezogen.
- **Geprüft:** Kern-Testlauf **304/0**, Host-Fenster und PNG erneut aus dem aktuellen Kern, Preflight **PASS** ohne WARN (zweimal). Der Preview-Prüflauf wurde in diesem Slice nicht neu ausgeführt. Kein Commit, kein Push, kein Deploy.

## Licht aus Nordwesten und Bodenstruktur im Nahzoom, 28.11.2026 (Zyklus 35)

- **Schatten für alles, was steht (neu `preview/lib/light.js`):** Figuren, Bäume, Stauden, Zelt und Feuerstelle werfen eine Silhouette nach Südosten. Der Schatten ist die Zeichnung selbst, schwarz und halbtransparent — kein zweites Asset, keine eigene Palette. Die Silhouette wird einmal je Bild gebaut und in einer `WeakMap` gemerkt; gezeichnet wird nur ein `drawImage`. Ein erster Versuch mit `ctx.filter` je Bild fror die Seite ein (Filterkosten pro Bild und Frame), der Zwischenschritt ist verworfen.
- **Bodenstruktur ab 200 % (neu `preview/lib/ground-detail.js`):** Grashalme, Erdschollen, Kiesel, Wegekrümel und Laub liegen auf dem Feld, gewählt aus Seed und Feldposition. Größen stehen in Bildpunkten, damit das Detail nicht mit dem Zoom zum Balken wächst; unter Räumen wird nichts gezeichnet. Weiter heraus als 200 % bleibt der gebackene Boden unverändert.
- **Verdrahtung:** `preview/lib/terrain.js` gibt Störungen und Stätten ihren Schatten mit (`paint(..., shadow)`), `preview/lib/scene.js` zeichnet Figurenschatten und ruft die Bodenstruktur nach der gebackenen Fläche auf.
- **Doku:** `docs/01-vision/visual-style-contract.md` um die Sichtstufe 450 % und den Abschnitt „Licht und Boden“ erweitert.
- **Belege:** `docs/09-planning/bilder/batch13-1-boden-450.png` (450 %, Halme, Scholle, Schatten) und `batch13-2-schatten-300.png` (300 %, Siedlung mit Zelt- und Figurenschatten), beide 1280 × 800, Seed 20261128.
- **Geprüft:** Build grün, `test_simcore` **304/0**, `POST /api/edge` **66/66**, `scripts/preflight.py` **PASS** ohne WARN. Kein Kernverhalten geändert — nur Darstellung.

## Fünf Zustände der Weltbedrohung sichtbar und belegt, 28.11.2026 (Zyklus 34)

- **Jeder Zustand hat seine eigene Zeichnung:** `neutral` violett mit gepunktetem Ring und Zahl Y, `marschiert` orange mit durchgezogenem Ring, Zahl Y und gestricheltem Weg zur Heimat (Linie jetzt 4 px statt 3 px, damit sie bei 450 % nicht ausdünnt), `angekommen` rot mit dickem Ring und ✖, `abgewehrt` grün mit ✓, `angeschlossen` blau mit dem gezahlten Tribut als Zahl. Vorher teilten sich `angeschlossen` und `abgewehrt` das ✓ — auf der Karte nicht unterscheidbar; jetzt trennen Farbe, Ringstil und Glyphe jeden Zustand.
- **Lage-Zeile nennt Zustand, Zahl und Preis:** `threatLine` beginnt mit `name (zahl) ·` und nennt in jedem der fünf Fälle den Preis bzw. den gezahlten Tribut („… der Anschluss hätte 30 Steine gekostet“, „30 Steine Tribut gezahlt“). `neutral` und die beiden Endzustände hatten vorher keinen Preis im Satz.
- **Abwehr im Spiel erreichbar:** neuer Knopf `Wache halten (N)` / `Wachen abziehen (N)` (`preview/lib/peace-ui.js`) schickt den bestehenden Kern-Befehl `watch`. Ohne ihn war `abgewehrt` nur über die Kommandozeile erreichbar.
- **Anschluss überlebt das Neuladen:** der Kommandofilter in `preview/game.js` kannte `peace`/`anschluss` nicht — nach einem Reload war der Frieden aus dem Befehlsstrom verschwunden und der Zug stand wieder auf der Karte. Der Filter entspricht jetzt der Server-Whitelist; ein Reload behält `angeschlossen` samt Tribut.
- **Neue Randprüfung:** `preview/checks_raid.py` prüft zusätzlich „Volle Wache wehrt den Zug ab (Zustand 3)“ über `watch` + Ankunftstag → `POST /api/edge` **66/66**.
- **Belege in `docs/09-planning/phasen-der-weltbedrohung.md`:** fünf Bilder aus echten Läufen (Seed 20261128, Sicht 450 %, 1280 × 800) mit dem jeweiligen Kernwert — `batch12-1-neutral.png` (0), `batch12-2-marschiert.png` (1), `batch12-3-angeschlossen.png` (4), `batch12-4-angekommen.png` (2), `batch12-5-abgewehrt.png` (3).
- **Geprüft:** Build grün, `test_simcore` **304/0**, `POST /api/edge` **66/66**, `scripts/preflight.py` **PASS** ohne WARN, alles zusätzlich im Frisch-Klon des gemergten Commits.

## Anschluss statt Kampf: Tribut als Kern-Entscheidung, 28.11.2026 (Zyklus 33)

- **Diplomatie als Befehl (neu in `simcore/src/world_threat.c`):** `SIMCORE_CMD_MAKE_PEACE` (Kommandozeile `peace`, Inhalt `ereignis-anschluss`) folgt dem Command-Muster und ist im Kern verdrahtet — kein Sonderfall in der Darstellung. Der Kern prüft den laufenden Zug, das Lager und den Vorrat, bucht den Tribut und setzt den Zustand auf `angeschlossen` (4).
- **Preis statt Schulden:** `Tribut = SIMCORE_TRIBUTE_BASE 30 + 10 × (Welle − 1)` Steine, abgezogen aus dem Lager in Stättenreihenfolge. Reicht der Vorrat nicht, antwortet der Kern mit `SIMCORE_ERR_INSUFFICIENT_RESOURCE` (-6) und ändert nichts. Ohne Zug unterwegs: `SIMCORE_ERR_NO_RAID` (-30); ohne Lager: `SIMCORE_ERR_NO_STORE` (-31).
- **Folge:** der Zug kehrt um und steht am Startrand, an diesem Tag stirbt niemand durch den Überfall (`losses = 0`). Der Frieden gilt **eine Welle** (`peace_wave`): die nächste bricht zum regulären Termin auf, stärker und teurer. Tote und Tribut laufen durch dieselbe persistente Bilanz.
- **Save-Version 12:** der Wehrblock wächst von 12 auf 20 Byte `[RAID][archers][peace_wave][tribute]` und fehlt weiterhin, solange weder Wache noch Anschluss gebucht ist. Version 11 (12 Byte) und Version 10 (ohne Block) werden weiter geladen. Die beiden Goldhashes sind einmalig neu gemessen (`68c9d2af…`, `9ef94097…`), die Regel ist unverändert.
- **Karte und Lage-Zeile:** fünf unterscheidbare Zustände (`neutral`, `marschiert`, `angeschlossen`, `angekommen`, `abgewehrt`) mit eigener Farbe; der Token zeichnet jetzt einen gefüllten Kreis mit der Zahl Y (bzw. ✓) und bleibt in Bildpunkten konstant groß. Die oberste Zoomstufe ist von 300 % auf **450 %** gewachsen, damit Bauflächen sichtbar bleiben — der Token bleibt auch dort 60 px breit und lesbar. Der Lage-Satz nennt im Marsch den Preis, nach dem Anschluss den gezahlten Tribut und dass der Frieden eine Welle gilt.
- **Bedienung:** Knopf „Anschluss kaufen (30 Steine)“ im Kartenfuß, gesperrt wenn das Lager nicht reicht; er schickt `peace` in denselben Befehlsstrom wie jeder andere Befehl.
- **Prüfungen:** `cpp-core/tests/test_raid.c` um 7 Fälle erweitert (kein Zug, Tribut und Umdrehen, kein Toter am Ankunftstag, Speichern/Laden mit Anschluss, nächste Welle, Ablehnung ohne Vorrat, kein Verkauf nach der Ankunft) → **304/0**. `preview/checks_raid.py` um 5 Fälle erweitert (Tribut, keine Toten, Ablehnung -6, nächste Welle, kein Anschluss ohne Zug) → `POST /api/edge` **65/65**.
- **Dokumente:** neu `docs/09-planning/phasen-der-weltbedrohung.md` (Phasenstand samt Belegen), `docs/02-gameplay/security-and-conflict.md` (Abschnitt „Anschluss statt Kampf: Tribut mit Preis“), `docs/03-world/world-model.md` (Friedensblock).
- **Geprüft:** Build grün, `test_simcore` **304/0**, `POST /api/edge` **65/65**, `scripts/preflight.py` **PASS** ohne WARN. Belege in `docs/09-planning/bilder/`: `batch11-1-vorher.png` (300 %, Zug unterwegs: oranger Ring mit „4“, gestrichelter Weg, Lage-Satz mit Preis, Knopf), `batch11-2-nachher.png` (300 %, angeschlossen: blauer Ring mit ✓, kein Weg, Lage-Satz mit 30 Steine Tribut, Knopf weg), `batch11-3-nah.png` (450 %, Token unverändert 60 px), alle 1280 × 800.

## Der erste externe Akteur: Überfall, Wachen und Tod als Kern-Event, 28.11.2026 (Zyklus 32)

- **Bürger-Tod als Kern-Event:** `world_kill_citizens` (`world_migration.c`) nimmt Personen ohne Umweg über den Hunger aus der Siedlung, zählt sie in `deaths` und lässt sie im Save. Der Tod bleibt damit stehen — auch nach dem Laden, auch nach weiteren Tagen. Hunger und Überfall buchen in dieselbe Bilanz; es gibt keinen zweiten Zähler.
- **Der Zug als Kern-Datenpunkt (neu `simcore/src/world_threat.c`):** `simcore_get_threat` liefert Position, Zustand (`neutral`, `marschiert`, `angekommen`, `abgewehrt`), Start, Ziel, Abstand, Ankunftstag, Stärke Y, Wachen und erwartete Verluste. Start ist die fernste fremde Macht, der Weg läuft erst Spalten, dann Zeilen — alles aus Karte, Seed und Tag abgeleitet, nichts zusätzlich gespeichert. Ab Tag 3 (`SIMCORE_RAID_FIRST_DAY`) und nur mit gehaltenem Land (`claims > 0`) zieht der Zug los; ohne Anspruch steht der Token sichtbar am Rand.
- **Ankunft tötet Y Bürger:** `Y = 4 + (Welle − 1)`, Kappe 9, Wellen alle 10 Tage (`SIMCORE_RAID_PERIOD_DAYS`). Die Auflösung läuft genau am Ankunftstag in `world_step_day`; ein zweiter Aufruf am selben Tag ändert nichts, weil der Tag dann vorbei ist.
- **Reaktion: Wachen.** Neuer Befehl `SIMCORE_CMD_SET_WATCH` (`watch <n>` in der Kommandozeile): der Kern bindet n Bürger als Wache und **löst sie von ihrer Arbeit** — wer Wache hält, arbeitet nicht. Jede Wache hält einen Angreifer ab, `Verluste = max(0, Y − Wachen)`. Mehr Wachen als Bürger weist der Kern ab (`SIMCORE_ERR_CITIZEN_LIMIT`, -25).
- **Save-Version 11:** die Zahl der Wachen steht im optionalen Wehrblock (12 Byte mit Kennung `RAID`, hinter der Bevölkerungsbilanz, vor der Prüfsumme). Der Block fehlt, solange niemand Wache hält — Welten ohne Wache bleiben Byte für Byte gleich. Die Blockerkennung ist nach `simcore/src/world_blocks.c` gewandert (`world_parse_blocks`), weil `world_load.c` sonst über die Hotzone lief. Achtung: Version 11 im Kopf ändert die Hashes aller Stände; die beiden Goldhashes der gesättigten Welt sind einmalig neu gemessen (`4e4dd4a7…`, `0e28e9f0…`) — die Regel ist unverändert.
- **Host und Seite:** `state_json` liefert `threat`; `preview/snapshot.py` reicht es durch; `preview/lib/world-map.js` zeichnet Token, Zustandsring, gestrichelten Weg zur Heimat und die Zahl Y; `preview/lib/pressure-ui.js` (`threatLine`) und `#weltWehr` im Kartenpanel sagen in einem Satz, was der Zug bedeutet. Der Server erlaubt `watch` im Befehlsstrom.
- **Prüfungen:** neue Suite `cpp-core/tests/test_raid.c` (14 Fälle: kein Zug ohne Land, Start an Tag 3, ein Tag ist ein Schritt, Ankunft tötet Y, Tod bleibt, Speichern/Laden mit Toten und Wachen, volle und halbe Wache, Wachen lösen Arbeit, Ablehnung über der Bürgerzahl, gleicher Lauf gleicher Hash). Neue Randprüfungen in `preview/checks_raid.py` (5 Fälle), eingehängt in `checks.py`.
- **Dokumente nachgezogen:** `docs/02-gameplay/security-and-conflict.md` (Abschnitt „Der erste Zug: Überfall und Wache“), `docs/03-world/world-model.md` (Zug als Lesart, Wehrblock).
- **Geprüft:** Build grün, `test_simcore` **297/0**, `POST /api/edge` **60/60**, `scripts/preflight.py` **PASS** ohne WARN und ohne BLOCK. Belege in `docs/09-planning/bilder/`: `batch10-1-ueberfall.png` (Weltkarte bei 80 % mit marschierendem Token, gestricheltem Weg und Lage-Zeile „Überfall unterwegs … Ankunft an Tag 6“), `batch10-2-token-neutral.png` (Token am Rand, bevor der Zug losgeht), beide 1280 × 800.

## Geländevarianten und Dächer je Raumart, 28.11.2026 (Zyklus 31)

- **Gelände ohne Wiederholungsmuster:** sechs neue Geländekacheln (`scripts/gelaende_tiles.py`: `grass-b` Klee, `grass-c` heller Hof, `grass-tuft-b` Horste, `grass-dry-b` lange Halme, `forest-floor-b` Laub, `sand-b` Rippeln) und sechs Wasserzeichen (`water-shallow-b..d`, `water-deep-b..d` mit gestreuten Wellen). Beim Backen wählt `preview/lib/terrain.js` je Feld deterministisch aus `hash(col, row, seed + 903)` eine Variante — dieselbe Welt zeigt beim Neuladen dasselbe Bild, und große Flächen bekommen kein Muster. Wasser kommt in der Region nur noch aus den gestreuten Varianten: die Grundkachel führt ihre Wellen in langen Diagonalen, die sich über Seen als Linienraster fortsetzen.
- **Weiche Flecken statt Raster:** die 2 × 2- und 6 × 6-Rechtecke der Streuschicht sind durch Ellipsen mit weichem Rand ersetzt (zwei Größen, Lage, Größe und Drehung aus dem Seed, Wasser ausgenommen). Die Rechtecke hatten auf 20 % und 45 % ein Karomuster ergeben — genau die Wiederholung, die weg sollte.
- **Dächer je Raumart:** elf neue Dachkacheln in `scripts/dach_tiles.py` — drei Materialsätze mit Fläche, First und Traufe (Stroh für die Wohnung, Ziegel für die Werkstatt, Schindel für das Lager) sowie Schornstein und Ladeluke. `preview/lib/rooms.js` zeichnet je Raumart eine eigene Form: Satteldach mit First für Wohnung und Werkstatt, Pultdach mit hoher Nordkante für das Lager. Der First läuft über die lange Seite, die Kachel wird dafür gedreht. Nordkante und Giebelseiten sind gezeichnete Kanten, damit das Dach einen geschlossenen Umriss hat; stoßen zwei Dächer aneinander, teilen sie die Kante, und der Schatten liegt nur an freien Südkanten. Die Neigung liegt als Verlauf über der Fläche (Nord hell, Süd dunkel; Pultdach von der hohen Kante). Unter 75 % deckt das Dach, ab 75 % tritt der Innenraum hervor — die Schwelle und die getrennt gebackene Dachschicht bleiben wie in Zyklus 30.
- **Regression gefunden und behoben:** die Aufräumregel des Gelände-Builders löschte mit den Varianten auch die Grundkacheln `grass-tuft` und `grass-dry`; die Felder wurden transparent und erschienen im Spiel als graue Blöcke. Das Aufräumen greift jetzt nur noch bei Kennungen mit Variantensuffix (`-b`, `-c`, `-d`), die Grundkacheln sind wieder im Katalog. Gefunden beim Prüfen der Bilder, nicht durch einen Test.
- **Weltkarte unverändert persistent:** Seed und Befehlsstrom, Ausbreitungslinien und Vorgeschichte bleiben; im Belegbild ist die beanspruchte Region 11 über die gestrichelte Linie mit der Heimat verbunden.
- **Dokumente nachgezogen:** `docs/01-vision/visual-style-contract.md` (Variantenregel je Geländeart, Dachregeln mit Material- und Formtabelle, Schwellen und Kanten), `docs/01-vision/referenz-songs-of-syx.md` (neue Quellen zu Dachmaterialien, zwei Schichten und Kachelwiederholung; Abschnitt „Dächer, Materialien und Geländevarianten"), `docs/01-vision/game-vision.md` (28 Gebäudekacheln, Varianten je Fläche). `docs/02-gameplay/building-and-rooms.md` bleibt unverändert, weil sich Raumgrößen und Kosten nicht geändert haben.
- **Geprüft:** Build grün, `test_simcore` **282/0**, `POST /api/edge` **55/55**, `scripts/preflight.py` **PASS** ohne WARN und ohne BLOCK. Belege in `docs/09-planning/bilder/`: `batch9-1-region.png` (20 %, ganze Region), `batch9-2-daecher.png` (45 %, Siedlung mit Dächern), `batch9-3-innen.png` (100 %, Innenräume), `batch9-4-weltkarte.png` (Weltkarte mit Ausbreitungslinie), `batch9-5-daecher-nah.png` (60 %, Dächer mit First, Schornstein und Ladeluke), alle 1280 × 800.

## Größere Baufläche, weite Sicht und Dächer, 28.11.2026 (Zyklus 30)

- **Region 128 × 80 statt 96 × 60** (`SIMCORE_REGION_FIELD_COLS/ROWS`): die Baufläche wächst um rund 78 %, damit sich Siedlungen kreativ und strategisch entwickeln können. Die Seite zieht mit (`preview/lib/terrain.js`), der Kern meldet die Grenzen neu im Zustand (`region.cols/rows`); die Randprüfung baut am gemeldeten Rand statt an einer zweiten Zahl. `test_build.c` prüft den Rand ebenfalls über die Konstante. Der Zustand selbst ändert sich nicht: kein Save-Feld, keine neue Version.
- **Neun Sichtstufen von 20 % bis 300 %** (`preview/lib/view.js`): 20 % zeigt die ganze Region samt Rand (4800 × 2700 Weltpunkte), 30/45 % Regionsteile, 60/80 % Siedlung und Umland. Ab 45 % bleibt die Kamera stehen, wo der Spieler sie hinschiebt — Bauflächen planen braucht Ruhe, keine Kamera, die Figuren folgt.
- **Dächer als Baukörper** (`scripts/gebaeude_tiles.py`, `preview/lib/rooms.js`, `preview/lib/terrain.js`): drei neue gezeichnete Kacheln — `raum-dach` (Schindeln), `raum-dach-first` (helle Kammlinie), `raum-dach-traufe` (dunkle Kante mit Strohspitzen). Unter 75 % deckt das Dach den Grundriss von Wohnung, Werkstatt und Lager, mit Schatten nach Süden und Osten; ab 75 % verschwindet es und der Innenraum mit Bett, Amboss und Kisten tritt hervor. Die Dachschicht wird getrennt und nur über die Siedlung gebacken, nicht als zweites Vollbild.
- **Weltkarte zeigt Ausbreitung** (`preview/lib/world-map.js`): jede beanspruchte Region hängt als gestrichelte Linie an der Heimat. Besitz, Weg und Vorgeschichte stehen damit in einem Bild; die Karte bleibt aus Seed und Befehlsstrom reproduzierbar.
- **Dokumente nachgezogen:** `docs/01-vision/visual-style-contract.md` (Größe, neun Sichtstufen, Dachregeln), `docs/02-gameplay/building-and-rooms.md` (128 × 80, Grenzen aus dem Kern), `docs/01-vision/game-vision.md` (Stand der Mission), `docs/01-vision/referenz-songs-of-syx.md` (Dächer und weite Sicht als übernommene Vorbilder).
- **Geprüft:** Build grün, `test_simcore` **282/0**, `POST /api/edge` **55/55**, `scripts/preflight.py` **PASS** ohne WARN und ohne BLOCK. Belege in `docs/09-planning/bilder/`: `batch7-1-region.png` (ganze Region bei 20 %), `batch7-2-daecher.png` (Dächer bei 45 %), `batch7-3-innen.png` (Innenraum bei 100 %), `batch7-4-weltkarte.png` (Weltkarte mit Ausbreitungslinie), alle 1280 × 800.

## Geteilte Rezeptdaten und Fähigkeit in pool/25-Ordnung, 28.11.2026 (Zyklus 29)

- **Rezeptbestand echt geteilt:** `content/recipes.json` ist jetzt ein Index (`parts`), der Bestand steht in sechs thematischen Dateien — `content/recipes/foraging.json` (Sammeln), `farming.json` (Ackerbau), `extraction.json` (Abbau), `smithing.json` (Schmieden), `mechanics.json` (Mechanik), `crafting-and-building.json` (Handwerk und Bau). Keine Datei liegt über 200 nichtleeren Zeilen, nicht weil Zeilen umformatiert wurden, sondern weil jede Datei eine Rezeptgruppe trägt. `preview/recipes.py` (`load_items`) und `scripts/preflight_contracts.py` (`load_recipe_items`) führen die Teile in Indexreihenfolge zusammen; der Vertrag prüft zusätzlich, dass kein genannter Teil fehlt und keine Rezeptkennung doppelt vorkommt. Die Regeln in `scripts/preflight.py` sind unverändert (500/350 Zeilen, keine Ausnahmen, kein übersprungener Check). Inhaltlich geprüft: die zusammengeführte Liste hat dieselben 30 Rezepte mit identischen Feldern wie `b2f4214`, Unterschied nur die Schacht-Ergänzung aus Zyklus 28. Die Kennungen folgen der zusammengeführten Reihenfolge (`chop_log` bleibt 10, `timbered_shaft` 18 → 14).
- **Fähigkeit korrigiert:** Der Code rechnete `skill + min(25, pool/2000)`. Die Planung trägt den Pool in der Größenordnung pool/25, das Können additiv — jetzt steht das so im Kern: `world_domain_ability = skill + pool / 25` (ohne Kappe), `content/practice.json` → `ability` nennt Divisor 25 und Formel. Der Rezept-Ertrag bleibt `Ertrag × (100 + Fähigkeit) / 100` und folgt damit automatisch der korrigierten Fähigkeit; `state_json`, `simcore_get_recipe` und die Lage-Zeile der Seite zeigen denselben Wert.
- **Dokumente nachgezogen:** `docs/05-simulation/skills-knowledge-innovation.md`, `docs/02-gameplay/knowledge-and-innovation.md`, `docs/02-gameplay/start-slice.md`, `docs/01-vision/vision-gap-analysis.md` und `docs/09-planning/implementation-roadmap.md` nennen `Können + Pool/25` statt der alten Kappung; die Roadmap führt den Stand auf Zyklus 29.
- **Verhaltenserhaltend:** `cpp-core/tests/test_skill.c` erwartet den Poolbeitrag als `pool / 25`; die übrigen Erwartungen bleiben. `test_simcore` **282/0**, `/api/edge` **55/55**; die beiden Goldhashes der gesättigten Welt bleiben unverändert (die gesättigte Welt meldet keine Rezepte an, der Ertragspfad wird dort nicht berührt). `scripts/preflight.py` **PASS** ohne WARN und ohne BLOCK.
- **Beleg neu:** `docs/09-planning/bilder/batch6-1-freischaltung.png` (1280 × 800) zeigt die Lage-Zeile mit der Fähigkeit nach der neuen Formel.

## Können, CRAFTABLE-Gate und Preflight ohne Warnung, 28.11.2026 (Zyklus 28)

- **Können je Domäne** (`simcore/src/world_skill.c`, neu): `skill[10]` als ganze Zahl 0–100, `skill_work[10]` als Zähler zum nächsten Punkt. Ein Punkt je 24 abgeschlossener Arbeitszyklen in der Domäne der Tätigkeit; ohne Arbeitsplatz wächst nichts. Damit ist „Wissen ist nicht Fähigkeit" geschlossen: `pool + skill/25` steht jetzt wirklich im Kern (`world_practice_tick`), und die effektive Fähigkeit `skill + min(25, pool/2000)` (`world_domain_ability`) trägt jeden abgeschlossenen Zyklus eines **erkannten** Rezepts: `Ertrag × (100 + Fähigkeit) / 100`. Rezepte ohne Erkenntnis bleiben genau bei ihrer Menge — bestehende Erträge ändern sich dadurch nicht.
- **CRAFTABLE-Gate:** `simcore_recipe_t.requires_discovery`, neuer Fehler `SIMCORE_ERR_RECIPE_LOCKED = -29`. `simcore_assign_recipe` prüft die Sperre vor Ort, Werkzeug und Material; `world_run_recipe` prüft sie erneut, damit ein einmal zugewiesenes Rezept nach einem fremden Save nicht doch liefert. Neu `simcore_get_recipe` mit `unlocked`, `requires`, `skill`, `ability` sowie `simcore_get_recipe_count`/`_id`; `content/recipes.json` trägt die Kandidatenkennung (`discovery`), der Host meldet sie als Zahl an.
- **Demo-Rezept:** `timbered_shaft` hat jetzt ein Ergebnis (`iron_ore`, Werkzeug `stone_pick`) und ist damit ein echtes Arbeitsrezept am Erzfund — vor der Erkenntnis gesperrt, danach frei. Die acht Kandidaten bleiben sonst unverändert.
- **Save-Version 10:** Wissensblock 96 → 126 Byte (zusätzlich `skill[10]` und `skill_work[10]`), `SAVE_KNOWLEDGE_SIZE_V9` bleibt für Version 9. Version 9 lädt weiter und beginnt mit Können 0. Die beiden Goldhashes der gesättigten Welt sind einmalig neu gemessen und im Testkommentar begründet: das Format ändert sich **und** das erarbeitete Können hebt in der arbeitenden Welt die Einheiten je Arbeitstakt. Save-Größe im Test jetzt 1422 Byte, „SCOR v10".
- **Host:** `state_json` gibt `knowledge.skill` und je Rezept `{id, domain, skill, ability, unlocked, requires}` aus; `simcore_cli` kennt `recipe … <Domäne> <Erkenntnis>`; `preview/seed.py` meldet die Voraussetzung mit an, `preview/recipes.py` und `server_config.py` reichen `requires`/`requiresDisplay` durch, `preview/snapshot.py` (neu aus `server.py` gelöst) gibt beides weiter, `preview/server.py` liefert die Domänennamen in Kennungsreihenfolge.
- **Seite:** `preview/lib/work-ui.js` zeigt gesperrte Rezepte als „… · gesperrt", begründet sie im Titel mit der fehlenden Erkenntnis und nennt bei freien Rezepten die Fähigkeit; `-29` wird als „Erst die Erkenntnis … schaltet … frei" gemeldet. `preview/lib/knowledge-ui.js` führt die Lage-Zeile „Herstellung frei: Schacht verzimmern — Erkenntnis Verzimmerter Schacht (Können Abbau 6, Fähigkeit 14)" und hängt das Können an die Fortschrittszeile.
- **Umbau für den Preflight (verhaltenserhaltend):** `simcore.h` in `simcore_types.h`/`simcore_views.h`/`simcore.h` geteilt, `world_commands.c` → `world_lots.c`, `world_persistence.c` → `world_load.c`, `preview/checks.py` → `checks_work.py`, `preview/server.py` → `snapshot.py`. Kein Grenzwert angehoben, keine Zeile weggelassen; bei diesem Schritt blieben Testzahlen und Goldhashes nachweislich gleich (272/0, 52/52, `978bce60…`/`56ff34c4…`). `scripts/preflight.py` endet damit **PASS** ohne WARN und ohne BLOCK.
- **Neue Prüfungen, keine abgeschwächt:** `cpp-core/tests/test_skill.c` mit 10 Checks (Können null ohne Arbeit, wächst durch Arbeit, Fähigkeit = Können + Poolbeitrag, Sperre `-29`, Auskunft über Sperre und Voraussetzung, Freischaltung nach der Erkenntnis, unverändertes Rezept ohne Voraussetzung, besserer Ertrag mit Erkenntnis, Können überlebt Save/Load mit gleichem Hash). `/api/edge` prüft zusätzlich „Können wächst nur aus Arbeit", „Ohne Erkenntnis ist das Rezept gesperrt" und „Die Erkenntnis schaltet die Herstellung frei" (55/55).
- Geprüft: `test_simcore` **282/0**, `/api/edge` **55/55**, `scripts/preflight.py` **PASS**, Build grün. Beleg: `docs/09-planning/bilder/batch6-1-freischaltung.png` (Lage-Zeile mit Freischaltung, 1280 × 800).

## Wissenspool, Tageswurf, Erkenntnis, 28.11.2026 (Zyklus 27)

- **Wissen entsteht aus Arbeit** (`simcore/src/world_knowledge.c`, neu): `practice[10]` je Domäne, `discoveries[8]` mit Erkennungsbit, kein persönlicher Punkt und kein Forschungsbaum. Jeder Arbeitstakt an einem Ort schreibt zwei Einheiten in die Domäne des Rezepts; ohne Rezept gilt Handsammlung, ohne Arbeitsplatz nichts. Das Rezept trägt dafür neu `domain` (`simcore_recipe_t.domain`, gemeldet aus `content/recipes.json` → `practiceDomain`).
- **Tageswurf** (`world_step_knowledge` vor der Eroberung): einmal je Kandidat, `min(350, pool * 1000 / (pool + halfSaturation))` in Tausendsteln gegen einen **eigenen** Strom aus Seed, Tag und Kennung (`roll_milli`). Der Weltzähler bleibt unangetastet, Karawanen und Vorgeschichte verschieben sich nicht. Material (`input`/`input_amount`) wird im Erfolgsfall aus dem Lager abgezogen; fehlt es, bleibt der Kandidat und der Tag ist vertan. `requires` blockiert Folgeschritte, der Pool wird nie verbraucht.
- **Save-Version 9:** 96 Byte Wissensblock im Basisblock (10 Pools × 8, 8 Erkennungsbytes, `discovery_events`, `last_discovery`) zwischen Regionsbesitz und optionalen Blöcken. Die beiden Goldhashes der gesättigten Welt sind dadurch einmalig neu gemessen und im Testkommentar begründet; die Prüfung „variable save size" steht jetzt auf 1392 Byte und „SCOR v9".
- **Host:** `simcore_cli` kennt `discovery <Id> <Domäne> <Schwelle> <Halbwert> <Bedarf> <Material> <Menge>` und `knowledge`; `state_json` gibt `knowledge` (Pools, bekannt, Ereignisse, zuletzt) im Zustand und als eigene Abfrage aus; `preview/seed.py` meldet die acht Kandidaten aus `content/discoveries.json` mit Domäne und Material an, `preview/recipes.py` reicht die Domäne durch, `preview/server.py` liefert `knowledge`, `discoveries` und die Domänennamen.
- **Seite:** neu `preview/lib/knowledge-ui.js` mit der Lage-Zeile „Wissen Abbau: 3,6 von 8,0 bis Verzimmter Schacht" und „Neue Erkenntnis: Verzimmter Schacht — Abbau hat sie hervorgebracht"; `preview/lib/inspector.js` hängt sie hinter den Druck. Dabei einen Host-Fehler behoben: der Befehlsfilter beim Laden kannte `craft`, `work` und `select` nicht und warf zugewiesene Arbeit nach einem Neuladen weg.
- **Neue Prüfungen, keine abgeschwächt:** `cpp-core/tests/test_knowledge.c` mit 16 Checks (leerer Pool, kein Wissen ohne Arbeit, Domäne der Tätigkeit, Schwelle, Erkenntnis erst am Tageswechsel, Determinismus, Pool bleibt, Materialkosten, „Wissen ist kein Können", fehlendes Material, offene Voraussetzung, doppelte Kennung/falsche Domäne, Save/Load mit gleichem Hash). `/api/edge` prüft zusätzlich „Ohne Arbeit bleibt der Wissenspool leer", „Arbeit mehrt den Pool ihrer Domäne" und „Der Pool wird zur Erkenntnis, nicht verbraucht".
- Geprüft: `test_simcore` **272/0**, `/api/edge` **52/52**, `scripts/preflight.py` ohne Blockade. Belege in `docs/09-planning/bilder/`: `batch5-1-wissen.png` (Erkenntnis in der Lage), `batch5-2-pool.png` (Fortschritt vor dem Wurf), beide 1280 × 800.

## Vision als Kanon und Abgleich je Aussage, 28.11.2026 (Zyklus 26)

- **Spielvision vollständig im Kanon.** `docs/01-vision/game-vision.md` trägt jetzt den ganzen Visionstext (Welt, Arbeit, Wissen, Wirtschaft, Vertrauen, Spieler/NPCs, Skalierung, Plattform) statt einer Kurzfassung; die bisherigen Leitsätze und der Stand der Mission bleiben erhalten und sind auf Zyklus 25 fortgeschrieben.
- **Neuer Abgleich `docs/01-vision/vision-gap-analysis.md`:** jede Aussage der Vision mit Stand (umgesetzt/teilweise/offen), Beleg (Datei, Test, Vertrag) und nächstem Schritt. Kein Punkt wird geschönt: Wissenspool, Vertrauen, Gesetze, Kohorten, NPC-Eigenentscheidung und Android-Build stehen ausdrücklich als offen, „teilweise" nennt die fehlende Hälfte.
- **Drei nächste Scheiben benannt:** Wissenspool/Erkenntnis (Phase 4), Vertrauen als Kante (Phase 5), Kohortenpfad (Phase 2) — mit Abhängigkeit und Umfang, ohne die Roadmap umzustellen.
- **Verweise:** `docs/INDEX.md` führt die neue Datei, `implementation-roadmap.md` verweist auf den Abgleich, `game-vision.md` auf beide.
- Geprüft: `scripts/preflight.py` ohne Blockade (Kanon, JSON, Markdown-Links), keine Codeänderung, daher keine neuen Testläufe; die genannten Prüfzahlen sind die von Zyklus 25 (`test_simcore` 257/0, `/api/edge` 49/49).

## Expansionsdruck, Stagnationsdruck, Eroberung als einziges Ende, 28.11.2026 (Zyklus 25)

- **Zwei Drücke als reine Lesart** (`simcore/src/world_pressure.c`, neu; `simcore_get_pressure`): `expansion` aus Reichweite (Garnison aller angrenzenden Mächte gegen `citizens + 2 × claims`, Stufen bei 200 % und 300 %) und `stagnation` aus Zurückbleiben (`idle_days = day − 2 × claims`, Stufen bei 3, 6, 9 Tagen), dazu `claims`, `open`, `threat`, `defense`, `supply`. Kein Feld im Save, kein zweiter Block: alles aus Regionen, Bürgern, Tag und Lager gelesen.
- **Zurückbleiben hat einen Preis:** `world_region_garrison` wächst für Mächte um `min(8, day / 6)`; Ansprüche prüfen und bezahlen die effektive Garnison (`world_region_garrison` öffentlich, `region_claim_stone_cost`), ab zu starker Garnison `-13`. Wer stehen bleibt, findet teurere und schließlich unerreichbare Nachbarn.
- **Expansion kostet Versorgung:** Am Tageswechsel erhöht jede eigene Region die Tagesration um `supply_milli = claims × Ration` (`world_day.c`), bevor die Ration aus dem Lager gedeckt wird.
- **Eroberung ist das einzige Spielende** (`world_home_attacker`, `simcore_get_status`): Bei `threat ≥ 3 × defense`, mindestens einer eigenen Region, mindestens einem Bewohner und eigener Heimat geht die Heimatregion an die stärkste angrenzende Macht. Der Status `0`/`1` wird aus dem Besitz gelesen, nicht gespeichert; eine leere Siedlung ist niemandem zu nehmen, Tod bleibt damit ein Zustand.
- **Save/Load-Fehler behoben:** `world_persistence` stellte bisher nur eigene Regionen wieder her und ließ eroberte Heimat auf die Seed-Vorgeschichte zurückfallen. Jetzt ist der gespeicherte Besitz die Wahrheit — eine verlorene Heimat bleibt verloren (Test „Eroberung überlebt das Laden").
- **Host und Seite:** `state_json` gibt `pressure` und `status` aus, `simcore_cli` kennt `pressure`. `preview/server.py` leitet `status` (playing/conquered) und `conquest.by` aus dem Kern ab, statt „playing" festzusetzen; neu `preview/lib/pressure-ui.js` (Lage-Zeile für beide Drücke, Overlay „Die Siedlung ist erobert."), `preview/lib/inspector.js` zeigt die Druckzeile, `preview/game.js` ruft nur noch `renderOverlay(state)`.
- **Neue Prüfungen, keine abgeschwächt:** `cpp-core/tests/test_pressure.c` mit 17 Checks (Druck 0 ohne Region, Stufen 1/2/3 der Stagnation, aufrüstende Nachbarn, unmöglicher später Anspruch, Expansion erzeugt Druck und Versorgung, mehr Bürger senken den Druck, kein Angriff ohne Expansion, Vorrat leer und Tod aller Bewohner ohne Ende, Eroberung nur mit Expansion, Heimat wechselt die Macht, Eroberung bleibt, Eroberung überlebt das Laden mit gleichem Hash). `/api/edge` prüft zusätzlich Expansion, Stagnationsstufen, aufrüstende Garnison, Vorrat-leer-ohne-Ende, „ohne Expansion wird niemand erobert" und die Eroberung selbst.
- Geprüft: `test_simcore` **257/0**, `/api/edge` **49/49**, `scripts/preflight.py` ohne Blockade, Klon von `main` mit Build und beiden Prüfläufen. Belege in `docs/09-planning/bilder/` (Desktop-Breite 1280 × 800, `page.setViewportSize`): Expansion „überdehnt", Stagnation „kritisch", Vorrat leer mit fünf Toten ohne Spielende, Eroberung mit Overlay.

## Fünf am Anfang, Zuwanderung, Vorrat als Zustand, 28.11.2026 (Zyklus 24)

- **Startbevölkerung: fünf.** `content/start-state.json` führt 3 Erwachsene, 2 Kinder, 1 Haushalt (Bänder FOOD 1, CRAFT 1, HAUL 1); `content/kernel.json` setzt `modeledCitizens` auf 5 und die Tagesration auf 5 × 875 = 4375. Der Kern bleibt bei 192 Plätzen. Preflight prüft weiter, dass `modeledCitizens` Erwachsene plus Kinder ist.
- **Zuwanderung als Kernregel** (`simcore/src/world_migration.c`, neu): `SIMCORE_CMD_RECRUIT` (17) mit Wunschzahl, `simcore_recruit` nimmt `min(Wunsch, freie Plätze, Vorrat / Ration)` auf, kostet je Person eine Ration aus dem Lager (875), vergibt die nächste Kennung und zählt `arrivals`. Ohne Lager `-8`, ohne Ration `-6`, bei vollem Bestand `-25` (neu: `SIMCORE_ERR_CITIZEN_LIMIT`). `simcore_plan_recruit` ist der Trockenlauf derselben Regel; `simcore_cli` kennt `migrate <n>` und `migration`, `state_json` gibt `migration.possible` und `migration.ration` aus.
- **Vorratslage als Read-View:** `simcore_get_provisions` liefert Stufe 0–4 (ruhig, knapp, Hunger, Schwäche, Sterben), fehlende Tagesration, Hungrige, Schwache, Bürgerzahl, Tote und Ankünfte. Kein zweiter Zustand — alles aus Lager, Hunger und Bilanz.
- **Tod statt Spielende:** Wer am Tageswechsel am Hungeranschlag steht und wessen Siedlung an **zwei** Tagen hintereinander die Tagesration nicht decken konnte (`hunger_events >= 2`), stirbt: `world_bury_dead` zählt und entfernt die Person, die Auswahl fällt auf niemanden zurück. Der erste Tag ohne Ration bleibt eine Warnstufe; Beeren ins Lager wenden den Tod ab.
- **Save und Hash:** Tote und Ankünfte liegen in einem optionalen 8-Byte-Block hinter dem Geschossblock. Welten ohne diese Ereignisse behalten ihren alten Stand und Hash; die Ladeordnung unterscheidet „nur Bilanz" (8 Byte) von „Geschosse" (36 + 40 je Schuss) und „beides" über die Blockgrößen. Tests: Bilanzgröße gegen eine Kontrollwelt ohne Ankunft, Tote überleben das Laden, Hash gleich nach dem Laden.
- **Server und Seite:** `preview/server.py` setzt den Status immer auf `playing`, zählt den Tag offen (kein `/10`, kein `days` mehr) und reicht `provisions` und `migration` aus dem Kern durch; `migrate` steht im Befehlsstrom. Neu `preview/lib/migration-ui.js` mit „Zuwanderung: n aufnehmbar · 0,9 Vorrat je Person" und den Tasten +1/+3, neu `preview/lib/status-bar.js` für das nächste Ziel (Vorrat, dann Zuwanderung, dann Arbeit). `preview/lib/inspector.js` zeigt die Stufenkette und die Toten statt „Der Vorrat war leer."; das Game-over-Overlay entfällt, die Werkzeugleiste heißt „Sandbox".
- **Inhalt der Prüfungen angepasst, nicht abgeschwächt:** Startpersonen 5 statt 48; die Zehn-Tage-Prüfung füttert die Siedlung vorher und prüft weiter die Kennungen; neu vier Prüfungen zu Zuwanderung (Aufnahme und Kosten, Ablehnung ohne Ration), zur Warnstufe „Am Anschlag stirbt niemand mitten im Tag" und zu „Vorrat leer ist kein Spielende". Die gesättigte Welt führt genug Vorrat für die ganze Messstrecke (sonst stirbt sie unter der Todesregel leer), ihre beiden Goldhashes sind einmalig neu gemessen — im Testkommentar begründet.
- Geprüft: `test_simcore` **240/0** (davon 19 neue in `cpp-core/tests/test_migration.c`), `/api/edge` **43/43**, `scripts/preflight.py` ohne Blockade. Bilder aus der laufenden Vorschau in `docs/09-planning/bilder/`: Zuwanderungsleiste am Start, Ankunft von drei Personen, Hungeranschlag ohne Spielende. **Nicht geprüft:** Desktop-Breite — der Cloud-Browser läuft mit rund 408 CSS-Pixel Breite, `.goal` ist dort per CSS ausgeblendet; die Belege zeigen die Leisten und die Lage.


## Bauen in der Welt, der Kern entscheidet, 28.11.2026 (Zyklus 23)

- **Zwei neue Read-Views im Kern** (`simcore/include/simcore.h`, `simcore/src/world_rooms.c`): `simcore_get_room_type` liefert Maße und Preis eines Raumtyps, `simcore_plan_room` macht einen Trockenlauf derselben Regel, die `simcore_build_room` anwendet — beide rufen intern `room_rule()`. Es gibt also keine zweite Wahrheit über Zulässigkeit, Kosten und Belegung: die Prüfung steht einmal im C-Kern, der Trockenlauf verändert keinen Zustand (Test beweist es über den Hash).
- **Host und Brücke:** `simcore_cli` kennt jetzt `rooms`, `plan <Typ> <Spalte> <Zeile>` und `plans <Typ>`; `cpp-core/acceptance/state_json.c` gibt Typ-Maße/Preise und ein Zeichenraster aus (`.` baubar, `o` belegt oder außerhalb, `m` Material fehlt, `s` kein Lager, `?` sonst). Acht neue Prüfungen in `cpp-core/tests/test_build.c`: Maße und Preise je Typ, Trockenlaufpreis gleich Baukosten, kein Zustandswechsel, Belegung, Grenze und unbekannter Typ, Material nach Verbrauch, Bau ohne Lager. Stand **221/0**.
- **`preview/server.py`:** `/api/meta` liest Raum-Span und Kosten aus dem Kern (`core_rooms()`), `content/rooms.json` trägt nur noch Kennung und Anzeigename. Neu `POST /api/plan` mit `{seed, commands, type}` antwortet mit dem Raster des Kerns; das Raster für 96 × 60 Felder braucht rund 20 ms, deshalb eine Abfrage beim Wählen und nach jedem Bau statt eines Prozesses je Mausbewegung.
- **Seite:** Ein gewählter Raum macht die Welt zur Platzierungsfläche. Baubare Felder tragen einen ruhigen hellen Punkt, der Zeiger bekommt einen Rahmen in Größe des Raums, und der Hinweis oben nennt Typ, Preis und — bei einer Ablehnung — den Grund. Ein Klick schickt `build <id> <typ> <spalte> <zeile>` an den Kern; abgelehnte Commands werden aus dem Speicherstrom zurückgenommen und ihr Status als Satz gezeigt („Belegt oder außerhalb der Region — sagt der Kern."). Nach Erfolg lädt die Karte neu, der Inspektor springt auf den neuen Raum, und der Raum steht im Snapshot.
- **Der Bauhinweis hat ein eigenes Element** (`#buildHint`): `preview/game.js` schreibt bei jedem Umlauf in `#hint` (Erntehinweis), vorher wurde der Platzierungshinweis dadurch nach einem Tick gelöscht.
- **Benannte Lücke:** Wasser, Fels und Wald entstehen als Darstellung aus dem Seed (`preview/lib/world-look.js`) und stehen **nicht** im Kern. Die Seite prüft deshalb nur diese Geländezellen selbst (`terrainProblem`) und sagt das im Kommentar; Belegung, Grenzen, Material und Preis kommen aus `simcore_plan_room`. Bis das Gelände im Kern liegt, ist das eine bewusste, benannte Trennung — kein zweiter Regelpfad für das, was der Kern kennt.
- Geprüft: `test_simcore` **221/0**, `/api/edge` **39/39**, `scripts/preflight.py` PASS. Bilder aus der laufenden Vorschau: Platzierungsmodus mit markierten Feldern, angenommener Bau mit Raum im Inspektor, abgelehnter Bau mit sichtbarem Grund — abgelegt in `docs/09-planning/bilder/` (Batch 2 hatte sie zunächst nur in `artifacts/` liegen lassen; das ist per `.gitignore` außerhalb von Git und war damit kein Beleg auf `main`). **Nicht geprüft:** Desktop-Breite — der Cloud-Browser läuft mit rund 408 CSS-Pixel Breite, ein Desktop-Bild entsteht hier nicht.


## Welt zuerst: Kontextinspektor und Lage, 28.11.2026 (Zyklus 22)

- Die Oberfläche hat jetzt drei Zonen statt einer Spalte: Statusleiste oben, Welt in der Mitte, rechts „Lage" und „Auswahl", unten die Werkzeugleiste. Auf schmalen Geräten wird die rechte Spalte zur Schublade mit dem Griff „Lage" und der Zahl offener Punkte (`preview/lib/inspector.js`, `preview/index.html`).
- **Kontextinspektor**: Person antippen zeigt Tätigkeit, Arbeitsplatz, Rezept, Erfahrung, Hunger und Erholung mit Balken. Stätte antippen zeigt Bestand und Arbeiterzahl, die Staude zusätzlich die Ernte („Beeren pflücken" oder „leer bis zum Tageswechsel"). Raum antippen zeigt Art, Größe und Feld. Ohne Auswahl steht dort der Hinweis, was zu tun ist.
- **Lage** ist eine Ereignisliste aus dem Snapshot: Lager unter der Tagesration, hungrige Bürger, Bürger ohne Arbeit, Beeren an der Staude. Jeder Eintrag führt zur Ursache — Stätte in den Inspektor, Arbeitspunkt ins Arbeitspanel. Es gibt keine erfundenen Warnungen: jede Zeile ist aus Kernwerten abgeleitet.
- Die Bauliste gehört jetzt dem Griff „Bauen": sie ist zu, bis er sie öffnet, und auf der Weltkarte immer zu. Vorher stand sie dauerhaft offen, während der Griff „aus" meldete.
- Handlungsnamen stehen einmal in `preview/lib/state.js` und folgen `simcore_citizen_action_t`; vorher lag dieselbe Tabelle doppelt in `selection.js` und im Inspektor. Leere Werte werden benannt („Rezept: keins"), nicht als `0` gezeigt. Der Balken für Hunger und Erholung rechnete in Prozent falsch (0,7 % statt 70 %) — behoben.
- Doku: `docs/09-planning/rts-ui-concept.md` mit Befund, Konzept, Batch-Plan und den offenen Punkten (kein nativer Defold-Build in dieser Umgebung, fehlende Read-Views für Arbeiter je Raum, kein Fenstermanager).
- Geprüft: `test_simcore` **213/0**, `/api/edge` **39/39**, `scripts/preflight.py` PASS, Bild im Browser bei offener Schublade mit gewählter Person.


## Statusleiste, Arbeitspanel und Werkzeugleiste, 28.11.2026 (Zyklus 21)

- Aufbau der Seite neu, nach den Bildern aus dem Vergleichsstand: die Bühne liegt zwischen einer Statusleiste oben und einer Werkzeugleiste unten. Oben stehen Marke und Vorgeschichte (`60 Jahre zuvor · Tag n`), der Tag mit Fortschrittsbogen, Lager, Hunger, das nächste Ziel und die Meldung; unten die Griffe. Die Karte liegt briefkastenförmig in der Mitte (`max-width`/`max-height`), wird also nicht mehr gestreckt, und bleibt `pixelated`.
- Arbeit ist ein Panel über der Bühne (`#workPanel`): Überschrift mit Schließen, Suchfeld „Stätte oder Rezept“, die Stätten als Tasten, darunter die Werkzeug-Rezepte und die Bilanz des Bogens. Die Suche filtert nur die Tasten und fasst den Zustand nicht an.
- Zeit in der Leiste: `Schritt` (ein Tick), `Tag` (bis zur nächsten Tagesgrenze), `Rasch` (drei Ticks je Umlauf, wie bisher), `Eilig` (sechs) und die Pause. Das ändert nur den Takt der Befehle, keine Regel im Kern; der Zustand bleibt derselbe.
- Behoben: nach `Neustart` blieb die Bühne leer. Der Grund war die Zeichenschleife — ein Fehler in einem Bild (Welt kurz `null`, Bake noch da) beendete `requestAnimationFrame` für immer. Jetzt wird das nächste Bild zuerst bestellt, `loop` steigt ohne Welt aus, und `draw` prüft Welt und Bake zusammen.
- Neu `preview/lib/controls.js` für Panel, Klappen, Suche und Tempo; `preview/game.js` bleibt damit unter der Hotzone von 500 Zeilen. `preview/lib/build-ui.js` meldet den Zustand der Bauliste an die `Bauen`-Klappe.
- Geprüft: `test_simcore` **213/0**, `/api/edge` **39/39**, `scripts/preflight.py` PASS; Bild im Browser bei Tag 1 nach `Neustart` und mit offenem Arbeitspanel.


## Pfeile mit eigener Bahn, 28.11.2026 (Zyklus 20)

- Neues System im Kern: ein Abschuss (`SIMCORE_CMD_FIRE`, `fire <Schütze> <Ziel> [Tempo]`) legt ein Geschoss in den Weltzustand — Position, Richtung je Tick, Steiggeschwindigkeit, Flugdauer. Der Tick bewegt es (`world_step_projectiles`, `simcore/src/world_projectile.c`), es kommt an, schlägt auf oder geht daneben und verschwindet danach. Höchstens acht gleichzeitig; das neunte wird mit `SIMCORE_ERR_PROJECTILE_LIMIT` (`-24`) abgewiesen, ohne den Zustand anzufassen.
- Physik ohne Gleitkomma: Festkomma-Kacheln (`simcore_fixed_t`, 1e6 je Kachel), waagerecht gleichmäßig, senkrecht Schwerkraft `40000` je Tick². Der Schütze löst die Ballistik auf die Zielhöhe; mehr als `600000` kann der Bogen nicht heben, dann fliegt der Pfeil zu flach. Daraus folgt die Reichweite von selbst: bei Tempo `300000` trifft ein Schuss bis rund 9,5 Kacheln, darüber schlägt er vorher auf dem Boden auf. Die Wurzel für die Entfernung ist ganzzahlig (`isqrt_u64`).
- Ein Schuss ist ein echter Zustandsübergang: er ändert den Hash, steht im Save und im Zustand. Der Geschossblock hängt optional hinter dem Weltblock, damit Welten ohne Schuss Byte für Byte und im Hash unverändert bleiben — die festen Hashes der gesättigten Welt aus `test_perf` sind derselbe Beweis dafür.
- Neuer Test `cpp-core/tests/test_projectile.c` mit 45 Prüfungen: Anlegen, Flug über mehrere Ticks, Treffer in Reichweite, Aufschlag außer Reichweite, Fehlschlag am Ziel, Verschwinden, Determinismus (zweimal derselbe Schuss ergibt denselben Hash und dieselbe Trefferlage), Save/Load mitten im Flug, Grenze von acht Geschossen, unbekanntes Ziel und Schuss auf sich selbst. Gesamtstand **213/0**.
- Seite: neue Leiste „Bogen“ mit einer Taste je Sammelstätte (`Pfeil → Wald` und so weiter) und einer Bilanz (in der Luft, Treffer, Boden, daneben). Der Renderer zeichnet den Pfeil mit Bogen, Spitze und Feder und glättet die Lage zwischen zwei Zuständen, damit die Bahn fliegt statt zu springen; der Zustand liefert Position und Höhe je Tick.
- Doku: `docs/04-architecture/simulation-kernel.md` mit der Geschossregel, dem Speicherformat und der Determinismus-Zusage.


## Gemessene Ticklast und ein behobener Break Point, 28.11.2026 (Zyklus 19)

- Neues Werkzeug `cpp-core/bench/bench_tick.c` (Ziel `make -C cpp-core bench`): baut die gesättigte Welt (192 Bürger, 32 Stätten, Seed 2026) aus `cpp-core/tests/saturated_world.h`, tickt 20000 Schritte je Runde und misst die Wanduhrzeit außerhalb der Simulation. Jede Runde startet frisch; der Hash wird mitgedruckt.
- Messung zerlegt statt geraten: 32 Stätten gegen ein Lager liegen in beiden Ständen im Rauschen, Arbeit an Stätten kostet wenige Prozent. Der heiße Pfad war der Bedürfniszuwachs je Bürger: eine `while`-Schleife mit rund sieben (Hunger) und drei (Erholung) Durchläufen je Bürger und Tick.
- Behoben: `world_cache_need_steps` (jetzt `simcore/src/world_needs.c`) zerlegt die Rate einmal bei `init` und `load` in Quotient und Rest; der Tick addiert nur noch und vergleicht. Median aus je zwölf Runden gegen den Kern von `ba13ae7`, abwechselnd gemessen: **2496 → 1296 ns/Tick** (−48 %, Faktor 1,93) bei 192 Bürgern und 32 Stätten mit Arbeit, 2656 → 1280 ns/Tick ohne Arbeitsplatz, 2244 → 1272 ns/Tick mit nur einem Lager. Die Felder sind abgeleitet und stehen weder im Save noch im Hash.
- Regressionsschutz `cpp-core/tests/test_perf.c`: Zuwachs gegen die alte Schleife für fünf Raten/Tageslängen, feste Hashes der gesättigten Welt nach 20000 Ticks vor und nach dem Umbau, und ein geladener Stand tickt im gleichen Takt. Gesamtstand 168/0.
- Nicht angefasst: `find_site`/`find_citizen` bleiben linear, weil die Messung dort keinen Beitrag zeigt. Kein neues Gameplay, kein Umbau der Engine-Brücke.
- Doku: `docs/05-simulation/scaling-and-scheduling.md` mit Protokoll, Bedingungen, Vorher/Nachher-Tabelle und der Einschränkung, dass die Messung nicht auf der Referenzmaschine lief.


## Ein Lager je Siedlung, 28.11.2026 (Zyklus 18)

- Das Vorratszelt war bisher implizit „das erste gefundene": Mahlzeit, Arbeitsertrag und Rezept buchten dorthin, ein zweites Lager stand ohne Wirkung daneben. Jetzt sagt der Kern die Regel: `create_site` weist ein zweites `STORE_TENT` mit `SIMCORE_ERR_STORE_EXISTS` (`-23`) ab, ohne den Weltzustand anzufassen und ohne die Kennung zu verbrauchen.
- Der Helfer heißt `settlement_store` statt `food_store` und trägt die Regel im Kommentar; die Rezept- und Bürgerpfade buchen unverändert in dieses eine Lager. Mehrere Lager bleiben der Transportphase vorbehalten.
- Neuer Test `cpp-core/tests/test_store.c` mit zehn Prüfungen: leere Welt ohne Lager, erstes Lager angenommen, zweites abgewiesen, Ablehnung ohne neue Site und ohne Hash-Änderung, Kennung bleibt frei, genau ein Lager über Save/Load, Lager darf später gebaut werden. Gesamtstand 160/0.
- Randprüfungen im Spiel auf 39 erweitert: zweites Lager wird abgewiesen (Status `-23`, Hash unverändert, ein Lager im Zustand), und die abgewiesene Kennung lässt sich danach als Wald anlegen.


## Arbeit mit Werkzeug und Rezept, 28.11.2026 (Zyklus 17)

- Neuer Command `craft <Person> <Rezept>` (`SIMCORE_CMD_ASSIGN_RECIPE`). Eine Person arbeitet an ihrer Sammelstätte nach Rezept: Werkzeug und Material kommen aus dem Lager, das Ergebnis geht ins Lager — statt der Rohstoffladung, nicht zusätzlich. Ohne Werkzeug, mit unbekanntem Rezept oder ohne passende Stätte wird die Zuweisung abgewiesen (`-21`, `-19`, `-20`), Materialmangel meldet `-6`; der Weltzustand bleibt dabei unverändert.
- Rezepte sind Inhalt, nicht Weltzustand: der Host meldet sie aus `content/recipes.json` an (`simcore_define_recipe`, höchstens acht). Der Kern kennt nur Ort, Werkzeug, Material und Ergebnis. Zugewiesen sind `chop_log` (Wald, Steinaxt → Rohholz), `mine_ore` (Erz, Spitzhacke → Eisenerz) und `mine_coal` (Kohle, Spitzhacke → Kohle).
- Fehlt das Werkzeug später, bucht der Zyklus nichts; es gibt keinen Rückfall auf den Rohstoff. Das Rezept steht im Personenrekord, im Hash und im Save — Save-Version 8 (44 Byte je Person). Version 7 und 6 laden weiter mit Rezept 0; der Loader akzeptiert die Version 7 jetzt tatsächlich, das war ein Fehler aus dem letzten Zyklus.
- Die Siedlung startet mit einer Steinaxt im Lager (`content/site-instances.json`), damit die Arbeit mit Werkzeug ohne Vorbedingung spielbar ist, die der Kern noch nicht herstellen kann.
- Neuer Test `cpp-core/tests/test_recipe.c` mit 16 Prüfungen: Anmelden, Werkzeug- und Materialprüfung, unbekanntes Rezept, fehlende Stätte, Ergebnis statt Rohstoffladung, Rohstoffladung ohne Rezept, Werkzeug nach der Zuweisung entfernt, Hash als Simulationszustand, zwei gleiche Läufe, Save/Load, Version 7, Rezeptgrenze. Gesamtstand 150/0.
- Seite: zweite Leiste „Arbeit mit Werkzeug" mit einer Taste je Rezept („Baum fällen", „Erz hauen", „Kohle hauen"), Zähler der zugewiesenen Personen und der Stand im Lager; die Auswahlzeile nennt das Rezept. Randprüfungen im Spiel auf 37 erweitert.
- Doku: Simulationskern (Rezeptregel), Persistenz (Version 8), Determinismus, Command-Katalog (`AssignRecipe`), Roadmap-Stand Phase 3.
- Aufteilung für die Hotzone: die Rezeptregel des Kerns steht in `simcore/src/world_recipes.c`, die Rezeptinhalte des Servers in `preview/recipes.py`; `world_citizens.c` und `preview/server.py` bleiben unter der Warngrenze.


## Eine Person auswählen, ohne die Welt zu verschieben, 28.11.2026 (Zyklus 16)

- Neuer Command `select <Person>` (`SIMCORE_CMD_SELECT`): eine Person für die Anzeige aufklappen, `0` hebt auf, eine unbekannte Person ergibt `-17` und lässt die alte Auswahl stehen. Klick und Tippen laufen durch denselben Command-Pfad.
- Die Auswahl ist Anzeigezustand: nicht im Save, nicht im Hash, kein Einfluss auf Ticks. Nach dem Laden ist niemand ausgewählt. Damit bleibt der Vergleich zweier Läufe unabhängig davon, wer auf der Karte angetippt wurde.
- Zustandsausgabe des Kerns (`state`) führt `selected`; der Server reicht die Kennung durch, die Seite zeigt Person, Arbeitsplatz, Zyklen, Hunger, Erholung und Handlung in einer Zeile und markiert die Figur mit einem Ring am Boden.
- Seite: Klick auf eine Figur wählt, ein zweiter Griff hebt auf; leerer Boden bleibt beim Ernten und Bauen. Der Ernteklick auf die Staude wurde dabei nicht verstellt.
- Neuer Test `cpp-core/tests/test_select.c` mit 10 Prüfungen, darunter: der Hash bleibt beim Wählen gleich, zwei Läufe mit und ohne Klick ergeben denselben Hash, das Laden setzt eine vorher gesetzte Auswahl zurück, Auswahl und Arbeitsplatz stehen nebeneinander. Gesamtstand 134/0.
- Randprüfungen im Spiel auf 32 erweitert: Wählen und Abwählen, unbekannte Person, Hash unverändert.
- Doku: Simulationskern (Auswahl als Anzeigezustand), Determinismus, Command-Katalog (`SelectPerson`), Roadmap-Stand Phase 2.


## Arbeit am Ort: Personen tragen ihren Ertrag ins Lager, 28.11.2026 (Zyklus 15)

- Der Kern kennt Arbeitsplätze: `SIMCORE_CMD_ASSIGN_WORK` (`work <Person> <Stätte>`) bindet eine Person an eine Sammelstätte — Wald, Staude, Stein, Erz, Kohle. Lager, Feuerstelle und Werkstatt nehmen keine Arbeit an (`-18`), unbekannte Person `-17`, unbekannte Stätte `-8`, Stätte `0` hebt auf. Erlaubt mitten im Spiel, nicht nur im Seeding.
- Jeder abgeschlossene Arbeitszyklus trägt eine Ladung von 1000 Milli der Ressource, die die Stätte hergibt, von der Stätte ins Lager. Genau eine Buchung: am Ort weg, im Lager da, nie negativ, nie doppelt. Ohne Arbeitsplatz oder bei leerer Stätte kein Ertrag; Personen ohne Arbeitsplatz bleiben erlaubt.
- Save-Version 7 mit Arbeitsplatz im Personenrekord (40 statt 36 Byte). Version 6 lädt weiter und bringt alle Personen ohne Arbeitsplatz mit; `cpp-core/tests/test_work.c` baut dafür einen echten v6-Stand und lädt ihn.
- Neuer Test `cpp-core/tests/test_work.c` mit 13 Prüfungen: Zuweisung, Aufheben, Ablehnungen, kein Ertrag ohne Arbeitsplatz, exakte Ladung je Zyklus, Erhaltung (nichts entsteht aus dem Nichts), zwei Personen am selben Ort, zwei Läufe mit gleichem Hash, Tagesration unberührt (48 Mahlzeiten à 875 bleiben 42000), Save/Load, v6-Kompatibilität. Gesamtstand 124/0.
- Seite: Arbeitsleiste mit einer Taste je Sammelstätte, „Wald · 1" zeigt die zugewiesenen Personen, die Zeile nennt den Stand im Lager („Wald: 3,1 Ast im Lager") — gelesen aus dem Kernzustand, nicht gerechnet. Zugewiesene Personen laufen zu ihrem Arbeitsplatz.
- Randprüfungen im Spiel auf 29 erweitert: Arbeit annehmen, kein Ertrag ohne Zuweisung, eine Ladung je Zyklus, kein zweiter Bestand, zwei Läufe gleich, Arbeitsplatz über Save/Load, Feuerstelle abgelehnt.
- Doku: Simulationskern (Arbeit am Ort), Persistenz (Version 7 und v6-Leser), Determinismus (Formatversion richtiggestellt), Command-Katalog (`AssignWorkplace`), Roadmap-Stand Phase 2.


## 48 Startpersonen und ein belegter Prüfbestand, 28.11.2026 (Zyklus 14)

- Die Siedlung beginnt mit 48 Personen im Kern, nicht mit acht Platzhaltern: `content/kernel.json` führt `modeledCitizens: 48`, der Spielserver legt Id 1 bis 48 mit fester Verteilung an (Hunger `120 + (Id − 1) · 37 mod 560`, Erholung `900 − (Id − 1) · 29 mod 620`, die letzte Person startet müde mit 250). Keine Zufallszahl, damit Replay und Hash gleich bleiben.
- `SIMCORE_MAX_CITIZENS` steigt von 64 auf 192: Platz für den geforderten Prüfbestand von 150, für die 48 Startpersonen und für Geburten. Die Kapazität bleibt eine Konstante des Kerns.
- Neuer Test `cpp-core/tests/test_population.c` mit zehn Prüfungen: 48 Personen stehen und überleben zehn Tage ohne Identitätsdrift und ein Neuladen, 150 Personen halten dieselben Regeln, die Person über der Kapazität und eine doppelte Kennung werden abgewiesen, 48 Mahlzeiten zu 875 Milli sind genau eine Tagesration von 42000 und werden nicht doppelt gebucht, ohne Vorrat bleibt der Bestand bei null. Gesamtstand 111/0.
- Randprüfungen im Spiel um drei erweitert: Start hat 48 Personen, zehn Spieltage ändern keine Identität, der 150er-Bestand hält dieselben Regeln — 22 von 22 bestanden.
- Preflight prüft jetzt, dass `modeledCitizens` gleich Erwachsene plus Kinder aus `content/start-state.json` ist; die beiden Zahlen können nicht mehr auseinanderlaufen.
- Doku: [Start](docs/02-gameplay/start-slice.md) nennt die Verteilung und die Kapazität, [Simulationskern](docs/04-architecture/simulation-kernel.md) die 192 Plätze, die [Roadmap](docs/09-planning/implementation-roadmap.md) den Stand von Phase 2 (offen: Arbeit am Ort, Auswahl-Command, Kohortenpfad).


## Räume, Bauleiste und gezeichneter Gebäudesatz, 28.11.2026 (Zyklus 13)

- Neuer Bausatz `assets/atlas/gebaeude/raum-*`: 17 gezeichnete 16 × 16-Kacheln — Wandbänder für alle vier Kanten und Ecken, Dielen- und Steinboden, Tür, Bett, Amboss, Kisten, Zaun, Weg mit Saum, Gerüst, Auswahl- und Belegungsmarke. Quelle: `scripts/gebaeude_tiles.py`, gebaut von `scripts/build_bau_atlas.py` (Katalog, Kontaktblatt, keine toten Einträge).
- Der Kern kennt Räume: `SIMCORE_CMD_BUILD_ROOM` (`build <id> <type> <col> <row>`) prüft Grenzen, Belegung, Kennung und Material, bucht Zweige und Bruchstein aus dem Lager und hält den Grundriss. Belegung ist ein Feldgitter, abgeleitet aus den Räumen. Neue Fehlercodes `-14` (Kennung vergeben), `-15` (belegt oder außerhalb), `-16` (Raumgrenze). Save-Version 6 speichert die Räume.
- Region wächst auf 96 × 60 Felder als Bauraster; `content/rooms.json` beschreibt Wohnraum (3 × 3), Acker (4 × 4), Werkstatt (4 × 3), Lager (3 × 3) und Weg (1 × 1) mit Kosten. Startbestand im Lager: 60 Zweige, 80 Bruchstein.
- Bauleiste im Spiel: Bauart wählen, Zeiger rastet auf das Raster, Gerüst als Vorschau, orange Kante für möglich, rot für abgelehnt, Auswahlmarke auf dem Feld; Klick setzt den Raum, Meldung nennt verbautes Material, `Esc` legt die Bauart ab. Ein abgelehnter Befehl wird aus dem Speicherstrom zurückgenommen.
- `preview/lib/rooms.js` setzt Räume aus Kacheln zusammen: Boden je Feld, Wände nur auf den Außenkanten des Komplexes (fugenlos, auch bei aneinanderstoßenden Räumen), Tür in der Südwand, Einrichtung innen, Acker mit Zaun, Weg mit Saum nur nach außen, Hoheitsrand in der Kontrollfarbe um die Siedlung.
- Weltkarte zeigt Siedlungen als Komplex aus denselben Kacheln: die eigene Region den gebauten Grundriss, die Mächte einen aus ihrer Region abgeleiteten Weiler, jeweils mit Schleier und Rahmen in der Kontrollfarbe.
- Sumpf-Kacheln sind in Betrieb: zwei Regionen des Seeds sind Moor (1, 12) und werden mit `karte-sumpf-*` gezeichnet.
- Tests: `cpp-core/tests/test_build.c` mit 14 Prüfungen (Kosten, Belegung, Grenzen, doppelte Kennung, unbekannte Art, Material, Lager, Save/Load); `test_simcore` 101/0; Randprüfungen im Spiel 19/19.
- Belege: `artifacts/bau-komplex-weit.png`, `artifacts/bau-komplex-nah.png`, `artifacts/bau-vorschau.png`, `artifacts/bau-nach-neuladen.png`, `artifacts/weltkarte-siedlungen.png`, `artifacts/weltkarte-fremdmacht.png`, `artifacts/weltkarte-moor.png`, `artifacts/gebaeude-tiles.png`.
- Doku: [building-and-rooms](docs/02-gameplay/building-and-rooms.md) neu, Bildsprache um den Abschnitt „Räume" erweitert, Asset-Pipeline um den Gebäudesatz, Command-Katalog um `BuildRoom`, Stand der Mission nachgezogen.

## Gezeichneter Kartensatz und weiterer Zoom, 28.11.2026 (Zyklus 12)

- Neuer Kartensatz `assets/atlas/welt/`: 26 gezeichnete 16 × 16-Kacheln — Gras, Acker, Wald, Hügel, Berge, Sand, Wasser mit Ufer und Sumpf, je in mehreren Fassungen, dazu sechs durchscheinende Kanten (Ufer, Wasser, Wald, Fels, Sand, Sumpf). Quelle: `scripts/karte_tiles.py`, gebaut von `scripts/build_world_atlas.py`. Die sechs flachen Farbkacheln sind gelöscht.
- `preview/lib/world-terrain.js` legt das Gelände der Karte auf ein durchgehendes Raster, wählt Fassungen blockweise, zeichnet Kanten gedreht über die Nachbarkachel und backt die ganze Welt einmal in eine Fläche. Zoomen skaliert nur noch diese Fläche.
- Kontrollfarben sind jetzt ein Band am Regionsrand und nur dort, wo der Besitzer wechselt; die Textur darunter bleibt sichtbar. Die Karte liegt auf einem Kartenblatt.
- Region wächst von 64 × 40 auf 96 × 60 Felder (3072 × 1920 Weltpunkte), sieben Sichtstufen von 35 % bis 300 %. Die weiteste Stufe zeigt 2743 × 1543 Weltpunkte statt 1920 × 1080 — rund die doppelte Fläche — und die größte Nahsicht ist dreifach statt zweifach.
- Skalierung: unter 100 % weich (kein Flimmern beim Schieben), ab 100 % ohne Filter (Kacheln bleiben Pixel). Kartenbeschriftung wird mit `1 / Sicht` gesetzt und bleibt auf jeder Stufe gleich groß.
- Belege: `artifacts/karte-weit.png`, `artifacts/karte-mittel.png`, `artifacts/karte-nah.png`, `artifacts/region-weit.png`, `artifacts/region-nah.png`, `artifacts/karte-anspruch-vorher.png`, `artifacts/karte-anspruch-nachher.png`, `artifacts/karte-nach-neuladen.png`, `artifacts/karte-tiles.png`.
- Doku: Bildsprache mit Geländetabelle, Kantenregeln und neuer Sichtstaffel; Asset-Pipeline um den Kartensatz ergänzt.

## Vorgespielte Welt und drei Mächte, 28.11.2026 (Zyklus 11)

- Die Startlage wird nicht mehr gewürfelt, sondern wie bei Dwarf Fortress über 60 Jahre simuliert: `simcore/src/world_history.c` setzt drei Völker, lässt Bevölkerung wachsen, Städte gründen, Land nehmen, Krieg führen und Reiche zerfallen.
- Ausgleich nach den Jahren: jede Macht hält 2 bis 6 der zwölf Regionen, keine verschwindet, keine schluckt die Karte. Die Siedlung des Spielers entsteht in freiem Land zwischen mindestens zwei Mächten.
- Neue Verträge im Kern: `SIMCORE_HISTORY_YEARS`, `SIMCORE_HISTORY_SLOTS`, `simcore_history_kind_t`, `SIMCORE_FACTION_MARCH`, `simcore_get_history*`, Siedlungszahl je Region im Lesemodell.
- Gespeichert wird weiter nur der Besitz der Siedlung; Geografie und Vorgeschichte entstehen beim Laden neu aus dem Seed. Save-Format bleibt Version 5.
- Weltkarte: Kontrollfarben für drei Mächte, Siedlungssymbole, Wimpel an den Namen, Legende mit Regionszahlen, Vorgeschichte als Liste neben der Karte. Kein Raster mehr über die ganze Karte, weil jede Region ihr Muster anders ansetzt.
- Gelände der Regionsansicht bricht die Kachelwiederholung: Flecken über zwei Felder, Grassbüschel und Fundstücke aus dem Seed.
- Zwei neue Prüfungen im Preview: „Startlage ist ausgespielt, nicht gewürfelt" und „Drei Mächte halten die Karte im Gleichgewicht" (14 von 14 bestanden).
- `test_simcore`: 87 Prüfungen, keine Fehler.
- Neu geschrieben: [world-history-and-factions](docs/03-world/world-history-and-factions.md); Bildsprache um den Abschnitt Weltkarte ergänzt.

## Weite Sicht und SoS-Referenz, 28.11.2026 (Zyklus 10)

- Die Region wächst von 32 × 20 auf 64 × 40 Felder (2048 × 1280 Weltpunkte): Baufläche für Siedlung, Feldbau und spätere Expansion.
- Fünf Sichtstufen (50 %, 75 %, 100 %, 150 %, 200 %) in `preview/lib/view.js`, umschaltbar mit Mausrad, `+`/`−` und Knöpfen. Vorgabe ist 100 %; 50 % zeigt die ganze Region.
- `preview/lib/scene.js` zeichnet die Region mittig, wenn die Sicht weiter ist als die Karte, statt den Rest mit Himmel zu füllen.
- Bauraster (`G` oder Knopf): Zelllinien und getönte belegte Zellen, damit beim weiten Blick sichtbar bleibt, wo gebaut werden kann.
- Die Kamera hält Lager, Feuer und Staude im Bild; ohne das lag die Staude beim weiten Blick außerhalb und der Ernte-Tipp ging ins Leere.
- Arbeiter tragen sichtbar Werkzeug: `work` als eigene Haltung mit Holzstiel und Steinblatt in allen vier Richtungen, zwei Frames (Ausholen, Zuschlagen). Die Axt nutzt die Indizes der Figuren-Palette (`9`, `7`); `h`/`b` gibt es dort nicht und blieb unsichtbar.
- Lagerzelt, Schmiede und Werkstatt neu in der Aufsicht: Zelt mit verjüngten Bahnen, First, Abspannleinen und dunklem Eingang, Gebäude mit Dachfirst, heller Nord- und dunkler Südbahn, waagerechten Wandbrettern und Tor mit warmem Licht.
- Neue Referenz [referenz-songs-of-syx](docs/01-vision/referenz-songs-of-syx.md): Raumbau, Zugangsfelder, Effizienz, Arbeit, Logistik, Bevölkerung und Weltkarte mit Quellenangaben, dazu die Übertragung auf dieses Projekt.

- D-67 entschieden: Spieltexte nennen die Welt statt der Technik, Aktionen laufen am Weltobjekt, Listen und Menüs sind außerhalb der Statistiken verboten. Die Oberfläche trägt Beeren per Tipp auf die Staude und meldet eine Zeile statt eines Logs.

## Richtungen und Gehzyklus, 28.11.2026 (Zyklus 9)

- `preview/lib/figures.js` zeichnet die Bürger prozedural in vier Blickrichtungen (unten, oben, links, rechts): Kopf, Rumpf, Arme und Beine als Pixelreihen, rechts gespiegelt aus dem Profil. Keine Binärdatei, keine Handpflege.
- Gehzyklus mit vier Phasen je Richtung: Bein vor, zusammen mit einem Pixel Hub, anderes Bein vor, zusammen. Dazu Tragen, Essen und Ruhen in jeder Richtung (`human-worker-<handlung>-<richtung>`).
- Der Bürger dreht sich in Laufrichtung (stärkere Achse gewinnt, Diagonalen fallen darauf); die Beine laufen nur, solange er unterwegs ist, am Ziel steht der Körper still.
- Posten kommen aus der Kernhandlung: Arbeit führt zur Staude, Hunger und Erholung zum Feuer. Die Kamera zieht waagerecht nach und führt beim Ernte-Transfer zum Träger.
- Ernte: Der Träger läuft zur Staude und mit der Last (Korb) zurück zum Lager; das Tragebild gilt auf dem Rückweg.
- Belegt im laufenden Preview: `artifacts/buerger-richtungen.png` (zwei Geher, verschiedene Richtungen und Phasen), `artifacts/buerger-tragen-nah.png` (Last in Laufrichtung), `artifacts/buerger-lauf.png`.

## Atlas und Kachelwelt, 28.11.2026 (Zyklus 8)

- 47 Zeichnungen aus dem temporären Repo übernommen (`assets/atlas`): Gelände, Karte, Stätten, Gebäude, eine 32×20-Region, eigene Palette, alles im vorhandenen JSON-Format.
- Neue Darstellung: Kachelkarte aus dem Seed (Höhe, Feuchte, Flüsse, Ufer, Wege), Stätten als Atlaszeichnungen, Streuung als Zierde, Kamera auf die Siedlung.
- Bürger laufen mit A* um blockierte Stätten; die Handlung kommt weiter aus dem Kern.
- Gelände und Stätten werden einmal gebacken, je Bild nur Figuren, Feuerlicht und Nacht.
- Preflight prüft den Atlas (Format, Palette, Raster, Abdeckung aller Site-Regeln) und dass er in der Darstellung benutzt wird.
- Ernte-Klick im neuen Renderer verifiziert: Lager 0 → 50,0 AE, Transfer im Kern gebucht, Tragen-Animation.

## Bedürfnisse mit Wirkung, 28.11.2026 (Zyklus 7)

- D-69 entschieden: Hunger und Erholung sind Zustand im Kern, die Handlung folgt daraus, die Mahlzeit zahlt das Lager, der Tageswechsel verrechnet nur den Rest der Siedlung.
- Kern: Bürger mit Hunger, Erholung, Handlung und Arbeitsfortschritt; Mahlzeit kostet eine Ration, bei vollem Hunger zwei; ohne Vorrat bleibt der Bürger hungrig und arbeitet mit halbem Fortschritt. Save-Format auf v4, 13 neue Tests (62 gesamt).
- Zeichnungen: `human-worker-eat` und `human-worker-rest` mit je vier Frames. Der Preflight verlangt jetzt fünf Figurenanimationen und prüft, dass jede in der Darstellung verwendet wird.
- Die Seite wählt die Animation aus der Handlung im Kern: hungrig → zur Feuerstelle → Ess-Animation → zurück zur Arbeit.

## Sichtbare Welt, 28.11.2026 (Zyklus 6)

- D-68 entschieden: Systemarbeit endet in einer sichtbaren Wirkung; Zeichnungen liegen als JSON plus Palette in `assets/`, ganzzahlig skaliert, ohne Weichzeichnen.
- Zwölf Weltzeichnungen und drei Figurenanimationen ergänzt (Baum, Staude mit und ohne Beeren, Steine, Erz, Kohle, freie Fläche, Feld, Feuerstelle, Lagerzelt, Schmiede, Werkstatt; Gehen, Tragen, Ruhen). Palette um Stein, Laub, Weizen und Beere erweitert.
- Der Preflight prüft jetzt jede Zeichnung (Maße, Zeilen, Palette, Frame-Dauer, Anker) und die Abdeckung: jede Site-Regel hat eine Zeichnung, jede Figur eine Animation.
- `preview/index.html` zeichnet die Welt als Pixel-Sprites aus denselben Daten, mit Tag und Nacht nach Spielstand, laufenden und tragenden Figuren, Feuerlicht und anklickbarer Staude.

## Spielbare Scheibe und Tagesregel, 28.11.2026 (Zyklus 5)

- D-66 entschieden: Beim Tageswechsel isst jede Vorratssite 42 AE Beeren aus `content/kernel.json`, danach erzeugen Naturstätten ihren Tagesertrag aus `content/sites.json` bis zur Kappe. Reicht der Vorrat nicht, fällt der Bestand auf null und der Tag zählt als Hungertag.
- Der C11-Kern kennt damit Tag, Mahlzeit, Ertrag und Hungertage. Save-Format auf v3 gehoben, weil Ertragsregeln und Hungertage Teil des kanonischen Zustands sind.
- `preview/server.py` und `preview/index.html` bilden die Zehn-Tage-Scheibe im Browser ab: Beeren tragen, Tag beenden, verlieren oder zehn Tage überstehen. Der Server rechnet nichts, er ruft `cpp-core/build/simcore_cli` auf.
- Die Seite prüft zehn Randfälle am Kern, darunter Tagesgrenze, Ertragskappe, abgelehnter Transfer, unbekannte Site, geschlossenes Ertragsfenster und Save/Load-Gleichheit.
- 49 von 49 Kerntests grün, zehn davon neu für die Tagesregel.

## Reparatur und Entscheidungen, 28.11.2026 (Zyklus 4

- Kern wieder lauffähig: `TRANSFER_LOT` und `CONSUME_LOT` rechnen, `ADD_LOT` und `SET_SEED` nur im Seeding-Fenster. 39 von 39 Tests grün.
- Duplikatbaum `cpp-core/src` entfernt, einzige Quelle ist `simcore/`. Das Makefile baut mit dem Systemcompiler statt mit einem fest verdrahteten clang.
- D-34 bleibt entschieden; der Wortlaut ist auf den tatsächlichen Kern gezogen: C11 mit C-ABI, C++ nur als Native-Extension-Brücke. Die Abnahme bleibt Gate 0.
- D-28 wieder Menü, D-35 entschieden: Kohorten ab dem ersten Datenmodell, Ausführung in Phase 2. D-17 wird durch D-35 ersetzt.
- D-29 präzisiert: Akteur der Abnahme ist die Siedlung, der Spieler führt indirekt. Die Zahl 42 bleibt unverändert.
- Preflight vergleicht Entscheidungsregister und `content/decisions.json`; Bauartefakte blockieren nur noch, wenn sie versioniert sind.
- Keine offene Designentscheidung im Register. Offen ist allein die Plattformabnahme.

## Architekturprüfung, 28.11.2026

- Bisherige Java/libGDX/GWT-Plattformwahl durch D-34 als Vorschlag zur Prüfung ersetzt: Defold, engine-unabhängiger C++-Simulationskern, dünne Native Extension und Lua als Engine-/UI-/Input-Schicht.
- Android und Browser bleiben gleichberechtigt; Desktop ist ergänzend. Kein Stack gilt vor dem Android-/HTML5-Prototyp als bestätigt.
- WebAssembly-Threading als optionale Variante dokumentiert; `wasm-web` bleibt Basispfad und benötigt keine Cross-Origin-Isolation.
- Cloudflare Pages als statische Web-Auslieferung eingeordnet. Workers/D1/R2/KV und Auth sind keine Phase-0-Abhängigkeit.
- Offline-first und revisionsbasierte Save-Synchronisierung ohne stilles Merge explizit festgehalten.
- Preflight an die tatsächlichen Governance-Anforderungen angepasst: Git-Änderungen werden gelistet, Scratch-Dateien blockieren, Validator-Konfiguration wird ausgewertet, Hotzone blockiert Wachstum statt erlaubte Reduktion.

Diese Änderung dokumentiert einen Architekturvorschlag und eine Preflight-Korrektur. Es existiert weiterhin kein spielbarer Build. Plattform-Builds, Laufzeitprofile und visuelle Nachweise stehen noch aus.

## Pre-0.1

Die Planungsbasis v2 ist auf eine Fassung ohne widersprüchliche Verträge gezogen.

- Ein Phasenmodell mit zwölf benannten Schritten, Wirtschaft eingeschlossen, Ereignisse mit einer Tick Latenz, wenn die Zielphase schon vorbei ist.
- Kamera individualisiert nicht. Auswahl ist ein Command.
- Zwei Repräsentationsmodi, Kohortenschlüssel mit drei Feldern, stabile Ids ab Geburt.
- Wissenspool je Siedlung, versteckte Kette, Pflug nur mit Schmied. Trait-Drift in milli-Punkten.
- Lots inklusive Verlust, Plünderung und Beschädigung. Geld als Konto und Münze.
- Startrezepte und Ressourcen mit Masse, Volumen und Verderb.
- Zeichnungen als Daten, Palette zentral.
- Preflight liest seine Konfiguration, kennt Wortgrenzen und scannt den eigenen Bericht nicht.

## 0.1.0-planning-basis

Ausgangsmaterial. Enthielt zwei Phasenlisten, einen blickabhängigen Detailwechsel und einen Preflight, der ohne Git abbrach.
