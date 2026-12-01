# Roadmap

**Rekonstruktion, kein Versprechen.** Diese Datei erzählt, was in der
Git-Historie tatsächlich passiert ist, und was danach ansteht. Sie erfindet
keine Releases, keine Daten und keine Features.

## Wie die Historie entstand

Das Repository begann am **28.11.2026** und hatte am **01.12.2026** mehr als
330 Commits, Pull Requests bis **#94** und **keinen Tag, kein Release**. Die Zuordnung der
Arbeitsversionen zu Commits steht ausschließlich in der
[Versionierung](versionierung.md); die Commits hier sind der historische
Beleg. Die Tagesmeldungen führt das
[Änderungsprotokoll](../../CHANGELOG.md).

## Historie

| Tag | Was wirklich passierte | Commit |
|---|---|---|
| 28.11.2026 | Planungsbasis, Entscheidungen als Daten, Plattformentscheidungen, Content-Verträge | `eead9ff` |
| 28.11.2026 | M0: Raylib-Gate 0, Fenster und Link stehen | `2e2e461` |
| 28.11.2026 | M1: Host-Sequenz aus `content/` über das C-ABI | `07cd124` |
| 28.11.2026 | M2: 480×270-Puffer, ganzzahlige Skalierung, erste Klicks | `bc509eb` |
| 28.11.2026 | M3: UI-Schale mit Status, Auswahl, Arbeit, Ereignissen | `8a3ba8e` |
| 28.11.2026 | M3.1/M3.2: Grund-UI, Auswahl/Lage mit S1/S2 | `77ee3ee` |
| 28.11.2026 | M3.3/M3.4-Kern: Arbeit, ein fester Bauplatz, physische Ressourcenkette | `cf7994a` |
| 29.11.2026 | M3.4: Bedürfnisse und Wissen sichtbar, S4 | `9e5c5f4` |
| 29.11.2026 | M4: Gelände, Stätten, Weltbild, HUD auf M3.4-Stand | `9fac1ff` |
| 30.11.2026 | M5.0: Live-Host tickt den Kern | `b5a22f1` |
| 30.11.2026 | M5.1–M5.5: Arbeit am Klick, freie Platzierung, Räume, Dächer, Panels | `8fe54ce` |
| 30.11.2026 | M6: Route, 20 Agenten, Verschleiß, Transport, LOD | `a0afd68` |
| 30.11.2026 | Desktop-SaveStore: drei Plätze, atomarer Ersatz, Menü | `48cfed4` |
| 30.11.2026 | First und Traufe im Dachbild, negative Probe | `f4a5ddb` |
| 30.11.2026 | Territorialer Tagesertrag, Besatzung bleibt kein Spielende | `ff3c63a` |
| 01.12.2026 | Schmiede im Bauweg, Eisen schmelzen | `29e2e0d` |
| 01.12.2026 | RTS-Restpunkte, Draw-Parität auf Windows (#84) | `c183f00` |
| 01.12.2026 | `legacy/` versioniert, sechs Doku-Stellen korrigiert (#85) | `0f221c1` |
| 01.12.2026 | Raylib 5.5 aus Quellen, acht UX-Reisen ohne Fehler (#86) | `0473dcc` |

Die Versionsnummern zu diesen Commits stehen ausschließlich in der
[Versionierung](versionierung.md); diese Tabelle ist keine zweite
Versionshistorie.

Was in dieser Historie **nicht** steht: kein Release, kein Android-Build, kein
Browser-Build, keine Lizenz. Defold liegt als Archiv unter `legacy/defold/`
(D-79), nicht als aktiver Host. Der UX-Playtest ist ein Skript gegen die echten
Host-Handler, kein menschlicher Test; die Grenze steht in
[ux-playtest](../08-validation/ux-playtest.md).

## Bis 0.1.0

Die Reihenfolge folgt dem [0.1.0-Vertrag](versionierung.md) und dem
[Taskstatus](../09-planning/task-status.md). **Kein Datum, keine Zusage.** Ein
Meilenstein ist fertig, wenn ein Beleg existiert, nicht wenn er hier steht.
Die Versionsnummern der Schritte stehen in der
[Versionierung](versionierung.md).

| Schritt | Meilenstein | Zustand | Bedingung |
|---|---|---|---|
| 1 | Siedlungs-Lebenszyklus | geplant | Altern, Geburt, Haushalte, Alterstod als Tagesregel; Identität überlebt Save |
| 2 | Progressions-Loop | geplant | Können → Beruf → Rezept → Produktion → Wachstum; kein Forschungsbaum |
| 3 | Weltvorlauf vor dem Start | teilweise vorhanden | Regionen, Mächte, Kriege, Karawanen über Jahre; Host bindet den Lauf vor der ersten Siedlung ein |
| 4 | Kausale Emergenz im Lauf | teilweise vorhanden | jedes Ereignis mit Ursache im Log; keine Timer-Events; Replay bleibt gleich |
| 5 | UI/UX-Gate | offen | Onboarding, Lesbarkeit, Eingabeparität, menschlicher Playtest mit mindestens drei Erstspielern |
| 6 | vollständiger erster Loop (0.1.0) | geplant | alle Bedingungen des [0.1.0-Vertrags](versionierung.md): Lebenszyklus, Progression, Weltvorlauf, kausale Emergenz, UI/UX |

M7 (Armee, Formation, Versorgung, erste Schlacht) ist **nicht** Teil von 0.1.0.
Es bleibt der nächste Meilenstein danach; der
[Taskstatus](../09-planning/task-status.md) führt es als post-MVP.

Der Weltvorlauf ist kein leeres Blatt: `simcore_longterm_run` rechnet heute
100 bis 100.000 Jahre auf Regionsebene, mit Umweltlagen, Kriegen, Karawanen und
einer verketteten Jahresbilanz ([Langzeit-Welt](../05-simulation/longterm-world.md)).
Was fehlt, ist der verbindliche Host-Einbau vor der ersten Siedlung und die
Erzählbarkeit der Ursachen im Spiel. Die Emergenz ist ebenfalls vorbereitet:
Druck, Überfall und Weltlagen hängen an Zustand und Seed, nicht an einem
Timer — aber ein Ereignis-Log mit Ursache und ein Replay-Beleg für den
Siedlungs-Loop fehlen noch.

Die aktuelle Arbeitsversion steht in `VERSION`; Pre-0.1. 0.1.0 ist die erste
Minor-Marke und ein Vertrag, kein Termin.
