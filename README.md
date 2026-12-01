# where we are

> Eine Siedlung ohne Ziel. Sie endet, wenn kein Bewohner mehr lebt. Bis dahin
> pflanzen Sie Kartoffeln.

Der Spieler ersetzt niemanden. Er setzt Räume, Prioritäten und Gesetze — er
führt nicht den Arm des Holzfällers. Die Menschen arbeiten, hungern, ruhen und
sterben von selbst. Die Welt war schon da, bevor Sie ankamen, und sie kümmert
sich nicht um Ihren Fortschrittsbalken.

![Die Siedlung mit zwanzig Agenten im nativen Raylib-Host](docs/09-planning/bilder/m6-agents-100.png)

## Was hier entsteht

Ein Siedlungsaufbau, bei dem Sie indirekt führen. Fünf Leute starten mit einem
Vorrat an Nahrung, einer Axt und dem Versprechen, dass ein Pflug erst entsteht,
wenn Wissen, Schmied, Material und Arbeit zusammenkommen. Die Siedlung wächst
oder stirbt, ohne dass Sie jeden Schritt befehligen.

Der Kern ist eine deterministische C11-Simulation. Der Desktop-Host zeichnet
eine echte, bedienbare Karte mit Raylib 5.5; die Oberfläche liest Kern-Views und
schickt Commands, keine eigene Spielregel.

## Aktueller Stand

**Pre-0.1 — eine belegte Desktop-Slice, kein Release.** Der Host baut und läuft
auf Windows; die Kern-Tests sind grün (Zahl und Stand:
[task-status](docs/09-planning/task-status.md)). Die aktuelle Slice ist kein
vollständiges Spiel und wird nicht als solches ausgegeben.

| Bereich | Stand |
|---|---|
| Kern und Determinismus | Karte, Siedlung, Arbeit, Rezepte, Wissen, Bedürfnisse, Wasser, Speichern/Laden im Kern; Kern-Tests grün ([Stand](docs/09-planning/task-status.md)) |
| Live-Host | Pan/Zoom, Stättenklick, Arbeit zuweisen, drei Raumtypen frei bauen, Räume und Dächer, Inspektor, Ereignis- und Rezeptpanel, Speichermenü (F5) mit drei Slots |
| M5.0–M5.5 | belegt; M5.1-Hash `267a11f7…`, M5.2-Hash `da86f357…`, M5.3-Roof-LOD PASS, Ereignis bei Tick 288 |
| M5.3 | **belegt:** Figur unter dem Fern-Dach, getrennte Dach-/Akteurpixel, `suppressed: 1` und sichtbare First-/Traufenflächen; `verify_m5.py` (M5.3), `verify_roof_lod.py` und die negative Dachprobe PASS |
| M6 | Route, 20 Agenten, Wear, Transport und LOD belegt; `verify_m6.py` PASS, Host-Hash `d43fac48…` |
| SaveStore | **belegt:** Desktop-Adapter mit drei Slots, atomarem Ersatz, Korruptions-/Abbruchtest und Live-Menü; `verify_save_store.py` PASS |
| M7, Browser, Mobile, Release | nicht gebaut; eigene spätere Gates |

Die vollständige, gegen den Code geprüfte Aufgabenliste steht in
[docs/09-planning/task-status.md](docs/09-planning/task-status.md). Der
M5-Beleg mit Bildmatrix und Grenzen steht in
[docs/08-validation/m5-evidence.md](docs/08-validation/m5-evidence.md).

## Selbst ausprobieren

Unter Windows die lokale Toolchain in den Pfad laden; Raylib wird über den
gepinnten Fetcher bezogen.

```bash
export PATH="$PWD/tools/w64devkit/bin:$PATH"
python scripts/fetch_raylib.py
python scripts/gen_host_content.py
make -C cpp-core all
make -C host
./host/build/where-we-are-host.exe --save-check
./host/build/where-we-are-host.exe --world-live
```

Die wichtigsten Prüfungen:

```bash
make -C cpp-core test          # Kern-Tests; Zahl und Stand im Taskstatus
python scripts/verify_m50.py   # M5.0 PASS
python scripts/verify_m5.py    # M5.1–M5.5 inkl. M5.3-Dach PASS
python scripts/verify_roof_lod.py  # zusätzliche Dach-/M6-LOD-Abnahme PASS
python scripts/verify_roof_negative.py --negative first  # Negativprobe PASS
python scripts/verify_roof_negative.py --negative eave   # Negativprobe PASS
python scripts/verify_m6.py    # M6 PASS
python scripts/verify_save_store.py  # SaveStore PASS
python scripts/preflight.py    # Repository-PASS
```

`scripts/verify_m5.py` ist **grün** für M5.1 bis M5.5 einschließlich der
M5.3-Dachprüfung; sie ist wieder fester Teil des M5-Gates. Zusätzlich bleibt
`verify_roof_lod.py` als eigene, klar benannte Dach-/LOD-Abnahme bestehen und
bindet die aktuellen M6-Zoomstufen 20/45/100/450 ein. Beide lesen dieselbe
Agentenposition wie die Zeichnung und prüfen Dach- und Akteurpixel direkt aus
den PNGs. Der Kern trennt Bau-Sperre und
Begehbarkeit, sodass eine Person im Haus stehen kann; Ursache und Grenzen
stehen im M5-Beleg.

## Architektur in einem Blick

- **`simcore/`** besitzt den Zustand: Welt, Personen, Arbeit, Rezepte, Wissen,
  Wege, Transport, Persistenz und den kanonischen Hash.
- **`cpp-core/`** baut den C11-Kern als Bibliothek, CLI und Testbinary.
- **`host/`** ist die Raylib-5.5-Präsentation. Sie liest Snapshots, zeichnet
  den 480×270-Puffer skaliert und schickt Commands; Kamera, Auswahl und Layout
  sind Anzeigezustand.
- **`content/`** ist die Quelle für Zahlen, Rezepte, Entdeckungen und
  Startzustand. `scripts/gen_host_content.py` erzeugt daraus die Host-Header.
- **`docs/`** enthält die Verträge, Belege und Entscheidungen. Jede Datei muss
  im [Index](docs/INDEX.md) stehen.

Die Simulation kennt keine Fenstergröße und keine Plattform-API. Ein Tick ist
fest geordnet, der Hash läuft über ganze Zahlen und definierte Festkommawerte;
es gibt keinen globalen Zufall und keinen Wanduhr-Input im kanonischen Zustand.

## Belege statt Behauptungen

- [M5-Beleg](docs/08-validation/m5-evidence.md) — Arbeit, Platzierung, Räume,
  Panels, First/Traufe, Dach-/LOD-Abnahme und Bildmatrix.
- [M6-Kernbeleg](docs/09-planning/bilder/m6-core.json) — Route, 20 Agenten,
  Wear, Transport und Save-Parität.
- [M6-Livebeleg](docs/09-planning/bilder/m6-live.json) — LOD-Zahlen und vier
  Zoom-Bilder.
- [SaveStore-Beleg](docs/09-planning/bilder/save-store-check.json) — drei
  Slots, atomarer Ersatz, Korruption, Abbruch und Menübild.
- [Taskstatus](docs/09-planning/task-status.md) — A0–A8.4, erledigt/offen,
  Blocker und nächste Reihenfolge.
- [Teststrategie](docs/08-validation/testing-strategy.md) — was ein grüner
  Lauf belegt und was nicht.

Visuelle Änderungen brauchen ein Bild aus der Engine. Ein grüner Parser ist
kein Fenster; ein gebauter Host ist noch kein Playtest.

## Entwickeln

Die verbindlichen Arbeitsregeln stehen in [AGENTS.md](AGENTS.md), die
technische Anleitung in [CLAUDE.md](CLAUDE.md). Vor jeder Änderung und vor
jedem Commit muss der Preflight laufen:

```bash
scripts/preflight.ps1
```

Ein Lauf mit `WARN` ist ein Block. Die Dokumentation, Kommentare und Berichte
sind Deutsch; Code-Bezeichner und APIs dürfen Englisch bleiben. Zahlen und
Rezepte gehören nach `content/`, nicht in Prosa.

Das Gate ist zweistufig: CircleCI (`ci/circleci: build-and-test`) und die lokale
Kette. GitHub Actions startet in diesem Repository nicht und ist kein Gate;
Befund, Folgen und Grenzen stehen in [ci-gates.md](docs/08-validation/ci-gates.md).

## Versionierung

| Version | Bedeutung |
|---|---|
| **0.0.1** (aktuell) | Pre-0.1: Desktop-Host, M0–M4, M5 abgenommen, M6, SaveStore belegt; M7 offen |
| **0.1.0** | Vollständiger Loop bis zum ersten Krieg inklusive Schlachten |
| 0.2.0+ | Erst nach 0.1.0 |

Eine Versionsänderung folgt dem erreichten Loop, sie ist keine
Produktentscheidung. Es gibt noch keine Lizenzdatei und kein verteilbares
Release; beides wird vor einer Veröffentlichung als eigenes Paket entschieden.
