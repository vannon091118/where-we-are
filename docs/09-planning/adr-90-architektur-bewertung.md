# ADR-90: Architekturbewertung der Gesamtsystem (Pre-0.1-Stand)

**Status:** VORGESCHLAGEN (Bewertung, kein neuer Entschluss)
**Datum:** 2026-12-01
**Decider:** Nutzer (vanno); Abnahme nach AGENTS.md Regel 8 nur mit Beleg

> Registriert als Bewertung: D-90 ist im Register noch frei. Neue oder
> veränderte Festlegungen aus diesem ADR werden erst nach Freigabe als
> D-90+ im Register eingetragen (Regel 10: Geschlossen bleibt geschlossen).

## Context

Das Repository trennt vier Schichten: C11-Kern (`simcore/`), Raylib-Host
(`host/`), Inhalt (`content/` → generiert) und eine strenge
Governance-Schicht (Preflight, LOC-Limits, SSOT-Konstanten, Beleg-Regel).
Die Bewertung prüft, ob der **Code den in `docs/04-architecture` und
`content/kernel.json` geführten Verträgen entspricht** — nicht ob die
Verträge plausibel sind (diese sind im Großen stimmig).

Grenzen des Laufs: In dieser Session war weder Python noch die lokale
Toolchain (`tools/`) verfügbar; Preflight, der C-Testlauf und die
Beleg-Verifizierer sind hier **nicht** ausgeführt. Alle Aussagen unten
stehen auf statischer Lektüre von Code und Doku (Datei:Zeile). Sie gelten
nicht als Beleg, dass etwas gelaufen ist (AGENTS.md Regel 8).

## Befund 1: Die vier Trennungen halten im Code

| Trennung | Code-Beleg | Status |
|---|---|---|
| 1. Simulation kennt keine Plattform-API | `simcore/src` enthält kein `float`/`double` (grep leer); keine UI-Header | **hält** |
| 2. Ein Owner je Zustand | `simcore_world_t` ist eine Struktur; alle 44 `world_*.c` schreiben direkt hinein | **hält nur nominal** |
| 3. Commands bitten, Events berichten, Queries lesen | `simcore_dispatch` (world_commands.c:70) ist der einzige Mutationspfad; Host nutzt `simcore_get_*` Views durchgehend, kein `world->`-Zugriff im Host (grep leer) | **hält** |
| 4. Darstellung führt keine Regeln ein | Host liest Views, interpoliert Agenten nur anzeigeseitig (host/world_view.c), SaveStore serialisiert nur `simcore_save` (host/save_store.c) | **hält** |

Stärken: deterministischer Kern (Festkomma `simcore_fixed_t` int64/1e6,
SHA-256 aus eigener Implementierung in `determinism.c`), saubere
Wert-Kopien-Views (`simcore_views.h`, einzige Ausnahme
`simcore_field_view_t.cells` als dokumentierter Feldpuffer), robuster
SaveStore (Temp + atomarer Ersatz, 3 Slots, Größenprüfung, Korruptionscheck
per `simcore_load`-Rückgabe), byte-reproduzierbare Beleg-Taktung
(`evidence_time.h`) getrennt von `--world-live`.

## Befund 2: Drei Verträge sind in der Doku weiter als im Code

**A. Per-Stream-RNG `nextU64` ist nicht implementiert.**
`CLAUDE.md` und `simulation-kernel.md:114` versprechen
`nextU64(stream, index)` als erste 8 Bytes von SHA-256
(Seed + Stromname + Index) mit Strömen `worldgen, population, knowledge,
economy, logistics, security`. Im Code existiert weder `nextU64` noch ein
Stromkonzept (grep über `simcore/`, `cpp-core/`, `host/` leer). Stattdessen
ist die einzige Zufallsquelle `world_pick` (world_regions.c:6) — ein
xorshift-multiples 64-Bit-Hash aus `seed ^ (index << 32) ^ salt * K`,
deterministisch über Maschinen hinweg (reine Integerarithmetik, keine
Gleitkommazahl). Für den *aktuellen Funktionsumfang* reicht das; aber die
Doku (auch `docs/06-data/determinism.md:28` „Counter-RNG:
SHA-256(worldSeed || streamId || …)") beschreibt ein anderes,
**unbestimmbar nachvollziehbares** Versprechen. Risiko: Bei neuen
Mechaniken mit echten Würfeln (Wissen je Kandidat, Überfall,
Langzeit-Ereignisse) greift der Code auf `world_pick` mit Ad-hoc-Salzen
zurück; die in `determinism.md` versprochene "Abbildung auf 0..999 via
Rejection Sampling statt Modulo" wird **nicht** eingehalten — `world_pick`
wird direkt mit `% 40u`, `% 100u`, `% 900u` etc. kombiniert, und das
Modulo eines 32-Bit-Werts auf eine nicht-Kopffaktor-Länge erzeugt
schiefe Verteilungen (Modulo-Bias), die bei `world_pick`'s
nicht-uniformen Output sichtbar wird. Das ist ein **Risiko, kein
gegenwärtiger Defekt**, solange die Wurf-Verteilungen nicht gameplay-kritisch
ausgelesen werden.

**B. Die COMMIT-Invariante (Zählgleichheit Individuen + Kohorten) ist nicht
im Code vorhanden.**
`simulation-kernel.md:131` schreibt: „Zahl der lebenden kompakten
Identitäten = Zahl der Individuen + Summe der Kohortenzähler. Ein Verstoß
ist ein Block des Ticks im Test und ein Defekt im Spiel, kein stilles
Weiterrechnen." Im Code gibt es weder eine Kohortenzählung noch einen
COMMIT-Block (world_commands.c:174-186 tickt nur
`world_step_citizens` → `world_step_projectiles` → `world_buoyancy_tick`
→ ggf. `world_step_day`). `test_migration.c` prüft Tod/Erneuerung/Roundtrip,
aber keine Identitätszählung. Die Invariante ist heute ein leeres Versprechen.

**C. Der Zwölf-Phasen-Dispatcher existiert nicht; INTAKE/Queue fehlt.**
`simulation-kernel.md:3` und `content/kernel.json` führen 12 Phasen mit
fester Reihenfolge (`INTAKE, TIME, WORLD, …`), und `system-contracts.md:5`
legt fest, dass INTAKE „liegengelassene Commands und Events des vorigen
Ticks anwendet" in der `intakeOwnerOrder` aus `content/kernel.json`. Der
Code hat keinen Phasen-Dispatcher: `world_step_day` (world_day.c:6-99)
führt NEEDS → PRODUCTION → LABOR → KNOWLEDGE → EROBERUNG → LETZTE STUFE →
ÜBERFALL als einfache Aneinanderreihung aus; INTAKE als Phase mit Command-
Warteschlange und Owner-Reihenfolge ist nicht ausgeführt. Stattdessen
werden die meisten Commands (`SIMCORE_CMD_*`) **synchron** im Aufruf
angewendet (`simcore_dispatch`, world_commands.c:116-373) — nicht
in die Queue gelegt und im nächsten INTAKE verarbeitet. Das bedeutet:
- Die in `system-inventory.md` geforderte „Reihenfolge in INTAKE" ist
  unenforceable.
- `system-contracts.md:39` („Gate-0-Host-Abweichung: synchron anwenden,
  temporär") ist nicht nur temporär, sondern die *einzige* Strategie — es
  gibt keinen INTAKE-Pfad, in den sie später „überführt" werden.
- Doppelanlieferung desselben Events (Regel 6: „Events, die doppelt
  ankommen, ändern den Zustand nicht zweimal") kann nicht eingehalten
  werden, weil kein Event-Bus/Idempotenz-Schlüssel (`commandId`) im Code
  existiert.

Dazu passt `facades/` und `machines/` (beide Pfade aus
`config/preflight.json` existieren nicht; die LOC-Category ist leer mit
max 0). Das ist **nicht** ein Fehler — die Kategorien sind korrekt
definiert, aber es gibt aktuell keinen Code, der dort liegen müsste. Der
Punkt ist, dass die *Doku* (system-contracts.md:15, state-machine-catalog.md)
bereits Fassaden- und Zustandsmaschinen-Caps benennt, die auf eine
**noch nicht gebaute** Schicht zeigen. Das ist sauber dokumentiert
(Architektur geht vor Code), aber es heißt: die Governance prüft
gegenwärtig eine Zukunft, nicht den Ist-Zustand.

## Befund 3: Owner-Trennung ist im Code nicht sichtbar

`system-inventory.md` deklariert 16 Owner (Kernel, World, Population, Labor,
Logistics, Production, Economy, Knowledge, Society, Law, Relations, Security,
Persistence, Presentation, Input + ein impliziter „jeweilig" für
InstitutionState). Der Code hat eine einzige `simcore_world_t`-Struktur
(100+ Felder, world_internal.h:129-229). Alle 44 `world_*.c`-Dateien
schreiben direkt an `world->` (789 Treffer); es gibt keine Subsystem-
Kapselung, keinen Owner-Scope, keinen Snapshot-Mechanismus zwischen
Modulen. Das Design (Owner + Commands + Events + Queries) ist **architektonisch
beschlossen, aber im Code nicht umgesetzt** — es ist eine reine
Abspracheregel (wer darf was ändern) ohne technische Durchsetzung. Das
ist für den aktuellen Stand (monolithischer Kern mit ~192 Citizens,
48 Sites, 12 Regionen) akzeptabel; es wird bei den geplanten
10.000-100.000-Bewohner-Skalierung (kernel.json: `tickBudgetMsMedian`
people10000=4ms, people100000=8ms) problematisch, wenn kein
Single-Writer-Modell implementiert wird, um die Phasen parallel zu
verteilen (D-62: „10.000, 50.000, 100.000+ Einwohner mit messbarer
Performance und identischen Regeln").

## Befund 4: Save/Load und Migration

`SAVE_VERSION = 15` (world_save_internal.h:14) ist korrekt. Der
Ladepfad (world_load.c) prüft die Größe **vor** dem Zustandswechsel
(world_load.c:18-30), lehnt unklare Versionen ab und verlangt
`SIMCORE_ERR_SAVE_CORRUPT` bei Abweichung — gut. Die optionale
Geschoss-/Feld-/Wasser-/Wehrblock-Kodierung (world_serialize.c:180-273)
ist sauber: jedes optionale Feld wird nur geschrieben, wenn es
gebraucht wird, und die Größe wird exakt nach dem selben Block-Modell
abgeleitet. Die Migration (test_migration.c) prüft Roundtrip über
ältere Versionen; eine *Produktions-*Upgrade-Pipeline (z.B. von v12
nach v15 in einem laufenden Spiel) existiert nicht — der Host lädt
nur die aktuelle Version. Für ein Pre-0.1-Spiel (kein veröffentlichter
Stand) ist das korrekt; es wird zum Problem, sobald es
Rückwärtskompatibilität für Community-Saves geben soll.

## Befund 5: Inhalt → Code-Pipeline und Beleg-Struktur

`content/*.json` (kernel, sites, sites-instances, recipes, discoveries,
strings, resources, …) sind die einzige Quelle für Zahlen, Rezepte und
Takt. `scripts/gen_host_content.py` erzeugt `host/generated_content.h`
und die M1-M3-Command-Texte; der Host linkt nur gegen das
generierte Header. Das ist eine saubere SSOT-Einhaltung — keine
zweiten Zahlen im Host. `verify_ssot.py` prüft (laut Doku) „eine Uhr,
den Tages-Normalizer, den Zeitspiegel im Save und die Tagesration aus
einem Lager"; `golden.py` und `parity.py` werden von Preflight gerufen.
Alle Beleg-Dateien, die `CLAUDE.md` referenziert, existieren im Repo
(`m5-live-tick.json`, `m6-core.json`, `m6-live.json`,
`save-store-check.json` bestätigt unter `docs/09-planning/bilder/`).
Die visuelle Beleg-Matrix (480×270 / 960×540 / 1920×1080) und die
byte-identischen statischen Belege (evidence_time) sind implementiert
und die Beleg-Skripte (`verify_m4.py`, `verify_m5.py`, `verify_m6.py`,
`verify_roof_lod.py`) existieren; sie sind in dieser Session **nicht**
ausgeführt (kein Python).

## Befund 6: Hotzone / LOC-Governance

`hard_cap = 500` nichtleere Zeilen je Datei steht in
`config/loc-limits.json` und wird von Preflight geprüft. Keine Datei
überschreitet die 500-Zeilen-Grenze: die größte ist
`simcore/src/world_commands.c` mit 378 Zeilen (nichtleer) bzw.
`simcore/include/simcore_views.h` mit 348. Im Host sind die größten
`host/ui.c` und `host/m32.c` mit je 335-337 Zeilen. Die
Kategorie-Budgets in `loc-limits.json` sind kalibriert (max
`tests`=340, `host`=337, `core`=327, `scripts`=338), alle
unter 500. Die Kategorie `facade` (max 0, files 0) und
`state_machine` (max 0, files 0) sind leer — keine Dateien dort
registriert. Das ist korrekt, solange die Fassaden- und
Zustandsmaschinen-Dateien tatsächlich nicht existieren (was
Befund 2C sagt).

## Bewertung: Stärken

1. **Kern-Determinismus ist wirklich deterministisch.**
   Kein Gleitkomma im kanonischen Zustand, eigen-gebaute SHA-256,
   Festkomma-Multiplikation mit Overflow-Handling (determinism.c),
   little-endian Serialisierung, keine Plattform-Abhängigkeit im Kern.
2. **Saubere Sim/Host-Grenze.**
   Host greift nie auf `world->` zu, nur über `simcore_get_*`-Views
   (grep leer für `world->` in `host/`), und sendet alle Commands
   über `simcore_dispatch`. Keine Doppelwege über direkte
   `simcore_build_room`, `simcore_claim_region` etc. (Host nutzt die
   Commands, nicht die Direkt-API).
3. **Robuster SaveStore.**
   Temp-Datei + atomarer Ersatz (`MoveFileEx`/`rename` + `fsync`),
   Größenprüfung (0 oder >16 MB → abgelehnt), Korruptionscheck per
   `simcore_load`-Rückgabe, 3 Slots.
4. **Inhalt-SSOT.**
   `content/` ist die einzige Quelle; der Host-Content wird
   generiert, nicht doppelt gepflegt. Beleg-Matrix (480/960/1920) und
   byte-reproduzierbare statische Belege (`evidence_time`) sind
   implementiert.
5. **Governance-Infrastruktur ist umfassend.**
   Preflight deckt LOC, Marker, Kanon, SSOT, Belege, Doc-IDs;
   `hard_cap` ist die einzige harte Obergrenze und wird eingehalten;
   `loc-limits.json` ist kalibriert und aktuell.

## Bewertung: Risiken / Schwächen (absteigend nach Dringlichkeit)

1. **Phasen-Dispatcher und INTAKE-Queue fehlen im Code (Befund 2C).**
   Die Doku verspricht 12 Phasen, INTAKE mit Command-Warteschlange und
   Owner-Reihenfolge; der Code führt keine Dispatcher-Struktur aus.
   Commands werden synchron angewendet; es gibt keinen Event-Bus,
   keine Idempotenz-Schlüssel, keine `commandId`. Doppelanlieferung
   ist nicht abgewehrt. Dies ist das **größte Gap** zwischen Doku
   und Code und muss vor jeder Produktion-Integration (Gameplay-Commands
   im Live-Pfad) oder NPC-Autonomie-Pfad geschlossen werden.
2. **Owner-Trennung im Code ist nicht durchgesetzt (Befund 3).**
   `simcore_world_t` ist monolithisch; alle 44 Dateien schreiben
   direkt hinein. Das ist für 192 Citizens OK; für die
   10.000-100.000-Skalierung (D-62) wird ein technisches
   Single-Writer-Modell (Pro-Owner-Schreib-Scope) nötig sein,
   sonst brechen die Tick-Budgets (4ms/8ms) bei 10k/100k ein.
3. **Per-Stream-RNG `nextU64` ist nicht implementiert (Befund 2A).**
   Die Doku (CLAUDE.md, simulation-kernel.md:114,
   determinism.md:28) verspricht SHA-256-basierte Strom-RNG;
   der Code nutzt ein einfaches xorshift-Hash (`world_pick`).
   Für die aktuellen Mechaniken (Vorgeschichte, Überfall, Langzeit)
   reicht es; aber die Doku sollte entweder den Code
   implementieren lassen (SHA-256-Stream) oder die Doku
   auf `world_pick` umstellen und den Rejection-Sampling-
   Verstoß (Modulo statt Rejection) korrigieren.
4. **COMMIT-Invariante nicht implementiert (Befund 2B).**
   Die Doku sagt „Block des Ticks im Test"; es gibt keinen Test,
   der die Zählgleichheit prüft, und keinen COMMIT-Block, der sie
   durchsetzt. Das ist ein leeres Versprechen, das bei
   Kohorten-Individualisierung (PersonModus AGGREGATED↔INDIVIDUAL)
   zum Defekt wird, wenn die Zählung nicht stimmt.
5. **SaveStore-Dokumentation lückenhaft (Host-Befund).**
   `docs/08-validation/` enthält kein SaveStore-Dokument, obwohl
   `CLAUDE.md` auf `save-store-check.json` verweist (Datei existiert
   unter `docs/09-planning/bilder/`). Die Beleg-Datei ist da; das
   README dazu fehlt. Kein Defekt, aber ein Beleg-Lücke bei
   Regel 8.
6. **Wanduhr-/Beleg-Takt-Verwechslung (Host-Befund).**
   `host/world_demo.c:284` und `host/m5_capture.c:32` rufen
   `host_world_view_draw` mit `(float)GetTime()` statt
   `HOST_EVIDENCE_SECONDS` — in diesen Live-Pfaden ist die
   Byte-Reproduzierbarkeit nicht gewährleistet (das ist
   korrekt für `--world-live`; es ist aber ein
   **Verwechslungsrisiko**, dass Beleg-Skripte versehentlich
   den Live-Pfad nehmen und nicht den Beleg-Pfad).
   **Stand 03.12.2026: behoben.** `m5_capture.c` und `save_check.c`
   zeichnen mit `HOST_EVIDENCE_SECONDS`; beide Beleglaeufe sind
   byte-identisch, `--world-live` bleibt bewusst Wanduhr.

## Konsequenzen

- **Wird leichter:** Das aktuelle monolithische Design ist für die
  192-Citizens-Phase schnell; die saubere Sim/Host-Grenze macht
  Portierung auf Android/Browser (spätere Gates) einfach, weil der
  Kern keine Plattform-API kennt.
- **Wird schwerer:** Sobald Gameplay-Commands (Arbeit am Weltklick,
  Platzierung, Panels) und NPC-Autonomie live im Host-Pfad laufen
  (M5.1-M5.5), müssen INTAKE, Command-Queue und Idempotenz
  implementiert werden, bevor die Phasen korrekt laufen. Das ist
  der nächste große Umbruch.
- **Muss man neu bewerten:** Die 10.000-100.000-Skalierung
  (D-62) braucht ein technisches Owner-Modell (pro-System
  Single-Writer-Scope) und die SHA-256-Stream-RNG, bevor die
  Tick-Budgets (4ms/8ms) realistisch gehalten werden können.

## Action Items

1. [ ] `INTAKE` und `commandId`-Idempotenz implementieren; die
      `intakeOwnerOrder` aus `content/kernel.json` wird die
      Reihenfolge der Owner-INTAKE-Schreibenscheiben. Bis dahin
      bleiben Commands synchron (Gate-0-Abweichung).
2. [ ] Phasen-Dispatcher: Die 12 Phasen aus `content/kernel.json`
      werden als fester Ablauf im `simcore_tick` implementiert
      (heute: Aneinanderreihung in `world_step_day`).
3. [ ] `nextU64` als SHA-256-Stream-RNG implementieren oder
      `world_pick` als Kanon in Doku und Code fixieren und
      den Rejection-Sampling-Verstoß (Modulo statt Rejection)
      korrigieren.
4. [ ] COMMIT-Invariante: Zählgleichheitsprüfung in
      `simcore_tick` (COMMIT-Phase) und ein Test in
      `cpp-core/tests/` (aktuell `test_migration.c` prüft
      Roundtrip, aber keine Zählung).
5. [ ] Owner-Scope: `simcore_world_t` in Pro-Owner-Strukturen
      aufteilen (Population, World, Labor, Logistics, Production,
      Knowledge, Security, …); Single-Writer-Prinzip technisch
      erzwingen (z.B. Pro-Owner-Funktionen, die nur ihren
      Sub-Strukturschreibzugriff haben).
6. [ ] SaveStore-Dokumentation unter `docs/08-validation/`
      ergänzen (Beleg-JSON existiert unter
      `docs/09-planning/bilder/save-store-check.json`, README
      fehlt).
7. [ ] Preflight/Beleg-Lauf aus dieser Session: Wegen fehlender
      Python/Toolchain nicht ausgeführt. Vor dem nächsten
      Commit: `python scripts/preflight.py` (oder
      `scripts/preflight.ps1 -Strict`) muss PASS oder
      WARN_ACCEPTED melden (AGENTS.md Regel 2).

## Offene Punkte (nicht als Defekt, sondern als bewusst offenes Design)

- Android-/Browser-Save: kein Adapter, kein Build, kein Gate
  (bewusst später, D-71).
- M7: offen.
- Lizenz/Release: offen.
- Playtest: nicht durchgeführt.
- Wirtschaft/Sozial-Systeme (Economy, Society, Relations, Law):
  spezifiziert in Doku, nicht im Code gebaut (system-inventory.md:
  „Economy, Society und Relations sind noch spezifiziert, nicht
  gebaut"). Das ist korrekt dokumentiert; kein Defekt, aber eine
  Grenze des aktuellen Stands.
