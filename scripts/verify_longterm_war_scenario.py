#!/usr/bin/env python3
"""Prüft den vollständigen Extrem-/Kriegslauf ohne den C-Kern.

Jedes Kriegsjahr muss als Paar in der Kriegsspur stehen. Jede Stadtzeile
muss negativen Bevölkerungsverlust, negativen Schaden und eine nicht-null
Beute tragen. Für jede Stadt und jedes Jahr gibt es genau eine Ledger-Zeile;
mehrere Stadtzeilen desselben Stadt-Jahr-Schlüssels werden dort summiert.
Damit gilt hart: Stadtzeilen = 2 * Kriegspaare, Ledger-Zeilen = eindeutige
Stadt-Jahr-Schlüssel, und die Differenz ist genau die Zahl der zusätzlichen
Stadtzeilen. Fehlende, doppelte oder unzugeordnete Folgen sind ein Fehler.
"""
from __future__ import annotations

import argparse
import csv
import sys
from collections import Counter, defaultdict
from pathlib import Path

from verify_longterm_trace import load_years

WAR_FIELDS = (
    "year", "region", "opponent", "faction", "opponent_faction", "side",
    "population_start", "population_end", "pop_war", "food_start", "food_end",
    "food_loot", "food_damage",
)
LEDGER_FIELDS = (
    "year", "region", "population_start", "population_end", "pop_war",
    "food_start", "food_end", "food_loot", "food_damage",
    "pop_war_assigned", "food_loot_assigned", "food_damage_assigned",
)
REGION_COLS = 4
REGION_MAX = 12


def adjacent(left: int, right: int) -> bool:
    if not (1 <= left <= REGION_MAX and 1 <= right <= REGION_MAX):
        return False
    lc, lr = (left - 1) % REGION_COLS, (left - 1) // REGION_COLS
    rc, rr = (right - 1) % REGION_COLS, (right - 1) // REGION_COLS
    return (lc == rc and abs(lr - rr) == 1) or (lr == rr and abs(lc - rc) == 1)


def read_csv(path: Path, fields: tuple[str, ...]) -> list[dict[str, int | str]]:
    if not path.exists():
        raise ValueError(f"Spur fehlt: {path}")
    with path.open(newline="", encoding="utf-8") as handle:
        reader = csv.DictReader(handle)
        missing = [name for name in fields if name not in (reader.fieldnames or [])]
        if missing:
            raise ValueError(f"Spalten fehlen in {path}: {', '.join(missing)}")
        rows = []
        for index, raw in enumerate(reader):
            try:
                rows.append({
                    name: raw[name] if name == "side" else int(raw[name])
                    for name in fields
                })
            except (TypeError, ValueError) as error:
                raise ValueError(f"{path} Zeile {index + 1} unlesbar: {error}") from error
    return rows


def check_war_rows(rows: list[dict[str, int | str]], annual: dict[int, int],
                   ) -> tuple[dict[tuple[int, int], list[dict[str, int | str]]],
                              dict[tuple[int, int], list[int]],
                              Counter[tuple[int, int]]]:
    groups: dict[tuple[int, int], list[dict[str, int | str]]] = defaultdict(list)
    for index, row in enumerate(rows):
        year = int(row["year"])
        left = int(row["region"])
        right = int(row["opponent"])
        if year not in annual:
            raise ValueError(f"Kriegszeile {index + 1}: Jahr {year} fehlt")
        if left == right or not adjacent(left, right):
            raise ValueError(f"Kriegszeile {index + 1}: Städte {left}/{right} nicht benachbart")
        if row["side"] not in ("strong", "weak"):
            raise ValueError(f"Kriegszeile {index + 1}: Seite {row['side']} unbekannt")
        if int(row["faction"]) == int(row["opponent_faction"]):
            raise ValueError(f"Kriegszeile {index + 1}: gleiche Macht auf beiden Seiten")
        if int(row["population_start"]) <= 0 or int(row["population_end"]) < 0:
            raise ValueError(f"Kriegszeile {index + 1}: Bevölkerung außerhalb")
        if (int(row["pop_war"]) >= 0 or int(row["food_damage"]) >= 0
                or int(row["food_loot"]) == 0):
            raise ValueError(f"Kriegszeile {index + 1}: Kriegsfolge ist null oder positiv")
        if int(row["population_end"]) - int(row["population_start"]) != int(row["pop_war"]):
            raise ValueError(f"Kriegszeile {index + 1}: Bevölkerungsdifferenz falsch")
        if (int(row["food_end"]) - int(row["food_start"])
                != int(row["food_loot"]) + int(row["food_damage"])):
            raise ValueError(f"Kriegszeile {index + 1}: Nahrungsdifferenz falsch")
        groups[(year, min(left, right), max(left, right))].append(row)

    assigned: dict[tuple[int, int], list[int]] = defaultdict(lambda: [0, 0, 0])
    pair_events: Counter[tuple[int, int]] = Counter()
    years_with_rows = set()
    for (year, left, right), pair_rows in groups.items():
        if len(pair_rows) != 2:
            raise ValueError(f"Jahr {year}, Paar {left}/{right}: {len(pair_rows)} Zeilen")
        sides = sorted(str(row["side"]) for row in pair_rows)
        if sides != ["strong", "weak"]:
            raise ValueError(f"Jahr {year}, Paar {left}/{right}: Seiten fehlen")
        by_side = {str(row["side"]): row for row in pair_rows}
        strong = by_side["strong"]
        weak = by_side["weak"]
        if int(strong["region"]) != int(weak["opponent"]) or int(weak["region"]) != int(strong["opponent"]):
            raise ValueError(f"Jahr {year}, Paar {left}/{right}: Gegnerzuordnung falsch")
        if int(strong["opponent_faction"]) != int(weak["faction"]) or int(weak["opponent_faction"]) != int(strong["faction"]):
            raise ValueError(f"Jahr {year}, Paar {left}/{right}: Fraktionszuordnung falsch")
        if sum(int(row["food_loot"]) for row in pair_rows) != 0:
            raise ValueError(f"Jahr {year}, Paar {left}/{right}: Beute nicht ausgeglichen")
        if int(strong["pop_war"]) >= 0 or int(weak["pop_war"]) >= 0:
            raise ValueError(f"Jahr {year}, Paar {left}/{right}: Bevölkerungsbeitrag nicht negativ")
        if int(strong["food_damage"]) >= 0 or int(weak["food_damage"]) >= 0:
            raise ValueError(f"Jahr {year}, Paar {left}/{right}: Schaden nicht negativ")
        if int(strong["food_loot"]) == 0 or int(weak["food_loot"]) == 0:
            raise ValueError(f"Jahr {year}, Paar {left}/{right}: Beute ist null")
        for row in pair_rows:
            key = (year, int(row["region"]))
            assigned[key][0] += int(row["pop_war"])
            assigned[key][1] += int(row["food_loot"])
            assigned[key][2] += int(row["food_damage"])
        pair_events[(left, right)] += 1
        years_with_rows.add(year)

    for year, count in annual.items():
        if count > 0 and year not in years_with_rows:
            raise ValueError(f"Jahr {year}: {count} Kriege, aber keine Paarzeile")
    by_year = Counter(int(row["year"]) for row in rows)
    for year, count in annual.items():
        if by_year[year] != count * 2:
            raise ValueError(f"Jahr {year}: {by_year[year]} Zeilen, erwartet {count * 2}")
    return groups, assigned, pair_events


def check_ledger(path: Path, assigned: dict[tuple[int, int], list[int]]
                 ) -> tuple[int, int, int, int]:
    rows = read_csv(path, LEDGER_FIELDS)
    seen: set[tuple[int, int]] = set()
    population = loot = damage = 0
    for index, row in enumerate(rows):
        year = int(row["year"])
        region = int(row["region"])
        key = (year, region)
        if key in seen:
            raise ValueError(f"Ledger-Zeile {index + 1}: {year}/{region} doppelt")
        seen.add(key)
        actual = (int(row["pop_war"]), int(row["food_loot"]), int(row["food_damage"]))
        declared = (int(row["pop_war_assigned"]), int(row["food_loot_assigned"]),
                    int(row["food_damage_assigned"]))
        expected = tuple(assigned.get(key, [0, 0, 0]))
        if actual != declared or actual != expected:
            raise ValueError(f"Ledger-Zeile {index + 1}: {year}/{region} "
                             f"actual={actual} assigned={declared} pairs={expected}")
        population += actual[0]
        loot += actual[1]
        damage += actual[2]
    for key in assigned:
        if key not in seen:
            raise ValueError(f"Kriegsfolge {key} fehlt im Kriegs-Ledger")
    if len(rows) != len(assigned):
        raise ValueError(f"Ledger-Zeilen {len(rows)} != Stadt-Jahr-Schlüssel {len(assigned)}")
    return len(rows), population, loot, damage


def pair_side_totals(rows: list[dict[str, int | str]], pair: tuple[int, int]
                     ) -> dict[int, list[int]]:
    totals: dict[int, list[int]] = defaultdict(lambda: [0, 0, 0, 0])
    for row in rows:
        if (min(int(row["region"]), int(row["opponent"])),
                max(int(row["region"]), int(row["opponent"]))) != pair:
            continue
        region = int(row["region"])
        totals[region][0] += int(row["pop_war"])
        totals[region][1] += max(0, int(row["food_loot"]))
        totals[region][2] += min(0, int(row["food_loot"]))
        totals[region][3] += int(row["food_damage"])
    return totals


def main() -> int:
    parser = argparse.ArgumentParser(description="Extrem-/Kriegsspur prüfen")
    parser.add_argument("--trace", type=Path, required=True)
    parser.add_argument("--war", type=Path, required=True)
    parser.add_argument("--ledger", type=Path, required=True)
    parser.add_argument("--years", type=int, default=100000)
    parser.add_argument("--start", type=int, default=1)
    args = parser.parse_args()
    try:
        year_rows = load_years(args.trace, args.years, args.start)
        annual = {int(row["year"]): int(row["wars"]) for row in year_rows}
        war_rows = read_csv(args.war, WAR_FIELDS)
        groups, assigned, pair_events = check_war_rows(war_rows, annual)
        ledger_rows, population, loot, damage = check_ledger(args.ledger, assigned)
        key_counts = Counter((int(row["year"]), int(row["region"])) for row in war_rows)
        duplicate_rows = sum(count - 1 for count in key_counts.values())
        if len(war_rows) != 2 * len(groups):
            raise ValueError("Stadtzeilen sind nicht exakt zwei je Kriegspaar")
        if len(key_counts) != ledger_rows:
            raise ValueError("Ledger-Zeilen folgen nicht aus den Stadt-Jahr-Schlüsseln")
        if len(war_rows) - ledger_rows != duplicate_rows:
            raise ValueError("Differenz zwischen Stadt- und Ledger-Zeilen nicht erklärt")
        if sum(annual.values()) != len(groups):
            raise ValueError("Summe der Jahressätze passt nicht zu den Kriegspaaren")
        pair, pair_count = pair_events.most_common(1)[0]
        totals = pair_side_totals(war_rows, pair)
        for region in pair:
            pop, positive, negative, dmg = totals[region]
            if pop >= 0 or dmg >= 0 or positive <= 0 or negative >= 0:
                raise ValueError(
                    f"Paar {pair[0]}/{pair[1]}, Stadt {region}: "
                    "nicht beide Vorzeichen und negativer Verlust/Schaden")
    except ValueError as error:
        print(f"BLOCK: {error}", file=sys.stderr)
        return 1
    print(
        f"PASS: {len(year_rows)} Jahre, Kette {int(year_rows[-1]['chain'], 16):016x}, "
        f"{len(groups)} Kriegspaare, {len(war_rows)} Stadtzeilen, "
        f"{len({year for year, _, _ in groups})} Kriegsjahre, "
        f"{len(pair_events)} Stadtpaare"
    )
    print(
        f"Ledger-Regel: {ledger_rows} Stadt-Jahr-Schlüssel = {ledger_rows} Ledger-Zeilen; "
        f"{len(war_rows)} Stadtzeilen - {ledger_rows} Ledger-Zeilen = "
        f"{len(war_rows) - ledger_rows} Doppelstadtzeilen"
    )
    loot_positive = sum(max(0, int(row["food_loot"])) for row in war_rows)
    loot_negative = sum(min(0, int(row["food_loot"])) for row in war_rows)
    print(
        f"Ledger: {ledger_rows} Zeilen, Bevölkerungsverlust {population}, "
        f"Beute +{loot_positive}/{loot_negative} (netto {loot:+d}), "
        f"Schaden {damage}"
    )
    for region in pair:
        pop, positive, negative, dmg = totals[region]
        print(f"Paar {pair[0]}/{pair[1]}, Stadt {region}: "
              f"pop_war {pop}, Beute +{positive}/{negative}, Schaden {dmg}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
