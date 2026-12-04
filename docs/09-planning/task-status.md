# Taskstatus

**Stand:** 04.12.2026. Diese Datei prüft den angehängten atomaren Arbeitsplan
gegen den aktuellen Baum. Sie ersetzt die alte Statuszeile des Plans, nicht
seine Aufgabenbeschreibungen. Jeder Haken braucht einen Lauf oder einen
committeten Beleg; angekündigte Arbeit ist kein Haken.

## Prüflauf

```bash
python scripts/preflight.py                         # PASS, Bericht artifacts/preflight-report.md
make -C cpp-core test                               # 414/0 (neu: RGN2-Altblock)
make -C cpp-core newworld-bench                     # ERGEBNIS: PASS, Median 3.102 ms / 0.383 ms
python scripts/verify_m50.py                        # PASS
python scripts/verify_m6.py                         # PASS
python scripts/verify_m5.py                         # PASS, M5.1–M5.5 inkl. M5.3-Dach
python scripts/verify_roof_lod.py                   # PASS, M5.3-Dach + M6-LOD
python scripts/verify_roof_negative.py --negative first  # NEGATIV PASS
python scripts/verify_roof_negative.py --negative eave   # NEGATIV PASS
python scripts/verify_save_store.py                 # PASS, SaveStore-Beleg
python scripts/verify_werkbank_tty.py               # PASS, Werkbank über echte PTY: 1/2/3/q, Exit 0
```

Der Preflight-Stand hängt an den Render-Belegen; bei parallelen Änderungen an
Host und Bildern zählt der Bericht des eigenen Laufs. Der Lauf vom 03.12.2026
meldet PASS: 377 Tests, 0 fehlgeschlagen, Atlas 226 Zeichnungen; `verify_m4`,
`verify_m5`, `verify_roof_lod`, `verify_m6`, `verify_save_store`,
`verify_sequence`, `verify_m33`, `verify_m34_visible`, `verify_m50` und
`verify_visual_assets` enden mit Exit 0.

Audit-Basis war `930da70`; der Remote-Stand war zu diesem Zeitpunkt frisch.
Das verbindliche Gate ist der lokale Lauf `bash scripts/ci_lokal.sh`; Actions-
und CircleCI-Konfigurationen sind seit 03.12.2026 entfernt, der Merge laeuft
ausschliesslich ueber `scripts/abnahme_merge.sh`
([ci-gates](../08-validation/ci-gates.md)).

## Aufgaben

- [x] **Sichtbarer Einstieg (Neue Welt).** `--new-world <zieljahr>` prüft die
  Startbedingungen, startet bei Jahr 0 und läuft über den Kern bis zum Zieljahr;
  `--new-world-frames` schreibt Frames bei Jahr 0, 30 und Ziel mit
  Pixel-Hash (`docs/09-planning/bilder/raylib-newworld-frames.json`). Seit
  04.12.2026 schreibt der Jahreslauf selbst die Chronik (Block RGN3, 2048
  Zeilen, Jahre korrekt, Save/Load erhält Liste und Hash); Lauf- und Ladezeit
  stehen in [newworld-messung](../08-validation/newworld-messung.md). Vertrag:
  [world-history-and-factions](../03-world/world-history-and-factions.md).
- [x] **A0 — Taskplan als Quelle.** Die Aufgabenbeschreibungen A0–A8.4 bleiben
  die Planungsquelle; diese Datei ist die gegen den Code geprüfte Statusliste.
  Abweichungen unten sind ausdrücklich benannt.
- [x] **A1 — M5.0 frisch verifizieren.** `verify_m50.py` meldet
  `PASS M5.0`; Host und CLI enden auf
  `653e9536525447d53bb0d8b51923ebdb304fbf5365c9bcf67706eaf84ef719df`.
  Kamera, Zoom und Auswahl ändern den Hash nicht.
- [x] **A2.1/A2.2/A2.3 — Arbeit am Live-Klick.** Der aktuelle Pfad liegt in
  `host/live_actions.c`; der historische `host/actions.c` bleibt bewusst außer
  dem Build. `--m51-check` belegt den sichtbaren Kernfehler `-18` und die
  Zuweisung Person 2 → Stätte 4 mit Hash `267a11f7…`.
- [x] **A3.1/A3.2 — Freie Platzierung.** `host/live_build.c` plant über
  `simcore_plan_room` und baut über `SIMCORE_CMD_BUILD_ROOM`.
  `--m52-check` belegt Haus, Feld und Werkstatt mit Hash `da86f357…` sowie
  die drei belegten Felder mit `-15`.
- [x] **A4.1 — Site-Span aus dem Kern.** `simcore_get_site_span` ist die
  Quelle; der M5.1-Beleg meldet 1×1 ohne Host-Schätzung.
- [x] **A4.2 — Raum-Pass.** Räume, Böden, Wände und Türen kommen aus
  `simcore_get_room`; die M5.2-Bildmatrix liegt in 480×270, 960×540 und
  1920×1080 vor.
- [x] **A4.3 — Dächer und Fern-LOD.** Die Zeichenreihenfolge
  `actors->roofs`, die getrennte Dach-/Akteurpixelprobe und der solide
  Dach-Pass sind vorhanden. Die Dachprobe läuft wieder in `verify_m5.py` und
  zusätzlich in der eigenen, klar benannten `scripts/verify_roof_lod.py`-Abnahme;
  beide melden **PASS**, die Zusatzabnahme prüft Dach plus die aktuellen M6-LOD-Stufen. Der
  Beleg nennt `suppressed: 1`, `available: true` und `different: true`. Die Probe
  liest dieselbe `simcore_get_agent`-Position wie die Zeichnung. Der Kern
  trennt Bau-Sperre (`occupied`) und Begehbarkeit
  (`world_room_cell_walkable`): Innenraum und Südtür sind begehbar, eine Person
  in `IDLE` bleibt an ihrer Heimatzelle. Die Alternative einer gespeicherten
  Heimatposition je Bürger ist mit D-80 ABGELEHNT: Sie braucht dieselbe
  Walkability-Regel und würde sonst eine Figur ohne Weg zeigen; die Prüfung
  steht in [m5-home-position-alternative](../08-validation/m5-home-position-alternative.md).
  Keine Assertion wurde entfernt, übersprungen oder in der Toleranz geweitet.
- [x] **A5.1/A5.2 — Inspektor und Panels.** HUD, Inspektor, Ereignis- und
  Rezeptpanel lesen Kern-Views. Der Ereignisbeleg tickt eine getrennte
  Kernwelt bis Tick 288 und zeigt Ereignisart 3 in Region 1; der M5.1-Hauptlauf
  bleibt für den stabilen Hash bei Tick 0. Der Verifier prüft das
  Ereignisbild zusätzlich auf geschlossene Panelfläche und mindestens
  `Fläche/2000` Textpixel der Ereigniszeile; ein leeres Panel besteht damit
  nicht. Die Bildmatrix ist
  vollständig.
- [x] **A6.1 — M5-Verifier.** `scripts/verify_m5.py` prüft M5.1 bis M5.5
  einschließlich Dachprobe und Bau-Matrix fail-closed und meldet **PASS**.
  Zusätzlich prüft `scripts/verify_roof_lod.py` den Dachbeleg, die
  First-/Traufenflächen und die aktuellen M6-LOD-Stufen. Die M5-Assertions
  blieben unverändert; keine wurde entfernt, übersprungen oder in der Toleranz
  geweitet.
- [x] **A6.2 — M5-Beleg und Preflight.** Preflight war zum Abschluss von A6.2
  PASS (aktueller Lauf: PASS, Bericht `artifacts/preflight-report.md`); der
  [M5-Beleg](../08-validation/m5-evidence.md) beschreibt M5.3 als belegt und verweist auf den M5-Verifier und die eigene Dach-/LOD-Abnahme. `make -C cpp-core test` meldet
  grün (Zahl im Prüflauf oben), `verify_m50.py` und `verify_m6.py` bleiben PASS, `verify_m5.py` und
  `verify_roof_lod.py` enden mit Exit 0.
- [x] **A6.3 — First und Traufe.** `host/world_roof_view.c` zeichnet für
  Wohnung/Werkstatt ein Satteldach mit First und beidseitiger Traufe, für das
  Lager ein Pultdach mit einer Traufe. `--m52-check` schreibt die geprüften
  Rechtecke als `roofConstruction`; der Roof-Verifier zählt die Pixel
  fail-closed, die negative Probe entfernt First oder Traufe und muss fehlschlagen.
- [x] **A7.1–A7.6 — M6.** `scripts/verify_m6.py` meldet PASS für Route,
  20 Agenten, Wear, Transport, LOD und Save-Parität; Host-Hash
  `d43fac48f6f8…`. Die vier LOD-Bilder liegen unter
  `docs/09-planning/bilder/m6-agents-*.png`.
- [x] **SaveStore (Phase 6).** `host/save_store.c` schreibt drei Slots über
  Temp-Datei plus atomaren Ersatz; `host/save_menu.c` öffnet das Menü mit F5
  und speichert/lädt mit S/L. `--save-check` belegt Hash-Roundtrip, zweiten
  Save ohne Verdopplung, Korruptionsabweisung, Abbruch mit erhaltenem alten
  Stand und das Menübild `docs/09-planning/bilder/save-store-menu-1920x1080.png`;
  `scripts/verify_save_store.py` meldet PASS. Beleg:
  [save-store-check.json](../09-planning/bilder/save-store-check.json).
- [ ] **A8.1–A8.4 — M7.** Armee-/Formations-API, Versorgung und Begegnung
  existieren nicht. M7 bleibt laut Plan post-MVP und beginnt erst nach einem
  eigenen Beleg.

## Offene MVP-Punkte

- [ ] **Lizenz/Notices und Release-Artefakt.** Es gibt keine Lizenzdatei und
  kein verteilbares Release; beides bleibt eine eigene Entscheidung. Befund,
  Reihenfolge und Abnahmekriterien stehen im
  [Release-Plan](release-binary-plan.md); R0 verlangt zuerst grüne Gates.
- [ ] **Playtest.** Ein echter Desktop-Playtest mit der aktuellen Slice ist
  nicht belegt. Pause, Neustart und Beenden sind automatisiert belegt
  (`--ux-flow`, `docs/09-planning/bilder/ux-flow.json`, `UX-FLOW PASS 4/4`);
  ein Lauf mit einer Person fehlt weiterhin.

## Sequenz

A4.3, A6.1, A6.2 und A6.3 sind erledigt; der SaveStore ist als eigenes MVP-Paket
belegt. A8 beginnt erst nach dem M7-Gate; Lizenz/Release und Playtest bleiben
eigene MVP-Pakete und werden nicht
als erledigt gezählt, weil der Host bereits baut.
