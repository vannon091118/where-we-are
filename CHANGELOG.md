# Änderungsprotokoll

Aktuelle Einträge ab 29.11.2026. Ältere Einträge liegen in den Archiven
[Zyklen 21–41](docs/changelog/2026-11-28-zyklen-21-41.md) und
[bis Zyklus 20](docs/changelog/2026-11-28-zyklen-4-bis-20.md).

## PR-Regel: fertiger Arbeitszustand, 01.12.2026

- **Regel:** `AGENTS.md` Regel 0f verbietet die atomare PR. Jede PR enthaelt
  einen vollstaendigen, reviewed und abgenommenen Arbeitszustand samt Doku,
  Belegen und Antwort auf die Review-Befunde; reine Doku-Fixes,
  Typo-Korrekturen, Zaehlerstaende und einzelne Audit-Nachbesserungen werden
  nicht als eigene PR veroeffentlicht.
- **Anlass:** Die erste Auditrunde zu Run 73 erzeugte einen reinen Doku-Fix
  (PR #98); er wurde zum vollstaendigen Governance-Paket mit Regel,
  Doku-Korrekturen und Gate-Befund erweitert.
- **Folge:** Nachtraege zu gemergten PRs werden mit dem naechsten
  vollstaendigen Arbeitszustand gebuendelt oder als vollstaendiges
  Arbeitspaket mit eigenem Abnahmekriterium gefuehrt.

## Merge-Commit-Identitaet korrigiert, 01.12.2026

- **Regel:** `AGENTS.md` verlangt die Identitaet VANNON091118
  `<vannon091118@users.noreply.github.com>` fuer jeden Commit, PR und Merge.
  Die Merge-Commits der PRs #96 und #97 trugen als Autor
  `Vannon <Schneider.felix1993@gmail.com>` und als Kommitter
  `GitHub <noreply@github.com>`.
- **Erste Korrektur:** `566398f` wurde mit `--reset-author` zu `363db09`
  umgeschrieben (Autor und Kommitter VANNON091118) und mit
  `--force-with-lease` gepusht. Baum `aab3f0c4`, Eltern `28e80d2` und
  `174062a` sowie der Commit-Body sind unveraendert; die alte SHA ist aus
  `main` nicht mehr erreichbar.
- **Zweite Korrektur:** `afb7635` wurde genauso zu `37a8328` (Baum `6848eca`,
  Eltern `363db09` und `afe8309`, Body unveraendert).
- **Beleg:** CircleCI `ci/circleci: build-and-test` = success auf `363db09`
  und auf `37a8328`; Preflight PASS mit 709 Dateien, Build, 377/0 Tests und
  SSOT 29/29; parity 0; golden 0 (`kernGeaendert=False`).
- **Grenze:** PR #96 und PR #97 bleiben als MERGED gefuehrt; ihre
  `merge_commit_sha`-Felder zeigen unveraenderlich auf `566398f` bzw.
  `afb7635`, weil GitHub diese Metadaten nicht umschreibt.
- **Ursache:** GitHub erzeugt API-Merge-Commits mit der Profil-Identitaet des
  Accounts. Solange dort `Vannon <Schneider.felix1993@gmail.com>` steht, muss
  jeder API-Merge nachgezogen werden; dauerhaft loest das nur eine
  Profil-Aenderung im GitHub-Account oder ein lokaler Merge mit korrekter
  Identitaet.

## Runtime-Ablage getrennt, 01.12.2026

- **Migration:** Die Pipeline liegt vollständig unter `.agents_factory/`
  (Rollen, Skills, Jobs, Verträge, CI-Helfer). `.agents/` bleibt die lokale
  Agent-, Skill-, MCP- und Provider-Ablage (Claude-Settings, Freebuff-Marker,
  Graphify/Codegraph, Memory) und ist kein Runtime-Pfad.
- **Gitignore:** `docs/artifacts/` mit den generierten Laufbelegen ist
  ausgeschlossen; `.agents/`, `graphify-out/` und die Runtime-Läufe bleiben
  lokal. CircleCI und das versionierte `legacy/` sind unverändert.
- **Doku:** `AGENTS.md` Regel 0e hält die Trennung fest; Taskstatus und
  Longturn-Beleg nennen den geprüften Stand (Tag 602, Preflight PASS).

## UX-Flow als eigener Host-Zustand, 01.12.2026

- **Trennung:** Pause, Neustart und Beenden liegen in `host/play_flow.c`;
  `host_run_world_live` ruft nur noch `host_play_flow_step`. Der Testlauf
  `--ux-flow` schickt echte `PlayAutomationEvent`-Events (P, P, F2, ESC) in die
  laufende Schleife und schreibt `docs/09-planning/bilder/ux-flow.json`.
- **Nur im Testlauf begrenzt:** Der 50-Frame-Rahmen und der Belegschreibvorgang
  gelten nur bei aktivem Testmodus. Vorher beendete dieselbe Funktion auch den
  interaktiven Host nach 50 Frames und schrieb bei jedem Start nach `docs/`.
- **Build:** `host/world_demo.c` setzt Menü-Zeichnung und Aufnahme in zwei
  Anweisungen; die gemeinsame Zeile war unter
  `-Werror=misleading-indentation` rot.
- **Wächter:** `scripts/verify_host_live.py` (`make host-live`) startet
  `--world-live`, verlangt nach acht Sekunden einen noch laufenden Prozess und
  ein unverändertes `docs/09-planning/bilder/`; er braucht keine vorab erzeugte
  Belegdatei. Die Reise `live` ruft ihn über `scripts/verify_ux.py`.
- **Prüfung:** `make -C host` grün; `--ux-flow` meldet `UX-FLOW PASS 4/4`
  (Pause 2→2, Weiter 6, F2 0, ESC 40); `python scripts/verify_ux.py --only flow`
  meldet 1 Reise, 0 Fehler; `python scripts/verify_ux.py --only live` ebenfalls
  1 Reise, 0 Fehler; `ux-flow.json` trägt `fehler: 0`.
- **Belege:** Am 01.12.2026 meldet `python scripts/preflight.py` **PASS** und
  die UX-Suite **13 Reisen, 0 Fehler** (`build/ux-playtest/report.json`). Ein
  Lauf danach meldet erneut Render-Belegdrift; der Baum wird parallel geändert.

## Territoriale Ressourcen: die eigene Region liefert täglich, 30.11.2026

- **Regel:** `world_region_yield_at_day` legt im Tageswechsel je eigener Region außer der Heimat den Rohstoff ins Lager, den die Heimat nicht selbst nachzieht: Holz, Stein und Nahrung decken die eigenen Stätten, Erz wächst nicht nach — `2 + Wert / 20` Lagereinheiten, ohne Wurf. Die Ration derselben Region bleibt gebucht; der Ertrag ist ihre Gegenleistung. Die Heimat liefert nichts, weil ihre Stätten selbst erzeugen.
- **Lesart:** `simcore_get_territory_count` und `simcore_get_territory` nennen je Region Rohstoff und Menge; der Snapshot reicht beides durch, die Lage summiert nur und nennt den Tag.
- **Beleg:** Seed 20261128, `claim 3` (Erz 39) → Lager Eisenerz 0 auf 3.000 nach Tag 1, 6.000 nach Tag 2; Kern-Test in der Druck-Suite; Gates grün.

## First-/Traufenkonstruktion im Dachbild, 30.11.2026

- **Darstellung:** `host/world_roof_view.c` leitet aus den Kern-Raum-Views ein Satteldach für Wohnung und Werkstatt (First mittig, Traufe beidseitig) und ein Pultdach für das Lager (eine Traufe) ab. Die vorhandenen Atlas-Kacheln werden gedreht, nicht neu gezeichnet; eine feine First-/Traufenmarke hält die Konstruktion auch bei 50 % lesbar.
- **Beleg:** `--m52-check` schreibt `roofConstruction` mit Bildrechtecken und Farben. `scripts/verify_roof_lod.py` zählt die Pixel in genau diesen Flächen fail-closed; `scripts/verify_roof_negative.py --negative first|eave` entfernt sie und muss fehlschlagen. Die Screenshots liegen in 480×270, 960×540 und 1920×1080 vor, zusätzlich als markierte 960×540-Fassung.
- **Geprüft:** `verify_m5.py` PASS inklusive Ereignisbild, `verify_roof_lod.py` PASS, beide Negativproben PASS, Kern-Tests grün, Preflight PASS; M5.1-Hash unverändert `267a11f7…`, keine Assertion gelockert.

## Desktop-SaveStore mit drei Slots und Menü, 30.11.2026

- **Adapter:** `host/save_store.c` schreibt die kanonischen Kern-Saves in drei Slots. Jeder Save läuft über eine Temp-Datei mit `fflush`/`fsync` und einem atomaren Ersatz; ein Abbruch lässt den vorherigen Slot unverändert. Beschädigte Slots werden vom Kern abgewiesen, ohne den laufenden Zustand zu ändern.
- **Menü:** F5 öffnet das Speichermenü, 1–3 wählt den Slot, S speichert, L lädt und Esc schließt. Das Menü liest nur den SaveStore; der Kern bleibt die Quelle des Zustands.
- **Beleg:** `--save-check` prüft Hash-Roundtrip, zweiten Save ohne Verdopplung, Korruption, Abbruch, fehlenden Slot und die Menüaktion samt Tick-Sync. `scripts/verify_save_store.py` wiederholt den Lauf gegen dasselbe Verzeichnis und prüft den eingecheckten Beleg sowie das Menübild fail-closed.
- **Geprüft:** `verify_save_store.py` PASS, Menübild 1920×1080 mit 3728 Textpixeln; M5.1-Hash unverändert `267a11f7…`; `verify_m5.py`, `verify_roof_lod.py` und Preflight PASS.

## LOC-Baseline nutzt gemeinsame Config-Prüfung, 30.11.2026

- **Eine Auslegung:** `loc_limits` und `loc_baseline` laden und prüfen die Konfiguration jetzt über dieselbe Funktion `preflight_config.load_validated_config`. Die Belegdatei hat keinen eigenen Lade- oder Validierungspfad mehr.
- **Test:** Der Selbsttest von `preflight_config` prüft die gemeinsame Funktion mit einer temporären Konfiguration; die Grenzdatei- und Baseline-Prüfungen bleiben unverändert.
- **Geprüft:** `preflight_config`-Selbsttest und vollständiger Preflight PASS. Commit in diesem PR.

## Globale LOC-Grenze in dynamische Grenzdatei übernommen, 30.11.2026

- **Eine Quelle:** `hard_cap` in `config/loc-limits.json` ist die einzige globale Obergrenze. Der separate `loc_threshold` in `config/preflight.json` und die 500er-Prüfungen in `preflight.py`, `loc_limits.py` und `loc_baseline.py` sind entfernt.
- **Klare Regeln:** `hard_cap` gilt für nichtleere Zeilen jeder Hotzone-Datei unabhängig von der Kategorie; Kategorie-`hard`/`hot` bleiben darunter; über `hard_cap` blockiert auch Schrumpfen. `loc_limits` übernimmt den bestehenden `hard_cap` und setzt nur beim ersten Anlegen 500.
- **Baseline:** `preflight.py` und `loc_baseline.py` lesen `hard_cap` aus der Grenzdatei; `loc_baseline` nutzt außerdem die gemeinsame Konfigurations- und Grenzvalidierung. Eine ungültige Grenzdatei blockiert einmal; alte Fallbacks gibt es nicht.
- **Geprüft:** Kalibrierung 284 Dateien, 32.438 Code-Zeilen, 1.558 Kommentarzeilen; Preflight PASS, 586 Dateien, keine Warnungen/Blockaden. Commit in diesem PR.

## Budgetprüfung vereinfacht, Baseline-Vergleich geschärft, 30.11.2026

- **Budget:** `check_budget` liefert nur noch Blockaden und Hinweise; der unbenutzte Git-Änderungsstatus, die leere Warnliste und der nicht erreichbare „nicht aktiv“-Zweig sind entfernt. Grenzwerte werden direkt aus `config/loc-limits.json` gelesen.
- **Baseline:** Bei ungültiger Grenzdatei blockiert Preflight einmal und überspringt die Dateivergleiche; es gibt keine Folgeblockaden „neue Datei“. Eine gültige Baseline wird direkt als `Measure` gelesen.
- **Schrumpfen:** Nur strikt unter dem eingefrorenen Wert; Gleichstand ist kein Schrumpfen und bleibt über einer engeren Ausnahme eine Blockade. Neue Selbsttests decken Code und Kommentare ab.
- **Werkzeuge:** `loc_limits` validiert die Konfiguration über `preflight_config`; `loc_limits` und `loc_baseline` teilen `collect_hotzone_files`.
- **Geprüft:** Kalibrierung 284 Dateien, 32.406 Code-Zeilen, 1.558 Kommentarzeilen; Preflight PASS, 586 Dateien, keine Warnungen/Blockaden. Kein Commit.

## Preflight-Prüfteile ausgelagert, 29.11.2026

- **Module:** `scripts/preflight_files.py` sammelt Dateien und normalisiert Pfade, `scripts/preflight_syntax.py` prüft Syntax und lokale Links, `scripts/preflight_build.py` führt Build, SSOT und C-Tests aus. `scripts/preflight.py` orchestriert nur noch.
- **Hotzone:** `preflight.py` fällt von 339 auf 226 Codezeilen; die drei neuen Module liegen bei 55, 60 und 60 Zeilen und damit unter der Hotzone von 291. Keine Ausnahme nötig.
- **Geprüft:** Modul-Selbsttests, vollständiger Preflight PASS, 586 Dateien, keine Warnungen oder Blockaden. Kein Commit.

## Selbsttests für Dateibaseline und Ausnahme-Schrumpfen, 29.11.2026

- **`load_limits`:** Selbsttests mit temporären Grenzdateien decken fehlende Datei, gültige Baseline, fehlende `files`, leere `files`, falschen `files`-Typ und unvollständige Messwerte ab. Fehlende, leere oder kaputte Baselines liefern keine Nutzlast und blockieren mit Meldung.
- **Schrumpfen:** `check_budget` erkennt echtes Schrumpfen jetzt an der eingefrorenen Dateibaseline, nicht am Git-Status. Ein Selbsttest schrumpft Code- und Kommentarzeilen über einer engeren Ausnahme-Grenze mit `changed=False`; beides bleibt erlaubt.
- **Geprüft:** `preflight_config`- und `preflight_budget`-Selbsttest bestanden; Preflight PASS. Kein Commit.

## Berechnete LOC-Grenzen und Dateibaseline, 29.11.2026

- **Harte Grenzen statt Vorschläge:** `config/loc-limits.json` enthält je Kategorie `hart` (gemessener Maximalwert, bei `cap` der kleinere Wert) und `hot` (`ceil(min + (max - min) * Ratio)`); Kommentare rechnen analog. `enforce_limits` ist `true`. Die harte 500er-Grenze bleibt unabhängig davon aktiv.
- **Dateibaseline:** Die Grenzdatei speichert unter `files` die Messwerte jeder Hotzone-Datei. Preflight vergleicht gegen diesen eingefrorenen Stand, nicht gegen Git-HEAD; dadurch funktioniert die Wachstumsprüfung auch ohne Repository, und bestehende Dateien in der Hotzone blockieren nicht als „neu“.
- **Durchsetzung:** Über `hart` blockiert; in der Hotzone blockiert Wachstum gegenüber der Baseline; ein neuer Pfad darf nicht in der Hotzone starten. Schrumpfen bleibt erlaubt. `python scripts/loc_limits.py` kalibriert bewusst neu, `python scripts/loc_baseline.py` schreibt den Beleg.
- **Werkzeuge:** Konfigurationsprüfung und Grenzdatei-Lesen liegen in `scripts/preflight_config.py`, der Git-Status in `scripts/preflight_git.py`; `scripts/preflight.py` bleibt dadurch unter seiner Hotzone.
- **Geprüft:** Kalibrierung 281 Dateien, 32.261 Code-Zeilen, 1.555 Kommentarzeilen; Skripte hart 339/hot 291, Tests 340/291, Doku 338/288, Host 337/288, Kern 327/279. Preflight PASS ohne Warnung. Kein Commit.

## Maschinen- und Fassaden-Cap, 29.11.2026

- **Zustandsmaschine:** Die 50-Zeilen-Regel gilt je Definitions-/Tabellendatei, nicht für den gemeinsamen Runner. Die Kategorie `state_machine` umfasst nur `simcore/src/machines/definitions/**` und `simcore/src/machines/tables/**`; der Runner fällt unter `core` und darf keine Übergänge selbst definieren.
- **Fassade:** Eigener Vertrag in `config/preflight.json` und `docs/04-architecture/system-contracts.md`: kein Zustand, keine Regeln, keine I/O, nur Verdrahtung zum Owner; eigener Cap 120 Code-/20 Kommentarzeilen.
- **Cap-Berechnung:** `cap` und `comment_cap` begrenzen den berechneten Maximalwert auch nach einer Kalibrierung; `loc_limits.py` blockiert eine Messung über dem Cap. Die Kategorien Fassade und Zustandsmaschine tragen ihre Caps direkt in `config/preflight.json`.
- **Geprüft:** Konfiguration und Preflight PASS; beide Kategorien bleiben ohne Dateien, die Kalibrierung ändert sich dadurch nicht. Kein Commit.

## Doc-ID-Registry und Kommentar-Syntax, 30.11.2026

- **Syntax:** Neue oder geänderte Erklärkommentare nennen genau eine registrierte ID und einen Kurzsatz: `DOC-…` für Erklärungen, `INV-…` für Invarianten; eine Zeile, höchstens 120 Zeichen.
- **Registry:** `docs/00-governance/doc-id-contract.md` enthält Pfad, Anker, Owner und Kurzsatz; der Vertrag ist im Hauptindex und im Governance-Index verlinkt.
- **Prüfung:** `scripts/preflight_docids.py` prüft IDs, Pfade, Anker, Owner, Index-Link und Code-Referenzen; unbekannte oder mehrzeilige Referenzen blockieren.
- **Grandfathering:** Bestehende Kommentare ohne Doc-ID bleiben unverändert; der Scanner prüft nur vorhandene Referenzen.

## LOC-Doppelmetrik und Kategorien, 29.11.2026

- **Metrik:** `config/preflight.json` zählt Code- und Kommentarzeilen getrennt. Die Primärmetrik ist Code; Markdown bleibt Zeilenmetrik. Die harte Obergrenze bleibt 500 nichtleere Zeilen je Datei und ist aktiv.
- **Kategorien:** Kern, Host, Tests, Skripte, Fassade, Zustandsmaschine und Doku haben je Owner, Zweck, Limit und Kommentar-Limit. Jede Hotzone-Datei muss genau eine Kategorie treffen. Bis zur Baseline-Abnahme sind die Limits Vorschläge (`enforce_limits: false`); sie blockieren noch nicht.
- **Baseline:** `python scripts/loc_baseline.py` schreibt `artifacts/loc-baseline.md` mit Code, Kommentar, Kommentaranteil und Abweichung zum Vorschlag je Datei; der Lauf blockiert bei unlesbaren Dateien, fehlender Kategorie und Überschreitung der 500er-Grenze.
- **Ausnahmen:** `hot_zone.exceptions` verlangt Pfad, Owner, Grund und Ablaufdatum; abgelaufene Ausnahmen blockieren. Ein aktives Budget ist kein Warnfall.
- **Scanner:** `scripts/preflight_loc.py` misst C/C++/Java, Python, PowerShell, Lua und Markdown; `scripts/preflight_budget.py` prüft Kategorien, Ausnahmen und Schrumpfen. Beide haben Selbsttests.
- **Geprüft:** Preflight PASS ohne Warnung; Baseline PASS; Budgettabelle im Bericht. Der Kern-Build und die C-Tests liefen im Preflight.

## P5- und P2-Pixel-Hashes mutationsfest, 29.11.2026

- **Bindung:** P5 HUD 2×/4× waren bereits in `PIXEL_SHA`; `verify_m4.py` prüft jetzt zusätzlich, dass jedes in P1, P2 und P5 genannte Belegbild einen Eintrag hat. P1 und P2 sind ebenfalls vollständig gebunden.
- **Verfälschungsnachweis:** `verify_mutation.py` flippt je einen Goldwert von P2 und P5. Beide Fälle werden rot und nach Wiederherstellung wieder grün; P1 und P4 bleiben unverändert.
- **Hashes:** Kern-Digest und alle zehn Pixel-SHAs bleiben unverändert. Belege: M4 PASS, Mutationsmatrix PASS.

## SSOT-Mehrquellenbeweis, 29.11.2026

- **Zweites Lager ist kein Zustand:** `world_load_sites` weist einen Save mit mehr als einem Vorratszelt ab. Der neue Laufzeittest in `test_store.c` manipuliert den zweiten Stättentyp, berechnet die Prüfsumme neu und prüft, dass der Load mit `SIMCORE_ERR_SAVE_CORRUPT` endet.
- **Zwei Todesquellen, eine Bilanz:** `test_raid.c` lässt erst den Überfall und danach den Hunger schreiben; am Ende ist `deaths` genau `RAID_PEOPLE`, kein Bürger doppelt gezählt.
- **Druck und Garnison sind definierte Summen:** `test_pressure.c` zählt die Garnison jeder fremden Nachbarregion einmal und prüft den Garnisonsschritt nach sechs Tagen exakt als `+1`.
- **Wissen bucht einmal:** Der bestehende Wissenstest hält `known == events` und den einmaligen Materialabzug fest.
- **Doku und Wache:** [SSOT-Konstanten](docs/00-governance/ssot-constants.md) und der Verifier nennen die Lade-Regel; die bestehenden Hashes und Pixel-SHAs bleiben unverändert.

## SSOT-Vertrag für Zeit und Zustand, 29.11.2026

- **Eine Uhr, ein Normalizer:** `world_day_of_tick()` ist die einzige Umrechnung Tick zu Tag; Wissen, Druck, Garnison, Überfall und `simcore_get_day` rufen ihn auf. Keine Regel teilt mehr selbst durch `ticks_per_day`.
- **Kein zweiter Zeitstand:** Das ungenutzte Feld `rng_counter` ist entfernt. Save-Slot 24 bleibt als Spiegel des Ticks im Layout, `simcore_load` weist abweichende Werte als defekt ab; ein Test deckt den manipulierten Stand ab.
- **Eine Ration, ein Lager:** Die Tagesration bucht nur noch `settlement_store`; ein zweites Zelt kann sie nicht mehr doppelt essen. „Ein Toter bleibt tot“ ist als Test festgehalten.
- **Doku und Wache:** [SSOT-Konstanten](docs/00-governance/ssot-constants.md) halten die Regeln fest; `scripts/verify_ssot.py` prüft Kernel-Zeitkonstanten, verbotene Wanduhr im Kern, einen Tick-Schreiber, den Normalizer, den Zeitspiegel und die Ein-Lager-Buchung. Preflight und CI rufen den Verifier auf.

## Sichtprüfung der P4-Weltansicht nach der Clip-Umstellung, 29.11.2026

- **Sichtprüfung:** P4/P5 am echten Host-Bild geprüft (450-%-Figur am Zelthof, Figuren an Baum und Zelt, HUD-4×-Ausschnitt, 6× bis 10× vergrößert). Bürger 1 rendert an der Baumstätte mit Carry-Zeichnung, Sack und Schatten korrekt; die vier Bürger ohne Arbeitsplatz stehen wie bisher am Siedlungsanker (Kern-Aktion `WORK`, Default) und überlagern sich dort. Kein leerer oder falscher Frame. Gegenüber dem Beleg vor der Clip-Umstellung unterscheidet sich an der obersten Anker-Figur nur ein 8×8-Bildschirmpixel-Block (64 Pixel, Zeichnungspixel 10/15) — Frame 0 gegen Frame 1 derselben 2×220-ms-Carry-Schleife; der Pfad wählt ihn über `host_clip_frame`, der alte Beleg lag auf `GetTime()`.
- **Belege:** Die neu erzeugten P4/P5-PNGs sind pixelgleich zu den festgenagelten Hashes; kein Nachziehen nötig. Die vier M4-Beleg-JSONs werden jetzt binär geschrieben (LF), damit Belegläufe unter Windows den Arbeitsbaum nicht mehr über CRLF verändern.

## Reproduzierbare Belegbilder und vollständige Pixel-Hashes, 29.11.2026

- **Fester Beleg-Takt:** `host/evidence_time.h` setzt `HOST_EVIDENCE_SECONDS` 0,55 s und für den Animationsvergleich 1,03 s. `--assets`, `--map`, `--world` und `--hud` zeichnen damit statt mit `GetTime()`; `--world-live` behält bewusst die Wanduhr und schreibt keine Belege. Zwei direkt aufeinanderfolgende Läufe aller fünf Belegmodi (`--assets`, `--map`, `--world`, `--hud`, `--sequence S1/S2`) sind byte-identisch (34 Dateien). Der Kernhash bleibt `bea0b0df…`, der Gelände-Digest `87f1e7fc…`.
- **Pixel-Hashes vollständig:** `scripts/verify_m4.py` bindet zehn Belegbilder per SHA-256 über dekodiertes RGBA — P1-Assets `ebe6fcc4…`, Animation `09678f3d…`, P2 `70323d50…`, P4 20/100/450 `f380543e…`/`c49ebfd0…`/`2864889d…`, Auswahl `3b8c0b74…`, Abend `22014d9f…`, HUD 2×/4× `bbe6f201…`/`080a7daf…` — und prüft den Takt gegen `host/evidence_time.h`; der Erneuerungspfad steht im Verifier-Docstring. P1 meldet jetzt 130 statt 125 Zeichnungen (124 Katalog plus 6 Clip-Zeichnungen), weil die Clip-Registry später dazukam.
- **Doku:** M4-Beleg, Teststrategie, Plattformarchitektur, `native-engine.md` und `CLAUDE.md` nennen Takt, Reproduzierbarkeit und Hash-Bindung. Ältere Einträge liegen in [2026-11-28-zyklen-21-41.md](docs/changelog/2026-11-28-zyklen-21-41.md) und [2026-11-28-zyklen-4-bis-20.md](docs/changelog/2026-11-28-zyklen-4-bis-20.md), damit die Hotzone unter der Warnschwelle bleibt.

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
