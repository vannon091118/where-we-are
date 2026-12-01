# Versionierung

## Was die Nummern sind

`0.0.1-pre` bis `0.0.17` sind **rückwirkend aus der Commit-Historie vergebene
Arbeitsversionen**. Keine davon ist ein Release, ein Git-Tag oder ein
verteilbares Artefakt. Die Nummern sind an Commits gebunden, monoton vergeben
und werden nicht wiederverwendet. `VERSION` trägt den aktuellen Stand; die
Tabelle unten ist die einzige Versionshistorie.

Die Einordnung folgt SemVer nur im Rahmen von 0.x: Dort darf sich alles ändern,
die öffentliche Schnittstelle gilt nicht als stabil
([SemVer 2.0.0, Regel 4](https://semver.org/spec/v2.0.0.html)). Die
Pre-Release-Syntax `0.0.1-pre` ist hier der Initialstand vor der ersten
nummerierten Arbeitsversion; sie ist kein veröffentlichter Pre-Release.

## Regeln

1. **`VERSION` ist die laufende Quelle.** Die Versionsgeschichte steht in der
   Tabelle unten, die Tagesmeldungen im [Änderungsprotokoll](../../CHANGELOG.md).
2. **Eine Nummer gehört zu genau einem Commit.** Die Tabelle nennt Hash und
   Datum. Eine Nummer wird nie für anderen Inhalt wiederverwendet.
3. **Keine Release-Behauptung.** Es gibt keinen Tag und kein Artefakt. Die
   Nummern beschreiben Arbeitsstände, keine Auslieferungen.
4. **Eine Erhöhung braucht einen belegten Meilenstein.** Ein grüner Parser,
   ein hübscher Screenshot oder ein guter Vorsatz reicht nicht.
5. **0.1.0 ist die erste Minor-Marke** — und ein Vertrag, kein Datum. Was sie
   verlangt, steht unten und in der [Roadmap](roadmap.md).
6. **Rückwirkend heißt nicht umgeschrieben.** Die Commit-Historie bleibt
   unangetastet; nachträglich gesetzte Tags gibt es nicht. Wer die Kette prüfen
   will, liest `git log <hash>`.

## Kette

| Version | Datum | Commit | Meilenstein |
|---|---|---|---|
| `0.0.1-pre` | 2026-11-28 | `eead9ff` | Planungsbasis, Init |
| `0.0.1` | 2026-11-28 | `2e2e461` | M0 — Raylib-Gate 0, Fenster steht |
| `0.0.2` | 2026-11-28 | `07cd124` | M1 — Host-Sequenz über das C-ABI |
| `0.0.3` | 2026-11-28 | `bc509eb` | M2 — 480×270-Puffer, erste Bedienung |
| `0.0.4` | 2026-11-28 | `8a3ba8e` | M3 — UI-Schale aus Kern-Views |
| `0.0.5` | 2026-11-28 | `77ee3ee` | M3.1/M3.2 — Grund-UI, Auswahl, S1/S2 |
| `0.0.6` | 2026-11-28 | `cf7994a` | M3.3/M3.4-Kern — Arbeit, Bauen, physische Ressourcenkette |
| `0.0.7` | 2026-11-29 | `9e5c5f4` | M3.4 — Bedürfnisse und Wissen sichtbar (S4) |
| `0.0.8` | 2026-11-29 | `9fac1ff` | M4 — visuelle Systeme auf M3.4-Stand |
| `0.0.9` | 2026-11-30 | `b5a22f1` | M5.0 — Live-Host tickt den Kern |
| `0.0.10` | 2026-11-30 | `8fe54ce` | M5.1–M5.5 — Arbeit, Bau, Räume, Panels, HUD |
| `0.0.11` | 2026-11-30 | `a0afd68` | M6 — Route, Agenten, Verschleiß, Transport, LOD |
| `0.0.12` | 2026-11-30 | `48cfed4` | Desktop-SaveStore mit drei Plätzen |
| `0.0.13` | 2026-11-30 | `f4a5ddb` | First- und Traufenkonstruktion |
| `0.0.14` | 2026-11-30 | `ff3c63a` | Territorialer Tagesertrag |
| `0.0.15` | 2026-12-01 | `29e2e0d` | Schmiede im Bauweg, Eisen schmelzen |
| `0.0.16` | 2026-12-01 | `c183f00` | RTS-Restpunkte, Draw-Parität |
| `0.0.17` | 2026-12-01 | `0473dcc` | Raylib aus Quellen, UX-Playtest (8 Reisen) |

**Geplant; Weltvorlauf und Emergenz sind teilweise vorbereitet:**

| Version | Meilenstein | Zustand |
|---|---|---|
| `0.0.18` | Siedlungs-Lebenszyklus: Altern, Geburt, Haushalte, Alterstod als Tagesregel | geplant |
| `0.0.19` | Progressions-Loop: Können → Beruf → Rezept → Produktion → Siedlungswachstum | geplant |
| `0.0.20` | Weltvorlauf vor dem Start: Regionen, Mächte, Kriege, Karawanen über Jahre | teilweise vorhanden |
| `0.0.21` | Kausale Emergenz im Lauf: Ereignis-Log mit Ursache, keine Timer-Events | teilweise vorhanden |
| `0.0.22` | UI/UX-Gate: Onboarding, Lesbarkeit, Eingabeparität, menschlicher Playtest | offen |
| `0.1.0` | vollständiger erster Loop; Vertrag unten | geplant |

## Der 0.1.0-Vertrag

0.1.0 ist der **erste vollständige Loop der Siedlung und der simulierten Welt**,
nicht „M7 ist fertig“. Alle fünf Bedingungen brauchen einen Beleg:

1. **Lebenszyklus.** Personen altern, werden geboren, sterben, wandern ein und
   aus; Haushalte und Identitäten überleben Save und Kamera. Kein Teleportieren,
   kein Nachwachsen aus dem Nichts.
2. **Progression.** Arbeit erzeugt Können, Können erzeugt Berufe, Berufe und
   Erkenntnisse erzeugen Rezepte und Produktionsketten; die Siedlung wächst
   daraus, nicht aus einem Forschungsbalken.
3. **Welt vor dem Start.** Der Host simuliert vor der ersten Siedlung eine
   Weltgeschichte mit Regionen, Mächten, Bevölkerung, Besitz, Karawanen und
   Kriegen — deterministisch aus Seed und Jahr, wie in der
   [Langzeit-Welt](../05-simulation/longterm-world.md) beschrieben.
4. **Kausale Emergenz.** Ereignisse entstehen aus Zustand und Entscheidungen,
   nicht aus einem Timer. Jedes Ereignis trägt seine Ursache im Log; derselbe
   Seed und dieselbe Folge ergeben dieselbe Geschichte, verschiedene Seeds
   verschiedene Geschichten.
5. **UI/UX.** Ein Mensch findet ohne fremde Hilfe in den ersten Loop: interaktives
   Onboarding, lesbare Panels und Fehlermeldungen, Maus- und Tastaturparität,
   sichtbarer Fokus, keine Entwickler-Hashes in der Spiel-UI, ein protokollierter
   Playtest mit mindestens drei externen Erstspielern, die den Loop ohne Hilfe
   erreichen.

M7 (Armee, Formation, Versorgung, erste Schlacht) ist **nicht** Teil dieses
Vertrags. Es bleibt der nächste Meilenstein nach 0.1.0; der
[Taskstatus](../09-planning/task-status.md) führt es als post-MVP.

**Kein Datum.** 0.1.0 ist erreicht, wenn die Belege existieren. Wer ein Datum
braucht, bekommt Commit-Hashes; das ist ehrlicher als eine Roadmap-Lüge.

## UI/UX-Gate (0.0.22)

Die Abnahme ist prüfbar, nicht Geschmack:

- **Onboarding:** interaktiv, im Spielertempo, überspringbar; ein Neustart ist
  in höchstens zwei Klicks erreichbar; der erste Loop ist ohne fremde Hilfe in
  zehn Minuten erreichbar.
- **Lesbarkeit:** Textkontrast mindestens 4,5:1, große Schrift 3:1,
  Panelgrenzen 3:1, 200-%-Skalierung ohne Informationsverlust, keine Information
  nur über Farbe.
- **Fehler:** Meldung an der Quelle, Klartext, Problem plus Lösung; blockierte
  Aktionen sind vor dem Klick erkennbar.
- **Eingabe:** jede UI-Fläche mit derselben Methode erreichbar wie das Spiel;
  ein Durchlauf nur mit Tastatur und einer nur mit Maus; Fokus sichtbar;
  Belegungen gespeichert.
- **Playtest:** mindestens drei externe Erstspieler, Think-aloud; alle
  erreichen die erste fertige Struktur ohne Hilfe; Fehlerfälle werden richtig
  interpretiert; ein Regressionslauf mit neuen Testern.

Der vorhandene [UX-Playtest](../08-validation/ux-playtest.md) prüft acht
Aktionen gegen den Host, aber keine echten Tastendrücke und keinen Menschen.
Er ist die halbe Miete, nicht das Gate.
