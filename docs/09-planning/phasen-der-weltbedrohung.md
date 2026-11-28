# Phasen der Weltbedrohung

Die Kette von der Siedlung zum Weltgeschehen. Jede Phase ist spielbar, bevor die
nächste beginnt; keine erzwingt einen Umbau der vorherigen. Regeln stehen in
[`docs/02-gameplay/security-and-conflict.md`](../02-gameplay/security-and-conflict.md),
das Weltmodell in [`docs/03-world/world-model.md`](../03-world/world-model.md).

| Phase | Inhalt | Stand |
|---|---|---|
| 1 — Siedlung überlebt | Bürger zugewiesen, Hunger frisst Lager, Tod ist permanent | **fertig** (Zyklus 32): `world_kill_citizens`, dieselbe Bilanz wie der Hunger |
| 2 — Weltkarte bekommt einen Akteur | Fremd-Fraktion als Kern-Datenpunkt, Zug ab Tag 3, Ankunft tötet Y, Wachen halten ab | **fertig** (Zyklus 32): `simcore_get_threat`, `SET_WATCH`, Belegbild `batch10-1-ueberfall.png` |
| 3 — Diplomatie als Alternative | Anschluss per Befehl, Tribut aus dem Lager, kein Toter, ein Aufschub | **fertig** (Zyklus 33): `MAKE_PEACE`, `simcore_make_peace`, Belege `batch11-1-*` |
| 4 — Territorial-Ressourcen | jede Region liefert täglich eine Ressource, die der Heimat fehlt | offen |
| 5 — Kampfmechanik | Schlachtfeld als temporärer Zustand, Schützen gegen Einheiten in Echtzeit | offen; ersetzt die Zahl am Ankunftstag |
| 6 — Zeitalter | Rezeptbaum Stein → Eisen → Stahl → Elektronik → autonom | offen; nur mehr Content im bestehenden Rezeptsystem |
| 7 — Multi-Fraktion | mehrere gleichzeitige Akteure als System | offen; bis dahin genau ein Feind |

## Was Phase 3 im Kern ist

- **Befehl:** `SIMCORE_CMD_MAKE_PEACE` (Kommandozeile `peace`, Inhalt
  `ereignis-anschluss`). Geprüft werden Zug, Lager und Vorrat; gebucht wird der
  Tribut aus dem Lager.
- **Preis:** `30 + 10 × (Welle − 1)` Steine. Zu wenig Vorrat ⇒
  `SIMCORE_ERR_INSUFFICIENT_RESOURCE` (-6), kein Tribut, keine Schuld.
- **Zustände der Karte:** `neutral` (0), `marschiert` (1), `angekommen` (2),
  `abgewehrt` (3), `angeschlossen` (4). Der Anschluss zeigt den Zug an seinem
  Rand, ohne Weg und ohne Verluste.
- **Dauer:** eine Welle. Die nächste bricht zum regulären Termin auf, stärker und
  teurer.
- **Save:** Wehr- und Friedensblock, Version 12, 20 Byte (`archers`, `peace_wave`,
  `tribute`, Kennung `RAID`). Der Block fehlt ohne Buchung.
- **Sicht:** der Token zeichnet einen gefüllten Kreis mit der Zahl Y (bzw. ✓) und
  bleibt in Bildpunkten konstant groß; die oberste Zoomstufe ist 450 %.

## Belege

| Bild | Was es zeigt |
|---|---|
| `bilder/batch11-1-vorher.png` | Sicht 300 %: Zug unterwegs, oranger Ring mit „4“, gestrichelter Weg, Lage-Satz mit Preis, Knopf „Anschluss kaufen (30 Steine)“ |
| `bilder/batch11-2-nachher.png` | Sicht 300 %, nach dem Befehl: blauer Ring mit ✓, kein Weg, Lage-Satz mit 30 Steine Tribut, Knopf verschwunden |
| `bilder/batch11-3-nah.png` | Sicht 450 %: derselbe Token, unverändert 60 px breit und lesbar |
| `bilder/batch10-1-ueberfall.png` | Sicht 80 % (Zyklus 32): Token, Weg und Lage-Zeile vor dem Anschluss |

Alle Bilder sind 1280 × 800 und stammen aus der laufenden Vorschau mit Seed
20261128; die Zahlen im Lage-Satz sind die Zahlen des Kerns.
