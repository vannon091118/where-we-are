# Langzeit-Beleg

Stand 29.11.2026. Der Beleg kommt aus dem Kern und dem Benchmark, nicht aus einer Vorschau. Grundlage sind [Langzeit-Welt](../05-simulation/longterm-world.md), [Weltgeschichte und Fraktionen](../03-world/world-history-and-factions.md) und `cpp-core/tests/test_longterm.c`.

## Prüflauf

```bash
make -C cpp-core clean all
./cpp-core/build/test_simcore
./cpp-core/build/longterm_bench 4 10000 2000
```

`make -C cpp-core all` baut den Kern, die Bibliothek, den CLI, die Benchmarks, den Langzeit-Benchmark und den Kriegsszenario-Benchmark mit `-Wall -Wextra -Werror -std=c11 -O2`. Der damalige Lauf meldete **335 bestanden, 0 fehlgeschlagen**; der aktuelle Lauf ist grün (Zahl und Stand: [task-status](../09-planning/task-status.md)). Darin sind 18 Langzeitprüfungen und neun NPC-Prüfungen. Der Langzeit-Benchmark endet mit `ERGEBNIS: PASS`.

## Umgebung

Entwicklungs-VM, Linux, x86_64, ein Thread, `-O2 -std=c11`, ohne Gleitkomma-Fastmath. Die Referenzmaschine aus `content/kernel.json` ist das nicht; die Millisekunden sind ein Vergleichswert, keine Abnahme.

## Vier Seeds über 10.000 Jahre

Aufruf: `./cpp-core/build/longterm_bench 4 10000 2000`. Die Stufen sind 2.000 Jahre, alle vier Module sind aktiv, der Lauf ist in 100 Stücke geteilt.

| Seed | Beginn | Ende | K | H | M | frei | Spieler | dominant | Wechsel | Kriege | Gründungen | Siedlungen | Handel | Umwelt | ms (Messwert) |
|------|--------|------|---|---|---|------|---------|----------|---------|--------|------------|------------|--------|--------|----|
| 1 | 2153 | 4424 | 3 | 1 | 7 | 0 | 1 | 4 | 5 | 1398 | 39 | 14 | 3918 | 3004 | 12 |
| 2 | 1876 | 2614 | 7 | 1 | 1 | 2 | 1 | 2 | 2 | 1199 | 105 | 12 | 3137 | 3009 | 12 |
| 3 | 1984 | 3605 | 5 | 6 | 0 | 0 | 1 | 3 | 3 | 1121 | 26 | 17 | 3358 | 3089 | 15 |
| 4 | 2029 | 1986 | 3 | 1 | 7 | 0 | 1 | 4 | 6 | 1312 | 18 | 12 | 3490 | 2996 | 12 |

K und H sind Krone und Hafen, M ist die Mark, frei ist neutrales Land, Spieler ist die Siedlung des Spielers. `Wechsel` zählt Wechsel der dominanten Macht zwischen zwei Auswertungsstücken, nicht je Jahr. `Gründungen` sind Wiederkehr und Landnahme, `Siedlungen` ist Wachstum bestehender Regionen; beide werden getrennt gezählt, weil sie verschiedene Ereignisse sind.

Summen über alle vier Seeds: 5.030 Kriege, 188 Gründungen, 55 Siedlungen, 13.903 Handelsfahrten, 12.098 Umweltlagen, 671 Weltlagen, 1.453 Wanderungen und 100 Auslöschungen. Dazu bucht der Krieg 6.976 Beute, 23.971 Kriegsschaden und 3.100 hungrige Sieger. Seed 2 und 4 zeigen den Hafen am Ende ohne Region; Seed 3 hält den Hafen mit sechs Regionen. Die Karte ist also nicht eingefroren, und keine Macht hat einen Anspruch auf Fortbestand.

## Prüfungen

| Prüfung | Ergebnis | Aussage |
|---|---|---|
| Determinismus | PASS | derselbe Seed, derselbe Plan, derselbe Hash und dieselbe Bilanz |
| Chunking | PASS | 10.000 Jahre am Stück gleich 100 Stücken zu 100 Jahren |
| Streuung | PASS | 4 von 4 Seeds liefern verschiedene Endzustände |
| Grenzen | PASS | Bevölkerung, Vorräte, Siedlungen und Garnison bleiben im Vertrag |
| Spielerbesitz | PASS | genau eine Spielerregion, unverändert |
| Weltlagen | PASS | Seuche und Aufschwung verändern Vorräte und Bevölkerung |
| Kriegsfolgen | PASS | Krieg erzeugt Beute und Schaden, beide Seiten verlieren |
| Regionsbilanz | PASS | start + Summe(Ursachen) == Ende für 120.000 Regionen-Jahre |
| Überlappung | PASS | Seuche, Krieg, Wetter, Handel und Wanderung im Jahr 2660 |
| Stufenwirkung | PASS | jede der fünf Stufen verändert den Zustand |

Die Prüfungen stehen zusätzlich als 18 Einzeltests im Kern: die neun Grundprüfungen plus `trace covers every year`, `trace is stable`, `trace rejects short buffer`, `modules stay isolated`, `world events are varied`, `war loots and destroys`, `war-only extremes stay bounded`, `world trace counts all effects` und `region causes add up under overlap`.

## Prüfpfad über 10.000 Jahre

Der Benchmark legt zusätzlich einen materialisierten Prüfpfad an (Seed 1,
Startjahr 60). Ausgabe des Laufs:

```text
- 10000 Jahressätze, 120000 Regionen-Jahre, 40000 Modul-Jahre
- Zähler aus Sätzen: 1393 Kriege, 3824 Handel, 2990 Umwelt, 398 Wanderungen, 161 Weltlagen, 1893 Beute, 6685 Kriegsschaden, 857 hungrige Sieger
- Überlappung: Jahr 2660
- Prüfkette: `7a839c757e31a8e2`
- Trace-Lauf: 21 ms in diesem Lauf, frühere Läufe 7–82 ms (Materialisierung; Messwert oben ohne Spur)
- Spur: `artifacts/longterm-trace.csv` (10000 Zeilen)
- Regionsspur: `artifacts/longterm-regions.csv` (120000 Zeilen)
- TRACE: PASS
```

Die Prüfung ist nicht „der Benchmark sagt PASS“. Sie vergleicht: `years_run == 10000`, `region_years == 120000`, `module_years == 40000`; jeden Satz auf das fortlaufende Jahr und eine nichtleere Kette; die Summe der Satzzähler mit der Bilanz des Laufs; den letzten Satz mit `population_end` und `trace_digest`.

Die Jahresspur trägt zusätzlich `world_events`, `war_loot`, `war_damage` und `hungry_wars`; die Regionsspur trägt Anfangsstand, Endstand und die Ursachenbeiträge je Region. Beides wird ohne den C-Kern nachgerechnet:

```bash
python3 scripts/verify_longterm_trace.py artifacts/longterm-trace.csv \
  --regions artifacts/longterm-regions.csv --start 61 --years 10000
# PASS: 10000 Jahre, 61 bis 10060, Kette 7a839c757e31a8e2,
# 120000 Regionssätze, Überlappung 2660, hungrige Sieger 857,
# Beute 1893, Schaden 6685
```

Das Werkzeug bildet die FNV-Kette aus Jahr, Bevölkerung, Zählern, `region_hash`, `world_events`, `war_loot`, `war_damage` und `hungry_wars` nach. Für jeden Regionssatz prüft es `start + Summe(Ursachen) == Ende`, die Grenzen und die zwölf Regionen je Jahr. Eine mutierte Bevölkerungszahl endet mit `BLOCK`, nicht mit PASS. Damit ist die Reihenfolge unabhängig prüfbar; der C-Kern ist nicht die einzige Instanz, die die Spur bewertet.

### Standard-Doppelprüfung

Der Standardlauf wird zweimal ohne Codeänderung ausgeführt; die Datenartefakte
werden zwischen den Läufen kopiert und byteweise verglichen:

```bash
mkdir -p artifacts/repro-standard
./cpp-core/build/longterm_bench 4 10000 2000 > /tmp/std-a.log
cp artifacts/longterm-trace.csv artifacts/repro-standard/trace-a.csv
cp artifacts/longterm-regions.csv artifacts/repro-standard/regions-a.csv
./cpp-core/build/longterm_bench 4 10000 2000 > /tmp/std-b.log
cp artifacts/longterm-trace.csv artifacts/repro-standard/trace-b.csv
cp artifacts/longterm-regions.csv artifacts/repro-standard/regions-b.csv
cmp artifacts/repro-standard/trace-a.csv artifacts/repro-standard/trace-b.csv
cmp artifacts/repro-standard/regions-a.csv artifacts/repro-standard/regions-b.csv
sha256sum artifacts/repro-standard/trace-*.csv \
  artifacts/repro-standard/regions-*.csv
python3 scripts/verify_longterm_trace.py artifacts/longterm-trace.csv \
  --regions artifacts/longterm-regions.csv --start 61 --years 10000
```

Ergebnis: beide `cmp`-Läufe enden mit 0; Trace-Hash
`818aed5a7caf5a8c4fd600f8ace5f186a204fd7522efe3371d94c98b85207da7`,
Regions-Hash
`f322e1bd217cc5200c51fe0ca75037204f2d81aac7fe4f010a310d50683c9cb1` in
beiden Läufen. Die Kette bleibt `7a839c757e31a8e2`. Der Markdown-Report
enthält die gemessene Laufzeit und ist deshalb kein byte-identisches
Simulationsartefakt; Kette, Zähler und Überlappung sind in beiden Läufen
gleich, die Millisekunden nicht.

Es gibt **kein eingechecktes byte-identisches Referenzartefakt** im Repo:
`git ls-files artifacts` ist leer, und `artifacts/` ist per `.gitignore`
ignoriert. Die dokumentierte Referenz sind Kette und Zähler, nicht eine
eingefrorene CSV. Deshalb ist die ehrliche Abnahme: zwei frische Läufe
vergleichen; die Trace- und Regionsspur sind byte-identisch, der Report ist
es nicht.

```text
$ git ls-files artifacts
# (keine Ausgabe)
$ git check-ignore -v artifacts/longterm-trace.csv artifacts/longterm-report.md
.gitignore:1:/artifacts/  artifacts/longterm-trace.csv
.gitignore:1:/artifacts/  artifacts/longterm-report.md

$ cmp artifacts/repro-standard/report-a.md artifacts/repro-standard/report-b.md
# Exit 1; diff zeigt nur Messwerte:
-| 1 | 2153 | ... | 12 |
+| 1 | 2153 | ... | 11 |
-- Trace-Lauf: **28 ms** (Materialisierung; Messwert oben ohne Spur)
+- Trace-Lauf: **20 ms** (Materialisierung; Messwert oben ohne Spur)
```

Die Byte-Abnahme gilt damit ausdrücklich für Trace und Regionsspur; der
Report ist Messbericht und wird nicht als byte-identisches Artefakt behauptet. Das Standard-Ausgabeformat wurde dafür nicht geändert.

Die frühere 7-ms-Zahl war ein Lauf ohne Jahressätze und ohne die jährliche
Garnisonsschließung. Nach dem Prüfpfad sind es in diesem Lauf **13 bis 14 ms
ohne Spur** und **21 ms mit 10.000 Sätzen und 120.000 Regionssätzen**;
frühere Läufe lagen zwischen 7 und 82 ms. Die Streuung ist die VM, kein zweiter Simulationspfad. Das ist schneller als ein Tick über
zehn Tage, weil hier **12 Regionen je Jahr** gerechnet werden und nicht 192
Bürger je Tick. Wer daraus „10.000 Jahre Individuen“ liest, hat die Architektur
nicht gelesen; der Prüfpfad sagt genau, was gelaufen ist.

## Extrem-/Kriegsszenario (separater Lauf)

Der Standardlauf bleibt der 10.000-Jahre-Lauf mit Kette
`7a839c757e31a8e2`. Daneben liegt ein eigener Extremlauf; er wird separat
aufgerufen und schreibt eigene Artefakte:

```bash
./cpp-core/build/longterm_war_scenario 16 100000 --out-dir artifacts/repro-a
./cpp-core/build/longterm_war_scenario 16 100000 --out-dir artifacts/repro-b
python3 scripts/verify_longterm_war_scenario.py \
  --trace artifacts/repro-a/longterm-extreme-trace.csv \
  --war artifacts/repro-a/longterm-extreme-war.csv \
  --ledger artifacts/repro-a/longterm-extreme-war-ledger.csv --years 100000
```

### Doppelprüfung der Artefakte

Der Lauf schreibt mit `--out-dir` in ein eigenes Verzeichnis; der Default
bleibt `artifacts/`. Zwei aufeinanderfolgende Läufe werden byteweise
verglichen, nicht nur über den Ketten-Hash:

```bash
for f in longterm-extreme-trace.csv longterm-extreme-war.csv \
         longterm-extreme-war-ledger.csv longterm-extreme-report.md; do
  cmp -s "artifacts/repro-a/$f" "artifacts/repro-b/$f" || exit 1
done
```

Ergebnis in dieser Umgebung:

```text
cmp trace: PASS
cmp war: PASS
cmp ledger: PASS
cmp report: PASS
Prüfkette beider Läufe: 09642dd20d6f1fcf
```

Die SHA-256-Werte der vier Dateien sind in beiden Verzeichnissen identisch:
`b5f5aa40…` (Trace), `8b0f0c2c…` (Kriegspaare), `f5443186…` (Ledger) und
`192a8ba2…` (Report). Der Report enthält keine Laufzeit; die gemessene
Laufzeit steht nur auf der Konsole und ist kein Artefakt.

Der Lauf wählt aus 16 Seeds die Welt mit der höchsten Kriegszahl über
**100.000 Jahre**, schaltet alle vier Module ein und materialisiert danach
genau diese Welt. Ergebnis:

```text
Seed: 13
Horizont: 100000 Jahre, alle vier Module, Startjahr 0
Kriege: 14540
Kriegspaare: 14540
Kriegsjahre (mindestens ein Krieg): 13542
davon gegnerweise zugeordnet: 13542
Stadtzeilen: 29080
Stadt-Jahr-Schlüssel: 28564
Kriegs-Ledger-Zeilen: 28564 (eine je Stadt-Jahr-Schlüssel)
Doppelstadtzeilen: 516 (29080 - 28564)
Stadtpaare: 14
Stärkstes Paar: Stadt 9 gegen Stadt 10, 2033 Kriege in 2033 Jahren
Prüfkette: 09642dd20d6f1fcf
Paar-Bilanz: Bevölkerungsverlust 65013,
             Beute +7349/-7349, Schaden 12083
Trace: PASS, Zuordnung: PASS, Regionsbilanz: PASS, Ledger-Regel: PASS
Ergebnis: PASS
```

Die Spur enthält **jedes** Kriegspaar, auch in Jahren mit mehreren Kriegen;
die frühere Bedingung `wars == 1` ist entfernt. 29.080 Stadtzeilen sind
exakt zwei Zeilen je Krieg. Der Kriegs-Ledger hat **genau eine Zeile je
Stadt-Jahr-Schlüssel**: 28.564 Schlüssel, 28.564 Ledger-Zeilen. Die Differenz
29.080 - 28.564 = **516 Doppelstadtzeilen** entsteht, weil mehrere Kriege
derselben Stadt im selben Jahr (gegen verschiedene Gegner) in derselben
Ledger-Zeile summiert werden. Die Spalten `pop_war_assigned`,
`food_loot_assigned` und `food_damage_assigned` sind genau diese Summen; es
gibt keine unerklärte Restmenge. Der Extrempfad bucht Bevölkerungsverlust,
Schaden und Beute ohne stille Nullklemme: Jede Stadtzeile trägt negativen
`pop_war`, negativen `food_damage` und einen nicht-null `food_loot`-Posten.

Beispiele mit beiden Vorzeichen beim stärksten Paar:

| Jahr | Stadt | Gegner | Seite | pop_war | food_loot | food_damage |
|---:|---:|---:|---|---:|---:|---:|
| 2109 | 9 | 10 | strong | -15 | +4 | -5 |
| 2109 | 10 | 9 | weak | -5 | -4 | -1 |
| 39513 | 10 | 9 | strong | -39 | +1 | -3 |
| 39513 | 9 | 10 | weak | -43 | -1 | -5 |

Über alle 2.033 Kriegsjahre des Paares:

| Stadt | pop_war | Beute positiv | Beute negativ | food_damage |
|---:|---:|---:|---:|---:|
| 9 | -43477 | +7280 | -69 | -6366 |
| 10 | -21536 | +69 | -7280 | -5717 |

Beide Städte tragen über ihre gesamten Kriegsjahre sowohl positive Beute als
auch die negative Gegenseite, negativen Bevölkerungsverlust und negativen
Schaden. Jede Stadtzeile ist nicht-null; die frühere Nullklemme ist im
Extrempfad entfernt. Der unabhängige Prüfer kontrolliert alle 100.000
Jahresketten, alle 29.080 Stadtzeilen, die Nachbarschaft, verschiedene
Mächte, die Gegner- und Fraktionszuordnung, die strikt negativen
Bevölkerungs- und Schadensposten, die nicht-null Beute, die ausgeglichene
Beute je Paar, die 28.564 Stadt-Jahr-Schlüssel, 516 Doppelstadtzeilen und den
Abgleich jeder Stadt-Jahr-Summe mit dem Kriegs-Ledger. Die Regionsbilanz des
vollen Ledgers (100.000 * 12 = 1.200.000 Zeilen) ist ohne Rest. Der
Standardlauf und seine Kette werden davon nicht berührt.

### Geklemmter Altstand und entklemmter Lauf

Die Zahl **15.462** ist der alte, geklemmte Extremstand. Der aktuelle
entklemmte Lauf hat **14.540** Kriege. Die beiden Zahlen sind kein Soll/Ist
und keine Filterdifferenz; sie sind zwei verschiedene Zustände derselben
Simulation:

| Stelle | geklemmter Altstand | entklemmter Extrempfad |
|---|---|---|
| Paarfilter | früher `wars == 1` in der Trace-Ausgabe | kein Paarfilter; `view->wars` wird vor jeder Aufzeichnung erhöht, `war_out` nimmt jedes Paar auf |
| Bevölkerungsverlust | `world_lt_clamp_population` nach dem Krieg; Verlust kann 0 sein | kein Clamp nach dem Krieg; Mindestverlust 1 je Seite |
| Schaden | `world_lt_add_resource` klemmt am Vorratsminimum; Schaden kann 0 sein | direkte Buchung; am Minimum mindestens 1 Schaden |
| Beute | bei fehlendem Platz oder fehlender Ware wird `loot = 0` | die angeforderte Beute wird als echte Verschiebung gebucht |
| Ressourcenfelder | enge/unsigned Buchung konnte negative Folgen abschneiden | `int32_t` in Zustand, Trace und Kriegsrecord |
| Nullland | keine zusätzliche Leerprüfung | keine stille Leerprüfung; der Kriegspfad hat keinen Paar-`continue` |

Die Code-Stellen sind `simcore/src/world_longterm_events.c`
(`war_exact`-Zweig), `simcore/src/world_longterm.c`
(`world_lt_clamp_population` und `world_lt_add_resource`) sowie
`simcore/include/simcore_views.h` (`int32_t` in Trace und Kriegsrecord).

### Code-/Grep-Belege für den Kriegspfad

```text
$ grep -RInE 'wars[[:space:]]*==[[:space:]]*1' simcore/src
# (keine Ausgabe)
$ grep -nE 'war_exact[^\n]*continue|continue[^\n]*war_exact' \
    simcore/src/world_longterm_events.c
# (keine Ausgabe)
```

Im aktuellen Kriegspfad steht `view->wars += 1u` vor jeder Aufzeichnung
(`world_longterm_events.c:104`); jeder entschiedene Krieg erreicht den
`war_out`-Block (`:230-242`), solange der Puffer reicht. Das Szenario prüft
genau das mit `view.wars == war_count` und schlägt bei einem zu kleinen
Puffer fehl. Der einzige `continue` davor ist die Kriegsentscheidung selbst:
keine zivile Fraktion, gleiche Fraktion, nicht benachbart oder die
Zufallsentscheidung `>= threshold` (`:60-88`). Es gibt keinen
`war_exact`-spezifischen `continue` mehr.

Die Klemmen sitzen ausschließlich im Nicht-Extrem-Zweig:

```text
world_longterm_events.c:113-116   if (!war_exact) { world_lt_clamp_population(...); }
world_longterm_events.c:141-147   world_lt_add_resource(...) nur im Standard-Schadenszweig
world_longterm_events.c:209-210   world_lt_add_resource(...) nur im Standard-Beutezweig
world_longterm_events.c:109-110   Extrem: loss_a/loss_b mindestens 1
world_longterm_events.c:125-158   Extrem: direkte Schadensbuchung, Minimum -1
world_longterm_events.c:170-195   Extrem: Beute wird auch bei room/available <= 0 gebucht
world_longterm.c:18-37             Clamp-Helfer selbst (nur Standardpfad)
simcore_views.h:335,360-365      int32_t-Ressourcen und Kriegsfolgen
```

Der Grund für die kleinere Zahl ist keine Filterung: Bevölkerungs- und
Vorratsänderungen verändern die Kriegsneigung (`threshold` hängt an `food`),
die Stärke der Seiten und damit die folgenden Fraktionsereignisse. Dadurch
entstehen andere Folgekriege. Die 14.540 sind die vollständige Menge des
entklemmten Laufs; die 15.462 bleiben ausschließlich als geklemmter Altstand
dokumentiert und dürfen nicht mit dem aktuellen Ergebnis verwechselt werden.

## Sequenzieller Modulaufbau

Dieselbe Welt (Seed 42), fünf Stufen zu 2.000 Jahren, Module nacheinander
zugeschaltet:

| Stufe | Module | Jahre | Bevölkerung | K | H | M | frei | Kriege | Handel | Umwelt | Welt | dominant |
|-------|--------|-------|-------------|---|---|---|------|--------|--------|--------|------|---------|
| 1 | Basis | 0–2000 | 2164 | 6 | 2 | 2 | 1 | 0 | 0 | 0 | 0 | 2 |
| 2 | Umwelt + Welt | 2000–4000 | 130 | 6 | 2 | 2 | 1 | 0 | 0 | 648 | 26 | 2 |
| 3 | Umwelt + Welt, NPC | 4000–6000 | 1955 | 6 | 2 | 2 | 1 | 0 | 0 | 594 | 24 | 2 |
| 4 | Umwelt + Welt, NPC, Handel | 6000–8000 | 4726 | 6 | 2 | 2 | 1 | 0 | 730 | 529 | 37 | 2 |
| 5 | alle vier | 8000–10000 | 2105 | 7 | 3 | 1 | 0 | 221 | 761 | 579 | 29 | 2 |

Die Basisstufe verändert nichts, weil ohne Modul keine Regel läuft. Umwelt
(mit Weltlagen) senkt die Bevölkerung ohne Gegenwehr, NPC-Arbeit hebt sie
wieder, Handel erscheint erst mit seinem Modul, Fraktionen zuletzt. Das ist der verlangte
sequenzielle Aufbau in der Reihenfolge, in der der Kern die Module je Jahr
ausführt — kein Schalter, der alles gleichzeitig einschaltet.

Karte nach 10.000 Jahren:

```text
   H  M  K  K
   H  S  K  K
   H  K  K  K
  K Krone · H Hafen · M Mark · S Siedlung · s eigenes Land · . frei
```

## Basis-Commit-Nachweis (origin/main)

Der Nachweis wurde auf dem aktuellen `origin/main` wiederholt, nicht nur auf dem
alten Arbeitsstand. Basis ist Commit
`0c5ad7e8b30512ccc5df3c9194452bca5ad53714` (Merge PR #38, mindestens der
geforderte Stand `84ab965`). Der alte Arbeitsstand war
`95b71108a091014ee90f6079523933ece9a4fae0`.

Der separate Wegwerf-Worktree lag unter `worktrees/main-proof`, detached auf
diesem Commit und ohne Verbindung zum Remote. Der Haupt-Worktree mit den
uncommitteten Änderungen blieb unangetastet. Der Patch wurde mit
`git apply --3way` eingespielt; zwei Dateien kollidierten:

- `simcore/include/simcore_types.h`: main belegt die Befehls-IDs 20 bis 22 mit
  `DEFINE_RESOURCE`, `WORK_ORDER` und `SHARED_WORK`. Diese bleiben erhalten;
  `SET_NPC_POLICY` wurde auf **23** verschoben. Keine stille Umdeutung einer
  main-ID, keine Kollision im Schalter.
- `simcore/src/world_internal.h`: main hat Save-Version 15, Wasserzustand und
  die Physik-Blöcke. Diese Fassung bleibt; der alte Versionsblock (13) und die
  alte Projektilschnittstelle des Patches wurden verworfen. Wasser bleibt im
  Save und im Hash.

Alle übrigen Patchdateien, einschließlich `test_simcore.c`, `simcore.h`,
`world_commands.c` und der Langzeit-Neuteile, wurden ohne Konflikt übernommen.

Ergebnis auf `0c5ad7e8`:

```text
Build: PASS
Result: 335 passed, 0 failed
longterm_bench 4 10000 2000: ERGEBNIS: PASS
Trace: 10000 Jahre, 120000 Regionen-Jahre, 40000 Modul-Jahre
Prüfkette: 7a839c757e31a8e2
Überlappung: Jahr 2660
Verify: PASS, 120000 Regionssätze, Beute 1893, Schaden 6685
```

Die Belegzahlen sind gegenüber `7a839c757e31a8e2` **unverändert**. Main hat
mit Wasser, Auftrieb und den neuen Arbeitsbefehlen Verhalten außerhalb des
Langzeitpfads ergänzt; die Langzeit-Regionen, Weltlagen und Kriegsfolgen
liefern dieselben Summen. Die Laufzeit ist mit 21 ms materialisierter Spur
statt 43 ms ein VM-/Build-Unterschied, kein anderer Simulationspfad. Es gab
keinen Commit, keinen Push und keine PR; main und Remote sind unverändert.

## Vereinfachter Ledger

Der Ledger führt nur noch die neun Ursachen, die wirklich einen eigenen
Zustandsbeitrag haben: `world_event`, `weather`, `disaster`, `npc`,
`migration`, `trade`, `war`, `war_loot` und `war_damage`. Die frühere
`clamp`-Zelle war in 120.000 Regionssätzen nachweislich immer null; die
Jahresschließung ist entfallen, die Grenzen werden dort geprüft, wo ein Modul
schreibt. `npc` bucht Wachstum und Werkstoffverbrauch direkt, `migration` nur
die verschobenen Menschen; `war` bucht die Bevölkerungsverluste, `war_loot`
und `war_damage` die Vorräte. Es gibt keinen Restposten und keine
Sonderphase mehr, die eine bereits gebuchte Ursache wieder herausrechnet.
Prüfung und Kette bleiben unverändert.

## Grenzen

- Der Lauf prüft Regionen und Jahresaggregate, keine einzelnen Bürger. Die
  neun NPC-Tests decken die Tagesarbeit ab, nicht die Langzeit-Kohorte.
- Es gibt keinen Save-Block für den Plan. Ein geladener Spielstand erzeugt die
  Welt aus dem Seed neu; der Host muss denselben Plan erneut aufrufen. Das ist
  Absicht, aber noch nicht im Host verdrahtet.
- Die Millisekunden stammen aus einer VM und schwanken; sie sind kein
  Abnahmewert gegen `tickBudgetMsMedian`. Der Trace-Lauf ist eine eigene
  Messung mit Materialisierung, nicht derselbe Wert wie der Lauf ohne Spur.
- Die Zufallsquelle ist deterministisch und öffentlich nachrechenbar. „Nicht
  vorhersagbar“ meint hier Spielerfahrung, nicht Kryptografie.
- Es gibt keinen visuellen Beleg aus dem Raylib-Host für die Langzeitkarte;
  die Karte oben ist die ASCII-Ausgabe des Benchmarks.
- Der Prüfpfad belegt Jahresdeckung, Zähler, Regionsbilanz und
  Zustandsfolge, keine kryptografische Herkunft und keine Bürgerbiografie.
- Jahres- und Regionsspur liegen unter `artifacts/` und werden von
  `scripts/verify_longterm_trace.py` unabhängig vom C-Kern nachgerechnet.
