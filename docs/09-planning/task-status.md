# Taskstatus

**Stand:** 30.11.2026. Diese Datei prüft den angehängten atomaren Arbeitsplan
gegen den aktuellen Baum. Sie ersetzt die alte Statuszeile des Plans, nicht
seine Aufgabenbeschreibungen. Jeder Haken braucht einen Lauf oder einen
committeten Beleg; angekündigte Arbeit ist kein Haken.

## Prüflauf

```bash
python scripts/preflight.py                         # PASS
make -C cpp-core test                               # 375/0
python scripts/verify_m50.py                        # PASS
python scripts/verify_m6.py                         # PASS
python scripts/verify_m5.py                         # FAIL, nur M5.3
```

Audit-Basis war `5219624`; der Remote-Stand war zu diesem Zeitpunkt frisch.
CI ist aktiv; die PR-Prüfungen `build-and-test` und `Devin Review` liefen
zuletzt für Pull Request #59 und #60 erfolgreich.

## Aufgaben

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
- [ ] **A4.3 — Dächer und Fern-LOD.** Die Zeichenreihenfolge
  `actors->roofs`, die getrennte Dach-/Akteurpixelprobe und der solide
  Dach-Pass sind vorhanden. Der **Live-Verifier ist rot**:
  `FAIL M5.3 keine Figur unter solide Fern-Dach`. `host/m52_live.c` sucht über
  `host_live_actions_citizen_point` (Arbeitsplatzposition), während die
  gezeichnete Figur aus `simcore_get_agent` ihre Heimatposition erhält.
  Raumzellen sind im Kern über `world->occupied` blockiert; dadurch steht in
  dieser Probe keine Figur auf einer Raumzelle. Eine Host-Zeichenregel oder
  eine abgeschwächte Schwelle ist keine zulässige Lösung.
- [x] **A5.1/A5.2 — Inspektor und Panels.** HUD, Inspektor, Ereignis- und
  Rezeptpanel lesen Kern-Views. Der Ereignisbeleg tickt eine getrennte
  Kernwelt bis Tick 288 und zeigt Ereignisart 3 in Region 1; der M5.1-Hauptlauf
  bleibt für den stabilen Hash bei Tick 0. Die Bildmatrix ist vollständig.
- [ ] **A6.1 — M5-Verifier.** `scripts/verify_m5.py` existiert und prüft
  M5.1, M5.2, M5.4 und die Matrix fail-closed. Wegen A4.3 endet der Lauf
  weiterhin mit Exit 1; das ist kein bestandener Verifier.
- [ ] **A6.2 — M5-Beleg und Preflight.** Preflight ist PASS, und der
  Ereignisbeleg ist nachgezogen; der Gesamtbeleg kann M5.3 nicht als PASS
  ausgeben, solange A4.3 rot ist.
- [x] **A7.1–A7.6 — M6.** `scripts/verify_m6.py` meldet PASS für Route,
  20 Agenten, Wear, Transport, LOD und Save-Parität; Host-Hash
  `d43fac48f6f8…`. Die vier LOD-Bilder liegen unter
  `docs/09-planning/bilder/m6-agents-*.png`.
- [ ] **A8.1–A8.4 — M7.** Armee-/Formations-API, Versorgung und Begegnung
  existieren nicht. M7 bleibt laut Plan post-MVP und beginnt erst nach einem
  eigenen Beleg.

## Offene MVP-Punkte

- [ ] **M5.3-Live-Heimposition.** Nächster fachlicher Blocker; er blockiert
  A6.1/A6.2 und damit die saubere M5-Abnahme. Der Kern blockiert Raumzellen;
  eine Lösung braucht eine Owner-Entscheidung im Kern, keine Anzeige-Regel.
- [ ] **SaveStore (Phase 6).** Kern-Save/Load und Hash-Roundtrip sind getestet;
  ein Desktop-Adapter mit atomarem Schreiben, Menü, Slot und
  Korruptionstest fehlt.
- [ ] **Lizenz/Notices und Release-Artefakt.** Es gibt keine Lizenzdatei und
  kein verteilbares Release; beides bleibt eine eigene Entscheidung.
- [ ] **Playtest.** Ein echter Desktop-Playtest mit der aktuellen Slice ist
  nicht belegt.

## Sequenz

A4.3 ist der nächste offene Task. A6.1 und A6.2 folgen erst nach einem
echten M5.3-PASS; A8 beginnt erst nach M7-Gate. SaveStore, Lizenz/Release und
Playtest sind eigene MVP-Pakete und werden nicht als erledigt gezählt, weil
der Host bereits baut.
