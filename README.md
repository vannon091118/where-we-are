<p align="center">
  <img src="docs/media/banner.png" alt="Banner: WHERE WE ARE — Pixelart-Siedlung mit fünf Bewohnern und dem Satz: Eine Siedlung ohne Ziel." width="100%">
</p>

# where we are

> Eine Siedlung ohne Ziel. Sie endet, wenn kein Bewohner mehr lebt.
> Bis dahin sammelst du Beeren.

Fünf Leute, ein Vorrat, ein paar Stätten — und kein Pflug. Du setzt Räume,
Prioritäten und Ansprüche. Du führst nicht die Hand, die den Ast schleppt.
Genau darum geht es hier.

**Pre-0.1. Kein Release, kein Installer, kein Wunschzettel.** Die aktuelle
Arbeitsversion steht in [VERSION](VERSION). Wer eine Feature-Liste zum Abhaken
sucht, ist hier falsch.

## Die Idee

Die Welt war vor dir da. Sechzig Jahre Vorgeschichte, zwölf Regionen, drei
Mächte, Karawanen und alte Rechnungen: Das läuft weiter, egal ob du hinsiehst.
Deine Siedlung ist ein kleiner Fleck darin, kein Zentrum der Schöpfung. Die
Kamera ändert nichts am Zustand — auch nicht, wenn du sie wegdrehst.

Du steuerst indirekt. Ein Klick auf eine Person und eine Stätte weist Arbeit zu;
was danach passiert, entscheidet die Person mit ihrem Hunger, ihrer Erholung
und dem, was tatsächlich im Lager liegt. Kein Teleportieren von Gütern. Keine
Ressource ohne Buchung. Keine Erkenntnis ohne Arbeit.

**Kein Forschungsbaum.** Wissen ist ein gemeinsamer Pool je Domäne und wächst
nur durch echte Arbeitstakte. Am Tageswechsel würfelt der Kern, ob daraus eine
Erkenntnis wird. Selbst dann heißt Erkenntnis nicht Können: Ohne Werkzeug,
Material und einen Ort, an dem es passiert, bleibt das Rezept gesperrt.

## Was du tust

- **Räume setzen.** Wohnraum, Acker, Werkstatt, Lager, Weg — dazu die Schmiede
  als eigene Stätte. Feste Grundrisse, echte Kosten aus dem Vorrat, Dächer, die
  im weiten Blick den Innenraum verdecken.
- **Arbeit zuweisen.** Person wählen, Stätte wählen, Rezept wählen. Wer keine
  Arbeit hat, steht herum und mehrt nichts.
- **Wissen erzeugen.** Jeder Arbeitszyklus schreibt in den Pool seiner Domäne.
  Der Tageswurf entscheidet, ob eine Erkenntnis fällt.
- **Ansprüche stellen.** Eine Nachbarregion kostet Bruchstein, bringt täglich
  einen Rohstoff und kostet eine Ration. Mehr Grenze heißt mehr Nachbarn.
- **Wache halten.** Ein Verband steht ab Tag 3 am Kartenrand; los zieht er erst,
  wenn du Land hältst. Jede Wache hält einen Angreifer ab. Wer keine Wache
  stellt, verliert Leute.
- **Speichern.** Drei Plätze, atomar geschrieben. Im Desktop-Host mit F5, in
  der Vorschau über „Stände“.

## Was schiefgeht

Ein leerer Vorrat ist kein Spielende, sondern eine Treppe: knapp, Hunger,
Schwäche, Sterben. Erst wenn die Tagesration an zwei Tagen nicht gedeckt war —
nicht zwingend an aufeinanderfolgenden —, stirbt, wer am Anschlag steht.

Zuwanderung kostet eine Ration und einen Platz. Wer überzieht, bekommt
Expansionsdruck von außen; wer stehen bleibt, bekommt Stagnationsdruck und
teurere Ansprüche. Eroberung ist Besatzung, kein Game-Over. Das einzige Ende
ist eine Siedlung ohne Bewohner.

Es gibt keinen Sieg, keinen Zieltag und keinen Fortschrittsbalken, der dich
tröstet. Der Tag zählt einfach weiter.

## Wie es aussieht

Reduziertes Pixelart, 32 Farben, Licht aus Nordwesten, harte Kanten. Die Region
ist 128 × 80 Felder groß. Zwischen 20 % und 450 % siehst du entweder die ganze
Region oder einzelne Erdschollen; skaliert wird ganzzahlig, nicht weichgezeichnet.
Dächer sind Baukörper, keine Dekoration: im Desktop-Host decken sie bis 55 %
Zoom, in der eingefrorenen Vorschau bis 75 %; darüber tritt der Innenraum
hervor.

Die Bilder hier stammen aus der eingefrorenen Browser-Vorschau — nicht aus
einem veröffentlichten Build. Der Desktop-Host zeigt dieselbe Simulation mit
eigener Oberfläche.

## Stand

**Pre-0.1. Kein Release, kein Tag, keine Lizenz.** Arbeitsversion 0.0.17; sie
steht in [VERSION](VERSION).

Die Simulation läuft; der Desktop-Host ist auf Windows belegt, die
Browser-Vorschau ist eingefroren. Nicht gebaut: Armee, Formation, Versorgung
und Begegnung; Android- und Browser-Build; Lizenz; Release-Artefakt. Details,
Testzahlen und Grenzen stehen in [Technik](docs/12-projekt/technik.md).

Am 01.12.2026 lief der Sammellauf mit 13 automatischen UX-Reisen gegen den
Desktop-Host: 13 Reisen, 0 Fehler. Das ist ein Skript gegen die echten
Host-Handler, kein
Mensch am Bildschirm; die Grenze steht im
[UX-Playtest](docs/08-validation/ux-playtest.md). Ein echter Playtest bleibt
offen.

Der Kern baut im Prueflauf, 377 Tests laufen durch, Preflight meldet PASS;
verbindliches Gate ist die lokale Kette `make gate`, der `pre-commit`-Hook
erzwingt Preflight. CircleCI bleibt der externe Status, die
GitHub-Actions-Laeufe sind keines. Die
Der Kern baut im Prueflauf, 379 Tests laufen durch, Preflight meldet PASS;
verbindliches Gate ist CircleCI, die GitHub-Actions-Laeufe sind keines. Die
Arbeit laeuft ueber die Agent-Factory in `.agents_factory`: Rollen lesen und
pruefen, der Main-Agent setzt um, jeder Zyklus endet mit einem Destillat. Der
aktuelle Zyklusstand steht in [AGENTS.md](AGENTS.md), die Mechanik in
[.agents_factory/README.txt](.agents_factory/README.txt).

Die Versionskette ist aus der Commit-Historie rekonstruiert und an Hashes
gebunden; sie behauptet keine Releases. Historie und 0.1.0-Vertrag stehen in
der [Versionierung](docs/12-projekt/versionierung.md).

## Bilder

![Siedlung an Tag 2: fünf Bewohner, 37,6 im Lager, fünf ohne Arbeit](docs/media/gameplay-siedlung.png)

*Tag 2. Fünf Bewohner, 37,6 im Lager, fünf ohne Arbeit. Das ist kein Menü, das
ist der Anfang.*

![Weltkarte mit zwölf Regionen und drei Mächten](docs/media/gameplay-weltkarte.png)

*Weltkarte: zwölf Regionen, drei Mächte, sechzig Jahre Vorgeschichte. Deine
Siedlung ist eine Region unter zwölf — nicht die Mitte der Welt.*

![Bauansicht mit fertigem Wohnraum, Werkzeugleiste und Lagerstand](docs/media/gameplay-bau.png)

*Wohnraum steht: 4 Ast, 3 Bruchstein. Der Hunger läuft weiter, während du
baust.*

![Nahaufnahme bei 450 Prozent: Figuren, Bodenstruktur und Schatten](docs/media/gameplay-nah.png)

*450 %: Figuren, Bodenstruktur, Schatten. Mehr Pixel, weniger Ausreden.*

## Selbst reingucken

Es gibt keinen Download und keinen Steam-Knopf. Wie du den Kern baust, den
Desktop-Host unter Windows startest oder die Browser-Vorschau lokal öffnest,
steht in [Technik](docs/12-projekt/technik.md). Erwarte keinen Installer.

## Dokumentation

- [Spielvision](docs/01-vision/game-vision.md) — was das Ding werden soll.
- [Start und Überleben](docs/02-gameplay/start-slice.md) — fünf Leute, Ration,
  Hunger, Zuwanderung, kein Spielende.
- [Bauen und Räume](docs/02-gameplay/building-and-rooms.md) — Raster, Kosten,
  Dächer, Begehbarkeit.
- [Sicherheit und Konflikt](docs/02-gameplay/security-and-conflict.md) — Druck,
  Überfall, Wache, Besatzung.
- [Roadmap](docs/12-projekt/roadmap.md) — was tatsächlich passiert ist und was
  bis 0.1.0 ansteht.
- [Versionierung](docs/12-projekt/versionierung.md) — warum die
  Arbeitsversionen keine Releases sind und was 0.1.0 bedeutet.
- [Änderungsprotokoll](CHANGELOG.md) — Einträge nach Arbeitsversion statt
  Marketing.
- [Technik](docs/12-projekt/technik.md) — Architektur, Bau, Prüfungen, Grenzen.
- [Dokumentationsindex](docs/INDEX.md) — der Kanon, jede Datei registriert.

Die verbindlichen Arbeitsregeln stehen in [AGENTS.md](AGENTS.md), die
technische Anleitung in [CLAUDE.md](CLAUDE.md). Zahlen, Rezepte und Pools
stehen in `content/`; widerspricht ein Satz dort den JSON-Dateien, ist der Satz
falsch.

## Lizenz

Keine. Es gibt keine Lizenzdatei, kein Release und kein Artefakt zum
Weitergeben. Wer jetzt forkt, macht das auf eigenes Risiko.
