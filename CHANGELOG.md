# Änderungsprotokoll

## Sichtprüfung der P4-Weltansicht nach der Clip-Umstellung, 29.11.2026

- **Sichtprüfung:** P4/P5 am echten Host-Bild geprüft (450-%-Figur am Zelthof, Figuren an Baum und Zelt, HUD-4×-Ausschnitt, 6× bis 10× vergrößert). Bürger 1 rendert an der Baumstätte mit Carry-Zeichnung, Sack und Schatten korrekt; die vier Bürger ohne Arbeitsplatz stehen wie bisher am Siedlungsanker (Kern-Aktion `WORK`, Default) und überlagern sich dort. Kein leerer oder falscher Frame. Gegenüber dem Beleg vor der Clip-Umstellung unterscheidet sich an der obersten Anker-Figur nur ein 8×8-Bildschirmpixel-Block (64 Pixel, Zeichnungspixel 10/15) — Frame 0 gegen Frame 1 derselben 2×220-ms-Carry-Schleife; der Pfad wählt ihn über `host_clip_frame`, der alte Beleg lag auf `GetTime()`.
- **Belege:** Die neu erzeugten P4/P5-PNGs sind pixelgleich zu den festgenagelten Hashes; kein Nachziehen nötig. Die vier M4-Beleg-JSONs werden jetzt binär geschrieben (LF), damit Belegläufe unter Windows den Arbeitsbaum nicht mehr über CRLF verändern.

## Reproduzierbare Belegbilder und vollständige Pixel-Hashes, 29.11.2026

- **Fester Beleg-Takt:** `host/evidence_time.h` setzt `HOST_EVIDENCE_SECONDS` 0,55 s und für den Animationsvergleich 1,03 s. `--assets`, `--map`, `--world` und `--hud` zeichnen damit statt mit `GetTime()`; `--world-live` behält bewusst die Wanduhr und schreibt keine Belege. Zwei direkt aufeinanderfolgende Läufe aller fünf Belegmodi (`--assets`, `--map`, `--world`, `--hud`, `--sequence S1/S2`) sind byte-identisch (34 Dateien). Der Kernhash bleibt `bea0b0df…`, der Gelände-Digest `87f1e7fc…`.
- **Pixel-Hashes vollständig:** `scripts/verify_m4.py` bindet zehn Belegbilder per SHA-256 über dekodiertes RGBA — P1-Assets `ebe6fcc4…`, Animation `09678f3d…`, P2 `70323d50…`, P4 20/100/450 `f380543e…`/`c49ebfd0…`/`2864889d…`, Auswahl `3b8c0b74…`, Abend `22014d9f…`, HUD 2×/4× `bbe6f201…`/`080a7daf…` — und prüft den Takt gegen `host/evidence_time.h`; der Erneuerungspfad steht im Verifier-Docstring. P1 meldet jetzt 130 statt 125 Zeichnungen (124 Katalog plus 6 Clip-Zeichnungen), weil die Clip-Registry später dazukam.
- **Doku:** M4-Beleg, Teststrategie, Plattformarchitektur, `native-engine.md` und `CLAUDE.md` nennen Takt, Reproduzierbarkeit und Hash-Bindung. Ältere Einträge liegen in [CHANGELOG-archive.md](CHANGELOG-archive.md), damit die Hotzone unter der Warnschwelle bleibt.

## Bedienbare Weltansicht und Stättenkoordinaten, 29.11.2026

- **Host & Content:** `host_build_world()` setzt die M4-Stätten wieder auf die Kartenkoordinaten; `--world-live` zoomt um den Zeiger, verschiebt die Kamera zoomabhängig, wählt Stätten per Klick und zeigt ein HUD. Streuung liegt gebacken im Chunk, Figuren stehen am Arbeitsplatz aus der Kern-View, P2 und P4 teilen eine Welt (Digest `87f1e7fc…`, P4-Hash `bea0b0df…`). Die Clip-Registry liegt einheitlich als sechs Einzelclips unter `content/animations/`, wandert über `scripts/gen_host_clips.py` in `HOST_CLIPS` und steuert Sprite und Frame der Figuren. S1/S2 sind mit dem aktuellen Kern neu erzeugt (Start `1e6982f9…`, S1 `33a48ac0…`, S2 `9abc1f80…`); die M1–M3.4-Belege sind als historisch gekennzeichnet, `verify_m1/m2/m3.py` prüfen die CLI-Reproduktion gegen die Regressionsbasis `raylib-cli-baseline.json` (aus der CLI am Commit `3c60ee0`, keine Host-Parität). Belege: 335/0 Kern-Tests, alle sieben Verifier PASS, Preflight PASS; Details im [M4-Beleg](docs/08-validation/raylib-m4-evidence.md).

## M4 auf den M3.4-Stand portiert, 29.11.2026

- **Merge statt Neubau:** `m4/visual-systems` ist in `main` gemergt. Die neun Konflikte lagen in Doku, `host/Makefile` und `host/sim_host.c`; die M3.1–M3.4-Dateien bleiben erhalten.
- **Gelände ist opt-in:** `simcore_init` erzeugt keine Karte mehr. `simcore_generate_terrain` baut sie, `simcore_enable_field_map` schaltet Footprint-Prüfung und Stempel vor dem Anlegen der Stätten ein. Welten ohne Karte schreiben Version 12 mit 1.422 Byte; die M4-Welt Version 13 mit 11.686 Byte. S1–S4 und S5/S6 bleiben byte-identisch (S5 `04911823…`, S6 `424a6c62…`).
- **Content:** `content/site-instances.json` trägt `x`/`y` für das M3-Raster und `mapX`/`mapY` für die 128×80-Region; `scripts/gen_host_content.py` erzeugt beide Reihen. Keine zweite Zahlenquelle im Host.
- **Host:** `--assets`, `--map`, `--world` und `--hud` sind wieder erreichbar; `host/map_demo.c` zeichnet dieselbe M4-Welt wie P4. `--sequence S1` bis `S4` und das interaktive Fenster sind unverändert.
- **Belege:** P1 Atlas 125 Zeichnungen (damals; mit der späteren Clip-Registry 130); P2/P4-Feldkarte 128×80 v1, Anker 64/40, Digest `87f1e7fc…`; P4-Weltbild 20/100/450 % und Abendlicht mit Kernhash `bea0b0df…`; P5 HUD in 1280×720 und 1920×1080. `scripts/verify_m4.py` prüft Maße, Digest-Gleichheit, Hash-Stabilität, Sichtleiter, Klick und Strings.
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

Ältere Einträge bis einschließlich M3.3 (28.11.2026): [CHANGELOG-archive.md](CHANGELOG-archive.md).
