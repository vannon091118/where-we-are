# Änderungsprotokoll

**Kein Release, kein Tag, kein Artefakt.** Die Überschriften nennen die
Arbeitsversion; Datum, Commit und Reihenfolge stehen ausschließlich in der
[Versionierung](docs/12-projekt/versionierung.md). Die Nummern behaupten keine
Auslieferung und werden nicht wiederverwendet. Das Format ist an
[Keep a Changelog](https://keepachangelog.com/en/2.0.0/) angelehnt, die
Tagesmeldungen sind kuratiert, kein `git log`-Dump.

Ausführliche technische Meldungen: [29.–30.11.2026](docs/changelog/2026-11-29-bis-30.md),
[Zyklen 21–41](docs/changelog/2026-11-28-zyklen-21-41.md),
[Zyklen 4–20](docs/changelog/2026-11-28-zyklen-4-bis-20.md).

## [0.0.17] — Raylib aus Quellen, UX-Playtest

- **Raylib 5.5** wird aus dem gepinnten Quellbaum gebaut und statisch gelinkt;
  der Host-Build bleibt bei gleichem Pin unverändert (#86).
- **UX-Playtest:** acht Nutzerreisen gegen den echten Host, 0 Fehler, 18
  Belegdateien neu gerendert und zurückgestellt; Report in
  `build/ux-playtest/report.json` ([Beleg](docs/08-validation/ux-playtest.md)).
- **Grenze:** keine echten Tastendrücke, kein Pixel-Vergleich, kein Mensch am
  Bildschirm. Ein echter Playtest bleibt offen.
- **Doku:** `legacy/` ist versioniert, sechs Doku-Stellen korrigiert (#85).

## [0.0.16] — RTS-Restpunkte, Draw-Parität

- RTS-Restpunkte vollständig, Draw-Parität auf Windows geprüft (#84).

## [0.0.15] — Schmiede

- Die Schmiede entsteht im Bauweg und schmilzt Eisen im Kern; Bauplatz und
  Rezept laufen über dieselben Commands (#78).

## [0.0.14] — Territorialer Ertrag

- Jede eigene Region außer der Heimat liefert täglich den Rohstoff, den die
  Heimat nicht selbst nachzieht; die Ration derselben Region bleibt gebucht
  (#77).

## [0.0.13] — First und Traufe

- Satteldach für Wohnung und Werkstatt, Pultdach für das Lager; Flächen und
  negative Probe belegen die Konstruktion (#68).

## [0.0.12] — Desktop-SaveStore

- Drei Plätze, Temp-Datei plus atomarer Ersatz, Korruptions- und Abbruchtest,
  Menü mit F5; Hash-Roundtrip belegt (#67).

## [0.0.11] — M6

- Route, 20 Agentenpositionen, vier Verschleißstufen, Trägerkapazität,
  Cargo-Save und LOD; Host-Hash `d43fac48…`.

## [0.0.10] — M5.1–M5.5

- Arbeit am Weltklick, freie Platzierung, sichtbare und anklickbare Räume,
  Panels, HUD und Inspektor; Bildmatrix in drei Auflösungen.

## [0.0.9] — M5.0

- Der Live-Host tickt den Kern; Kamera, Zoom und Auswahl ändern den Hash nicht.

## [0.0.8] — M4

- Gelände, Stätten und Weltbild aus dem Kern, auf den M3.4-Stand portiert;
  Host- und CLI-Hashes identisch.

## [0.0.7] — M3.4

- Bedürfnisse und Wissen aus echten Kern-Views; S4 mit Arbeit an Busch, Baum
  und Stein, 4.490 Ticks, Erkenntnis „Verzimmerter Schacht“.

## [0.0.6] — M3.3/M3.4-Kern

- Arbeit und ein fester Bauplatz; physische Ressourcenkette mit Werkzeug und
  Rezept.

## [0.0.5] — M3.1/M3.2

- Grund-UI, Auswahl von Figur, Stätte und Raum, S1/S2 als echte
  Command-Sequenzen.

## [0.0.4] — M3

- UI-Schale: Status, Auswahl, Arbeit und Ereignisse aus Kern-Views.

## [0.0.3] — M2

- 480×270-Renderpuffer, ganzzahlige Letterbox und erste Klickfolge.

## [0.0.2] — M1

- Feste Host-Sequenz aus `content/` über das C-ABI; Host- und CLI-Hash gleich.

## [0.0.1] — M0

- Raylib-Gate 0: Fenster, Link gegen den Kern, PNG und `run.json`.

## [0.0.1-pre] — Init

- Planungsbasis, Entscheidungen als Daten, Content-Verträge und die gemeinsame
  Plattformarchitektur.

## Versionshistorie

Die vollständige, an Commits gebundene Kette und den 0.1.0-Vertrag führt die
[Versionierung](docs/12-projekt/versionierung.md). Es gab keinen Release, keinen
Tag und kein verteilbares Artefakt. Die [Roadmap](docs/12-projekt/roadmap.md)
nennt die nächsten Meilensteine ohne Termin.
