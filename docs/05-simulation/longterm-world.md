# Langzeit-Welt

Stand 01.12.2026. Diese Scheibe ergänzt die 60-jährige Vorgeschichte um einen
Jahresschritt für Regionen, Bevölkerungen, Besitz und Vorräte; einzelne Bürger
bleiben im Tickpfad. Die Rechnung ist auf 100 bis 100.000 Jahre ausgelegt, aber
keine Zielvorgabe. Der Plan gehört dem Host und ist kein Save-Block.

## Ziel und Grenze

Die Welt soll über Jahrtausende konsistent bleiben, ohne aus der Jahreszahl
vorhersagbar zu sein. Konsistent heißt: dieselbe Saat, derselbe Plan und
derselbe Startzustand ergeben dieselbe Welt. Nicht vorhersagbar heißt: das
Ergebnis folgt nicht aus einem linearen Zufallsstrom, einem Kalenderzyklus oder
einer festen Reihenfolge von Aufstieg und Fall. Beides zusammen leistet nur
eine Rechnung, die jedes Jahr neu aus Seed, absolutem Jahr und Region zieht.

Die Grenze ist bewusst scharf: keine Biografie, kein einzelner Haushalt, kein
Preis und keine Technologie je Jahrhundert. Wer das braucht, baut es als
eigenes Modul auf derselben Regionsebene; die bestehende Tickregel bleibt
unangetastet.

## Aufruf und Plan

```c
simcore_result_t simcore_longterm_run(simcore_world_t *world, int32_t start_year,
                                      int32_t years, uint32_t modules,
                                      simcore_longterm_view_t *out_view);
```

- `start_year` ist das absolute Jahr, nicht der Index im Lauf. Ein Lauf in
  Stücken ergibt denselben Zustand wie ein Lauf am Stück. Der Kern führt kein
  zweites Jahr: den Anschluss an die Vorgeschichte und die Wiederholung nach
  dem Laden hält der Host.
- `years` reicht von 0 bis `SIMCORE_LONGTERM_MAX_YEARS` (100.000). Der Aufruf
  lehnt negative Jahre, ein Ende über der Grenze, unbekannte Modulbits und
  einen fehlenden View mit `SIMCORE_ERR_INVALID_ARG` ab.
- `modules` ist die Maske aus `simcore_types.h`: `FACTION_EVENTS` (1),
  `NPC_ACTIONS` (2), `CARAVANS` (4), `ENVIRONMENT` (8), `ALL` (15).
- `out_view` trägt Start- und Endjahr, Bevölkerungsbilanz, Regionen je Macht,
  die dominante Macht und die Zähler der Ereignisse. Er ist Auswertung, kein
  Zustand.

Der Plan wird vor dem Spiel auf eine frische Welt gelegt, nach der
Vorgeschichte und vor der ersten Siedlung des Spielers. Er wird nicht
gespeichert: `simcore_save` trägt weiterhin Besitz, Siedlung und Weltzustand,
aber keine Jahresliste. Nach dem Laden erzeugt der Host die Welt aus dem Seed
neu und legt denselben Plan erneut darüber. Damit bleibt der Save klein und die
Rechnung reproduzierbar; die Grenze steht in
[Persistenz und Replay](../06-data/persistence-and-replay.md).

## Host-Anbindung

Der sichtbare Lauf, der CPU-Spieler, Kalender, Weltkarte und Benchmark stehen
in [longturn-run.md](longturn-run.md).

## Jahresreihenfolge

Die Reihenfolge ist fest und unabhängig von der Tickphasenliste in
`docs/04-architecture/simulation-kernel.md`; sie gilt nur für den
Jahresschritt der Langzeit-Welt.

| Stufe | Modul | Wirkung |
|---|---|---|
| 1 | `ENVIRONMENT` | Weltlage (Seuche/Aufschwung), Klimafenster, Wetter je Region, Umweltlage mit Bevölkerungsverlust |
| 2 | `NPC_ACTIONS` | Wachstum, Schwund, Werkstoffverbrauch, Siedlungswachstum, Wanderung |
| 3 | `CARAVANS` | drei Fahrten je Jahr zwischen verschiedenen Herrschaften |
| 4 | `FACTION_EVENTS` | Krieg, Eroberung, Abfall, Wiederkehr, Landnahme, Auslöschung |

Ohne Modul bleibt die Welt stehen; die Stufen sind einzeln zuschaltbar. Der
Benchmark legt sie nacheinander auf dieselbe Welt und prüft, dass jede Stufe
den Zustand verändert. Die Reihenfolge ist kein Geschmack: Umwelt vor Arbeit,
weil die Lage die Tragfähigkeit verschiebt; Arbeit vor Handel, weil Karawanen
nur Überschuss bewegen; Fraktionen zuletzt, weil sie auf Bevölkerungen und
Grenzen zugreifen.

## Was die Module tun

### Umwelt

Alle 37 Jahre zieht `world_pick(seed, Jahr / 37, Salz)` eine Lage: 0 neutral,
1 feucht (+2 auf alle Vorräte), 2 trocken (-3). Je Region und Jahr kommt
Wetter zwischen -4 und +4 auf Holz, Stein und Erz sowie -3 bis +3 auf Nahrung.
Eine Umweltlage trifft mit 1,5 bis 3,5 Prozent je Region und Jahr und kostet
3 bis 11 Prozent Bevölkerung sowie vier Nahrung. Es gibt keinen Kalender, aus
dem man die nächste Lage ablesen könnte; das Fenster ist nur die Dauer, nicht
der Auslöser.

### Weltlagen

Alle 19 Jahre entscheidet eine Ziehung aus Seed und absoluter Jahreszahl, ob
eine globale Lage eintritt (30 Prozent). Eine **Seuche** kostet in allen
Regionen 2 bis 7 Prozent Bevölkerung sowie Nahrung und Werkstoffe; ein
**Aufschwung** füllt Vorräte und lässt die Bevölkerung um 1 bis 2 Prozent
wachsen. Die Lage läuft **vor** Wetter, Arbeit, Handel und Fraktionen. Deshalb
sehen alle folgenden Module dieselbe veränderte Welt: knappe Vorräte bremsen
das NPC-Wachstum, erhöhen die Kriegsneigung und verändern die Beute. Die
Abhängigkeiten stehen in [Weltlagen und Kriegsfolgen](world-events.md).

### NPC-Arbeit

Die Kohorte je Region wächst unter der Tragfähigkeit um 1 bis 3 Prozent plus
eine Person, darüber schrumpft sie um 1 bis 2 Prozent. Über 800 Menschen
verbraucht sie eine Ladung eines der drei Werkstoffe je Jahr; mehr wäre über
10.000 Jahre reine Ausbeutung. Siedlungen wachsen mit der Bevölkerung: eine je
90 Menschen, höchstens vier. Steht die Region über 80 Prozent der
Tragfähigkeit, wandert ein Zehntel in die schwächste benachbarte Region
derselben Macht, sofern dort Platz ist. Der Spieler ist ausgenommen.

### Karawanen

Drei Fahrten je Jahr, Ziel und Quelle aus Seed und Jahr. Die Fahrt braucht
zwei verschiedene zivilisierte Herrschaften (kein freies Land, keine
Spielersiedlung), mindestens 25 Menschen auf beiden Seiten und einen
Überschuss über drei Einheiten. Bewegt werden `Überschuss / 8 + 1`,
höchstens acht; gebucht wird am Ursprung und am Ziel, nicht erzeugt. Der
Zähler `trades` zählt nur wirklich gebuchte Fahrten.

### Fraktionen

- **Krieg:** je benachbartem Paar verschiedener Mächte 3,5 Prozent im Jahr;
  knappe Vorräte erhöhen die Chance, zwei volle Lager senken sie. Beide
  verlieren 4 bis 12 Prozent Bevölkerung und Nahrung. Der Sieger nimmt Beute.
  Ist der Stärkere mehr als anderthalbmal so groß und hat mindestens 25
  Nahrung, wechselt das Land mit 45 Prozent die Macht.
- **Überdehnung:** mehr als sieben Regionen trägt keine Macht; die schwächste
  fällt an das freie Land.
- **Wiederkehr:** eine ausgelöschte Macht kehrt mit 3 Prozent im Jahr im
  schwächsten freien Land zurück.
- **Landnahme:** freies Land mit zivilisiertem Nachbarn schließt sich mit 0,8
  Prozent im Jahr der stärksten Nachbarmacht an.
- **Auslöschung:** der View zählt sie, wenn eine Macht vor dem Jahr Regionen
  hielt und danach keine mehr. Das ist erlaubt; die Karte bleibt nicht
  eingefroren.
- **Kriegsfolgen:** Krieg kostet immer Bevölkerung und Nahrung auf beiden
  Seiten (`war_damage`). Der Sieger nimmt zusätzlich Nahrung als Beute
  (`war_loot`); ein hungriger Sieger plündert, besetzt aber kein Land. Landnahme
  braucht mindestens 25 Nahrung und einen klaren Bevölkerungsvorsprung. Die
  Kriegsneigung steigt bei knappen Vorräten und sinkt, wenn beide Seiten voll
  sind.

Der Spieler wird von keinem dieser Zweige angefasst: keine Eroberung, keine
Wiederkehr, keine Landnahme auf seinem Land. Expansion bleibt sein Befehl.

## Determinismus und Nichtvorhersagbarkeit

Jede Ziehung ist `world_pick(seed, absolutes_jahr * faktor + region, salz)`.
Es gibt keinen fortgeschriebenen Zähler, keinen Zustand zwischen zwei Jahren
und keine Schleife über eine Zufallszahl. Deshalb gilt:

- derselbe Plan auf derselben Welt ergibt denselben Hash;
- 10.000 Jahre am Stück und 100 Stücke zu 100 Jahren ergeben denselben
  Zustand und dieselben Zähler;
- verschiedene Seeds ergeben verschiedene Karten, nicht nur andere Zahlen.

Nicht vorhersagbar ist das nicht im Sinne von Kryptografie. Ein Spieler mit
Seed und Quelltext kann jede Jahreszahl nachrechnen. Gemeint ist: aus der
Spielerfahrung, der Uhr oder dem letzten Krieg lässt sich der nächste nicht
ableiten. Dafür sorgen die 37-Jahres-Fenster, die drei getrennten Salze je
Modul und die Kopplung über Bevölkerungen und Grenzen. Der Beleg zeigt vier
verschiedene Seeds über 10.000 Jahre.

## Prüfpfad

`simcore_longterm_run_traced` legt über denselben Lauf einen Satz je Jahr an.
Der Puffer gehört dem Aufrufer und muss `years` Plätze haben; ein zu kurzer
Puffer wird **vor** der ersten Änderung mit `SIMCORE_ERR_INVALID_ARG`
abgelehnt. Jeder Satz trägt:

- das absolute Jahr, Bevölkerung, dominante Macht und lebende Mächte;
- die Zählerdeltas des Jahres für Krieg, Eroberung, Abfall, Gründung,
  Siedlung, Wanderung, Handel, Umweltlage, Auslöschung, Weltlage, Beute,
  Kriegsschaden und hungrige Sieger;
- `region_hash`, eine FNV-1a-Prüfsumme über alle zwölf Regionen nach dem Jahr;
- `chain`, die Verkettung mit dem vorherigen Satz.

Der View trägt zusätzlich `years_run`, `region_years`, `module_years` und
`trace_digest`. Ein Lauf über 10.000 Jahre mit vier Modulen muss deshalb
**10.000 Sätze, 120.000 Regionen-Jahre und 40.000 Modul-Jahre** melden. Die
Summe der Satzzähler muss exakt die Bilanz des Views ergeben; der letzte Satz
muss mit `population_end` und `trace_digest` übereinstimmen. Genau das prüfen
die Tests `trace covers every year`, `trace is stable`, `trace rejects short
buffer` und `modules stay isolated`.

Die Kette ist eine Prüfsumme, keine Signatur. Sie zeigt, dass die Sätze in
dieser Reihenfolge aus diesem Zustand entstanden sind; sie beweist nicht, wer
sie erzeugt hat. Für den Nachweis der Simulation reicht das, für eine
kryptografische Herkunft nicht. Die Felder `world_events`, `war_loot`,
`war_damage` und `hungry_wars` sind Teil der Kette; eine Spur ohne sie ist
ungültig.

### Regionsbilanz statt Jahreszahl

`simcore_longterm_run_regions` legt zusätzlich einen Satz je **Jahr und
Region** an. Jeder Satz trägt den Anfangsstand, den Endstand und die
tatsächlichen Änderungen je Ursache für Bevölkerung, Nahrung, Holz, Stein und
Erz. Die Ursachen sind fest:

`world_event`, `weather`, `disaster`, `npc`, `migration`, `trade`, `war`,
`war_loot`, `war_damage`.

Es gilt ohne Rest:

```text
population_start + Summe(population_cause) == population_end
food_start       + Summe(food_cause)       == food_end
wood_start       + Summe(wood_cause)       == wood_end
stone_start      + Summe(stone_cause)      == stone_end
ore_start        + Summe(ore_cause)        == ore_end
```

Der Ledger bucht **tatsächliche** Differenzen nach jeder Phase, nicht die
gesuchte Wirkung. `npc` bucht Wachstum und Werkstoffverbrauch direkt,
`migration` nur die verschobenen Menschen; `war` nur die Bevölkerungsverluste,
`war_loot` und `war_damage` die Vorräte. Jede Ursache hat damit einen eigenen
Posten ohne Rest. Es gibt keine Sammel- oder Klemmenzelle: Siedlungen und
Garnison sind abgeleitete Felder und nicht Teil der Ressourcenbilanz.

Der Lauf mit allen Modulen über 10.000 Jahre ab Jahr 61 erzeugt **120.000
Regionssätze**. Der Überlappungsnachweis liegt im Lauf mit Seed 1: Im Jahr
**2660** treten eine Seuche, Krieg, Wetter, Handel und Wanderung gemeinsam
auf;
die Spur nennt **161 Weltlagen**, **398 Wanderungen** und **857 hungrige
Sieger** über den ganzen Lauf. Die Prüfkette ist `7a839c757e31a8e2`. Details
und die exakten Summen stehen im [Langzeit-Beleg](../08-validation/longterm-evidence.md);
die Abhängigkeitsmatrix steht in [Weltlagen und Kriegsfolgen](world-events.md).

Der CLI-Befehl `longterm_trace <Start> <Jahre> <Module> [Offset] [Anzahl]`
gibt die Bilanz und einen Ausschnitt der Sätze aus. `longterm` gibt nur die
Bilanz mit Prüfkette aus. Beide Befehle bauen auf demselben Kern auf; die
Ausgabe ist keine zweite Rechnung.

## Extrem-/Kriegsszenario

Der Standardlauf bleibt der 10.000-Jahre-Lauf mit Kette
`7a839c757e31a8e2`. Für den Extremfall gibt es einen eigenen Aufruf:

```bash
./cpp-core/build/longterm_war_scenario 16 100000 --out-dir artifacts/repro-a
./cpp-core/build/longterm_war_scenario 16 100000 --out-dir artifacts/repro-b
python3 scripts/verify_longterm_war_scenario.py \
  --trace artifacts/repro-a/longterm-extreme-trace.csv \
  --war artifacts/repro-a/longterm-extreme-war.csv \
  --ledger artifacts/repro-a/longterm-extreme-war-ledger.csv --years 100000
```

Der Default bleibt `artifacts/`; `--out-dir` ist nur für die byteweise
Doppelprüfung da. Die vollständige Vergleichskette und die Hashes stehen im
[Langzeit-Beleg](../08-validation/longterm-evidence.md).

Das Werkzeug wählt aus 16 Seeds die kriegerischste Welt über 100.000 Jahre,
schaltet alle vier Module ein und schreibt `artifacts/longterm-extreme-trace.csv`,
`artifacts/longterm-extreme-war.csv` und
`artifacts/longterm-extreme-war-ledger.csv`. In diesem Lauf:

- Seed 13, 14.540 Kriege, 1.563 Weltlagen, 29.822 Umweltlagen,
  Prüfkette `09642dd20d6f1fcf`;
- 13.542 Kriegsjahre, 14.540 Kriegspaare, 29.080 Stadtzeilen, 28.564
  Stadt-Jahr-Schlüssel, 28.564 Kriegs-Ledger-Zeilen, 516 Doppelstadtzeilen,
  14 Stadtpaare;
- stärkstes Paar Stadt 9 gegen Stadt 10 mit 2.033 Kriegen in 2.033 Jahren;
- Paar-Bilanz: 65.013 Bevölkerungsverlust, Beute +7.349/-7.349, 12.083 Schaden;
- Stadt 9: -43.477 Bevölkerung, Beute +7.280/-69, Schaden -6.366;
- Stadt 10: -21.536 Bevölkerung, Beute +69/-7.280, Schaden -5.717.

Jede Stadtzeile nennt Jahr, Stadt, Gegner, Seite, `pop_war`, `food_loot` und
`food_damage`. Die Spur enthält alle Kriege, auch gleichzeitige; es gibt
keine `wars == 1`-Filterung. Der Ledger fasst alle Kriege einer Stadt in
einem Jahr zu **genau einer** Zeile zusammen: 29.080 Stadtzeilen ergeben
28.564 eindeutige Stadt-Jahr-Schlüssel und damit 516 Doppelstadtzeilen, die
in den `*_assigned`-Summen stecken. Im Extrempfad sind Bevölkerungsverlust,
Schaden und Beute je Stadtzeile strikt negativ beziehungsweise nicht-null;
die normalen Vorratsgrenzen werden für diese Kriegsfolgen bewusst
überschritten, statt auf 0 zu klemmen. Die Spur und der Kriegs-Ledger werden
unabhängig mit `scripts/verify_longterm_war_scenario.py` geprüft.

## Invarianten

- Bevölkerung 5 bis 2.000 je Region, Vorräte 5 bis 150, Siedlungen 0 bis 4,
  Garnison 3 bis 12. Die Grenzen sitzen dort, wo das Modul schreibt; einen
  separaten Klemmenposten im Ledger gibt es nicht. Nur der separat
  aufgerufene Extrempfad darf Kriegsfolgen unter die normalen Bevölkerungs-
  und Vorratsgrenzen buchen, damit sie nicht stillschweigend zu 0 werden;
  der Standardpfad bleibt bei den normalen Grenzen.
- Der Spielerbesitz bleibt unverändert; Regionen des Spielers bekommen nur
  Umweltdrift.
- Handelsfahrten buchen um, sie erzeugen nichts. Kriege kosten Bevölkerung,
  sie erzeugen keine.
- Der Lauf endet mit einem vollständigen View; ein halber Lauf hinterlässt
  keinen halben Zustand, weil jedes Jahr in sich abgeschlossen ist.

## Speicher, Laufzeit, Werkzeug

Der Lauf ist eine Regionsrechnung ohne Allokation je Jahr. Auf der
Entwicklungs-VM braucht ein Seed über 10.000 Jahre **7 bis 82 ms** (dieser
Lauf: 13 bis 14 ms); mit materialisiertem Prüfpfad und 120.000 Regionssätzen
sind es **30 ms** für 10.000 Jahre. Die VM streut; ein einzelner Ausreißer ist kein zweiter
Simulationspfad. Das ist keine
Abnahme gegen die Referenzmaschine aus `content/kernel.json`. Die Zahl ist
kein Beweis für „alle Sims“: sie gilt für 12 Regionen je Jahr, nicht für
10.000 Jahre einzelner Bürger. Der Benchmark
`cpp-core/bench/longterm_bench.c` prüft Determinismus, Chunking, Streuung,
Grenzen, Spielerbesitz, den Modulaufbau, Weltlagen, Kriegsfolgen, die
Regionsbilanz und den Prüfpfad und schreibt `artifacts/longterm-report.md`
sowie `artifacts/longterm-trace.csv` und `artifacts/longterm-regions.csv`. Der Aufruf steht im
[Langzeit-Beleg](../08-validation/longterm-evidence.md).

## Abgrenzung

Die Vorgeschichte aus [Weltgeschichte und Fraktionen](../03-world/world-history-and-factions.md)
bleibt der erste Abschnitt: 60 Jahre, zwölf Regionen, drei Mächte. Die
Langzeit-Welt setzt darauf auf und ersetzt sie nicht. Sie ist auch kein
Ersatz für den Kohortenpfad aus
[Skalierung](../05-simulation/scaling-and-scheduling.md): dort geht es um
viele Menschen je Tick, hier um viele Jahre je Region. Beides kann
nebeneinander stehen, weil sie verschiedene Zustände besitzen.
