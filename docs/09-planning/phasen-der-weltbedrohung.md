# Phasen der Weltbedrohung

Die Kette von der Siedlung zum Weltgeschehen. Jede Phase ist spielbar, bevor die
nächste beginnt; keine erzwingt einen Umbau der vorherigen. Regeln stehen in
[`docs/02-gameplay/security-and-conflict.md`](../02-gameplay/security-and-conflict.md),
das Weltmodell in [`docs/03-world/world-model.md`](../03-world/world-model.md).

| Phase | Inhalt | Stand |
|---|---|---|
| 1 — Siedlung überlebt | Bürger zugewiesen, Hunger frisst Lager, Tod ist permanent | **fertig** (Zyklus 32): `world_kill_citizens`, dieselbe Bilanz wie der Hunger |
| 2 — Weltkarte bekommt einen Akteur | Fremd-Fraktion als Kern-Datenpunkt, Zug ab Tag 3, Ankunft tötet Y, Wachen halten ab | **fertig** (Zyklus 32): `simcore_get_threat`, `SET_WATCH`, Belegbild `batch10-1-ueberfall.png` |
| 3 — Diplomatie als Alternative | Anschluss per Befehl, Tribut aus dem Lager, kein Toter, ein Aufschub | **fertig** (Zyklus 33); alle fünf Zustände belegt in Zyklus 34 (`batch12-1` … `batch12-5`) |
| 4 — Territorial-Ressourcen | jede Region liefert täglich eine Ressource, die der Heimat fehlt | **fertig**: `world_region_yield_at_day`, `simcore_get_territory`; Beleg: `claim 3` → 3,0 Eisenerz je Tag |
| 5 — Kampfmechanik | Schlachtfeld als temporärer Zustand, Schützen gegen Einheiten in Echtzeit | offen; ersetzt die Zahl am Ankunftstag |
| 6 — Zeitalter | Rezeptbaum Stein → Eisen → Stahl → Elektronik → autonom | offen; nur mehr Content im bestehenden Rezeptsystem |
| 7 — Multi-Fraktion | mehrere gleichzeitige Akteure als System | offen; bis dahin genau ein Feind |

## Was Phase 4 im Kern ist

- **Regel:** `world_region_yield_at_day` läuft im Tageswechsel nach dem Ertrag der Stätten und vor der Arbeitssuche. Jede eigene Region außer der Heimat legt den Rohstoff ins Lager, den die Heimat nicht selbst nachzieht: Holz, Stein und Nahrung decken die eigenen Stätten (Ast, Bruchstein, Beere), Erz wächst nicht nach. `2 + Wert / 20` Lagereinheiten, ohne Wurf.
- **Lesart:** `simcore_get_territory_count` und `simcore_get_territory` nennen je Region Rohstoff und Menge; der Snapshot reicht beides durch, die Lage summiert nur.
- **Gegenleistung:** Die Ration derselben Region bleibt gebucht (`supply_milli`), der Ertrag ist ihr Preis. Die Heimat liefert nichts, weil ihre Stätten selbst erzeugen.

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
- **Save:** Wehr- und Friedensblock ab Version 12, 20 Byte (`archers`, `peace_wave`,
  `tribute`, Kennung `RAID`). Der Block fehlt ohne Buchung.
- **Sicht:** der Token zeichnet einen gefüllten Kreis mit einer Glyphe und bleibt
  in Bildpunkten konstant groß (60 px Durchmesser); die oberste Zoomstufe ist
  450 %.
- **Bedienung:** zwei Knöpfe im Kartenfuß, beide nur solange der Zug läuft:
  `Wache halten (N)` schickt `watch N` und der zweite Klick zieht die Wachen
  wieder ab; `Anschluss kaufen (N Steine)` schickt `peace`.

## Die fünf Zustände

Jeder Zustand hat Farbe, Ringstil, Glyphe und einen eigenen Satz — die Karte
allein verwechselt keinen mit dem anderen, die Lage-Zeile nennt Zahl und Namen.
Alle Bilder entstehen aus einem echten Lauf mit Seed 20261128 bei **450 %**
(engste Stufe), 1280 × 800; der Kernwert steht jeweils dabei.

| Zustand | Wert | Token (Farbe · Ring · Glyphe) | Lage-Satz (gekürzt) | Bild |
|---|---|---|---|---|
| `neutral` | 0 | violett · gepunktet · Zahl 4 | „Kein Zug unterwegs: Hafen steht in Aschenfeld, 3 Tagesmärsche entfernt. Der Anschluss wird 30 Steine kosten.“ | [`bilder/batch12-1-neutral.png`](bilder/batch12-1-neutral.png) |
| `marschiert` | 1 | orange · durchgezogen · Zahl 4 · gestrichelter Weg zur Heimat | „Überfall unterwegs … Ankunft an Tag 6. 4 Bürger ohne Wache, 0 Wachen halten 0 ab. Anschluss kostet 30 Steine.“ | [`bilder/batch12-2-marschiert.png`](bilder/batch12-2-marschiert.png) |
| `angeschlossen` | 4 | blau · durchgezogen · gezahlter Tribut 30 | „Angeschlossen: 30 Steine Tribut gezahlt, der Zug ist umgekehrt und fordert nichts. Der Frieden gilt eine Welle.“ | [`bilder/batch12-3-angeschlossen.png`](bilder/batch12-3-angeschlossen.png) |
| `angekommen` | 2 | rot · dick · ✖ | „Überfall angekommen: 4 Bürger getötet, 0 Wachen haben gehalten. Kein Tribut gezahlt — der Anschluss hätte 30 Steine gekostet.“ | [`bilder/batch12-4-angekommen.png`](bilder/batch12-4-angekommen.png) |
| `abgewehrt` | 3 | grün · durchgezogen · ✓ | „Überfall abgewehrt: 4 Wachen hielten 4 Angreifer auf. Kein Tribut gezahlt — der Anschluss hätte 30 Steine gekostet.“ | [`bilder/batch12-5-abgewehrt.png`](bilder/batch12-5-abgewehrt.png) |

So entstehen die Zustände im Spiel: `neutral` ist der Start (Tag 1, kein
Anspruch), `marschiert` folgt auf einen Anspruch ab Tag 3, `angeschlossen` auf
`Anschluss kaufen`, `angekommen` lässt den Zug mit 0 Wachen ankommen,
`abgewehrt` mit `Wache halten (4)` vor der Ankunft. Die Bilder der Vorfassung
(`batch11-1-vorher.png`, `batch11-2-nachher.png`, `batch11-3-nah.png`,
`batch10-1-ueberfall.png`) bleiben als Verlauf liegen; der Glyphenwechsel beim
Anschluss (vorher ✓, jetzt die gezahlte Summe) ist dort noch der alte Stand.
