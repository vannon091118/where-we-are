#!/usr/bin/env python3
"""Prüft Jahres- und Regionsspur der Langzeit-Welt ohne den C-Kern.

Die Jahresspur trägt die verkettete Prüfsumme. Die Regionsspur trägt je Jahr
und Region Anfangsstand, Endstand und die tatsächlichen Beiträge je Ursache.
Dieses Werkzeug rechnet beides nach: die FNV-Kette, die Jahresfolge, die
Regionalbilanz (start + Summe(Ursachen) == Ende) und die Invarianten. Es ist
kein C-Kern und kein zweiter Simulator.
"""
from __future__ import annotations

import argparse
import csv
import sys
from pathlib import Path

FNV_OFFSET = 1469598103934665603
FNV_PRIME = 1099511628211
MASK = (1 << 64) - 1
FIELDS = (
    "year", "population", "dominant", "factions_alive", "wars", "conquests",
    "secessions", "foundings", "settlements", "migrations", "trades",
    "disasters", "extinctions", "world_events", "war_loot", "war_damage",
    "hungry_wars", "region_hash",
)
CAUSES = (
    "world_event", "weather", "disaster", "npc", "migration", "trade",
    "war", "loot", "damage",
)
RESOURCES = ("food", "wood", "stone", "ore")
REGION_FIELDS = (
    ["year", "region", "faction_start", "faction_end",
     "population_start", "population_end"]
    + [name for resource in RESOURCES for name in (f"{resource}_start", f"{resource}_end")]
    + ["sites_start", "sites_end", "garrison_start", "garrison_end"]
    + [f"pop_{cause}" for cause in CAUSES]
    + [f"{resource}_{cause}" for resource in RESOURCES for cause in CAUSES]
)


def step(hash_value: int, value: int) -> int:
    return ((hash_value ^ (value & MASK)) * FNV_PRIME) & MASK


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(description="Langzeit-Spur prüfen")
    parser.add_argument("path", type=Path, help="Jahres-CSV aus longterm_bench")
    parser.add_argument("--regions", type=Path, help="Regions-CSV aus longterm_bench")
    parser.add_argument("--start", type=int, default=61, help="erstes erwartetes Jahr")
    parser.add_argument("--years", type=int, default=10000, help="erwartete Zeilenzahl")
    return parser.parse_args()


def load_years(path: Path, expected_years: int, start: int) -> list[dict[str, str]]:
    if not path.exists():
        raise ValueError(f"Spur fehlt: {path}")
    with path.open(newline="", encoding="utf-8") as handle:
        reader = csv.DictReader(handle)
        missing = [name for name in FIELDS + ("chain",) if name not in (reader.fieldnames or [])]
        if missing:
            raise ValueError(f"Spalten fehlen: {', '.join(missing)}")
        rows = list(reader)
    if len(rows) != expected_years:
        raise ValueError(f"{len(rows)} Zeilen, erwartet {expected_years}")
    previous = FNV_OFFSET
    expected = start
    for index, row in enumerate(rows):
        try:
            values = [int(row[name], 16) if name == "region_hash" else int(row[name])
                      for name in FIELDS]
            claimed = int(row["chain"], 16)
        except (TypeError, ValueError) as error:
            raise ValueError(f"Zeile {index + 1} unlesbar: {error}") from error
        if values[0] != expected:
            raise ValueError(f"Zeile {index + 1}: Jahr {values[0]}, erwartet {expected}")
        current = previous
        for value in values:
            current = step(current, value)
        if current != claimed:
            raise ValueError(
                f"Zeile {index + 1}: Kette {current:016x}, angegeben {claimed:016x}")
        previous = current
        expected += 1
    return rows


def load_regions(path: Path, year_rows: list[dict[str, str]]) -> tuple[int, str, int]:
    if not path.exists():
        raise ValueError(f"Regionsspur fehlt: {path}")
    with path.open(newline="", encoding="utf-8") as handle:
        reader = csv.DictReader(handle)
        missing = [name for name in REGION_FIELDS if name not in (reader.fieldnames or [])]
        if missing:
            raise ValueError(f"Regionsspalten fehlen: {', '.join(missing)}")
        expected_years = {int(row["year"]): row for row in year_rows}
        first_year = min(expected_years)
        last_year = max(expected_years)
        row_count = 0
        seen: set[int] = set()
        current_year: int | None = None
        env_years: set[int] = set()
        plague_years: set[int] = set()
        loot_up = False
        loot_down = False
        damage_down = False
        for index, raw in enumerate(reader):
            row_count += 1
            try:
                year = int(raw["year"])
                region = int(raw["region"])
                values = {name: int(raw[name]) for name in REGION_FIELDS[2:]}
            except (TypeError, ValueError) as error:
                raise ValueError(f"Regionszeile {index + 1} unlesbar: {error}") from error
            if year != current_year:
                if year < first_year or year > last_year:
                    raise ValueError(f"Regionszeile {index + 1}: Jahr {year} außerhalb")
                if current_year is not None and len(seen) != 12:
                    raise ValueError(f"Jahr {current_year}: {len(seen)} Regionen, erwartet 12")
                current_year = year
                seen = set()
            if region in seen or region < 1 or region > 12:
                raise ValueError(f"Regionszeile {index + 1}: Region {region} doppelt/ungültig")
            seen.add(region)
            if values["population_end"] < 5 or values["population_end"] > 2000:
                raise ValueError(f"Regionszeile {index + 1}: Bevölkerung außerhalb")
            if values["sites_end"] < 0 or values["sites_end"] > 4:
                raise ValueError(f"Regionszeile {index + 1}: Siedlungen außerhalb")
            if values["garrison_end"] < 3 or values["garrison_end"] > 12:
                raise ValueError(f"Regionszeile {index + 1}: Garnison außerhalb")
            population = values["population_start"] + sum(
                values[f"pop_{cause}"] for cause in CAUSES)
            if population != values["population_end"]:
                raise ValueError(
                    f"Regionszeile {index + 1}: Bevölkerung {population} != "
                    f"{values['population_end']}")
            for resource in RESOURCES:
                amount = values[f"{resource}_start"] + sum(
                    values[f"{resource}_{cause}"] for cause in CAUSES)
                if amount != values[f"{resource}_end"]:
                    raise ValueError(
                        f"Regionszeile {index + 1}: {resource} {amount} != "
                        f"{values[f'{resource}_end']}")
                if not 5 <= values[f"{resource}_end"] <= 150:
                    raise ValueError(f"Regionszeile {index + 1}: {resource} außerhalb")
                if any(values[f"{resource}_{cause}"] for cause in ("weather",)):
                    env_years.add(year)
            if values["pop_world_event"] < 0:
                plague_years.add(year)
            loot_up = loot_up or values["food_loot"] > 0
            loot_down = loot_down or values["food_loot"] < 0
            damage_down = damage_down or values["food_damage"] < 0
        if current_year is not None and len(seen) != 12:
            raise ValueError(f"Jahr {current_year}: {len(seen)} Regionen, erwartet 12")
    expected_count = len(year_rows) * 12
    if row_count != expected_count:
        raise ValueError(f"{row_count} Regionszeilen, erwartet {expected_count}")

    overlap = [
        int(row["year"]) for row in year_rows
        if int(row["year"]) in env_years and int(row["year"]) in plague_years
        and int(row["wars"]) > 0
        and int(row["trades"]) > 0
        and int(row["migrations"]) > 0
        and int(row["world_events"]) > 0
    ]
    if not overlap:
        raise ValueError("Keine Überlappung von Weltlage, Krieg, Wetter, Handel und Wanderung")
    hungry = sum(int(row["hungry_wars"]) for row in year_rows)
    loot = sum(int(row["war_loot"]) for row in year_rows)
    damage = sum(int(row["war_damage"]) for row in year_rows)
    if hungry <= 0 or loot <= 0 or damage <= 0:
        raise ValueError("Kriegsfolgen fehlen: hungrige Sieger, Beute oder Schaden")
    if not (loot_up and loot_down and damage_down):
        raise ValueError("Kriegsfolgen nicht positiv und negativ je Region gebucht")
    return row_count, f"{overlap[0]}", hungry, loot, damage


def main() -> int:
    args = parse_args()
    try:
        years = load_years(args.path, args.years, args.start)
        region_text = ""
        if args.regions:
            count, overlap_year, hungry, loot, damage = load_regions(args.regions, years)
            region_text = (f", {count} Regionssätze, Überlappung {overlap_year}, "
                           f"hungrige Sieger {hungry}, Beute {loot}, Schaden {damage}")
    except ValueError as error:
        print(f"BLOCK: {error}", file=sys.stderr)
        return 1
    chain = int(years[-1]["chain"], 16)
    print(f"PASS: {len(years)} Jahre, {args.start} bis {args.start + len(years) - 1}, "
          f"Kette {chain:016x}{region_text}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
