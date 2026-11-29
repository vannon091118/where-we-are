#!/usr/bin/env python3
"""SSOT-Konstanten: eine Uhr, ein Normalizer, ein Zustand aus einer Quelle.

Prueft content/kernel.json und die Kernquellen. Kein Bau, kein Netz, keine
Aenderung am Baum. Ein Verstoss ist BLOCK.
"""
from __future__ import annotations

import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SRC = ROOT / "simcore" / "src"


def read(path: Path) -> str:
    return path.read_text(encoding="utf-8")


def main() -> int:
    errors: list[str] = []
    passes: list[str] = []

    def check(condition: bool, message: str) -> None:
        if condition:
            passes.append(message)
        else:
            errors.append(message)

    kernel = json.loads(read(ROOT / "content" / "kernel.json"))
    tick_minutes = kernel["tickMinutes"]
    per_hour = kernel["ticksPerHour"]
    per_day = kernel["ticksPerDay"]
    per_year = kernel["ticksPerYear"]
    days_per_year = kernel["daysPerYear"]
    check(tick_minutes > 0 and per_hour > 0 and per_day > 0,
          "kernel: Ticklaenge und Tickzahl je Tag sind positiv")
    check(tick_minutes * per_hour == 60,
          "kernel: tickMinutes * ticksPerHour == 60")
    check(per_hour * 24 == per_day,
          "kernel: ticksPerHour * 24 == ticksPerDay")
    check(per_day * tick_minutes == 24 * 60,
          "kernel: ticksPerDay * tickMinutes == 1440")
    check(per_day * days_per_year == per_year,
          "kernel: ticksPerDay * daysPerYear == ticksPerYear")
    check(kernel["sleepHours"] * per_hour == kernel["sleepTicks"],
          "kernel: sleepHours * ticksPerHour == sleepTicks")
    check(0 < kernel["sleepTicks"] <= per_day,
          "kernel: sleepTicks liegt im Tag")
    check(kernel["snapshotEveryTicks"] > 0
          and kernel["snapshotEveryTicks"] % per_day == 0,
          "kernel: snapshotEveryTicks ist ein Vielfaches des Tages")
    speeds = kernel["speeds"]
    check(isinstance(speeds, list) and speeds and speeds[0] == 0
          and 1 in speeds and all(isinstance(item, int) and item >= 0 for item in speeds),
          "kernel: Geschwindigkeit 0 ist Pause, 1 ist enthalten")
    check(kernel["simTicksPerSecondAt1x"] > 0,
          "kernel: simTicksPerSecondAt1x ist positiv")
    check(kernel["renderTargetFps"] > 0,
          "kernel: renderTargetFps ist positiv und bleibt Anzeige")

    sources = sorted(list(SRC.glob("*.c")) + list(SRC.glob("*.cpp")) + list(SRC.glob("*.h")))
    source_text = {path.name: read(path) for path in sources}
    all_source = "\n".join(source_text.values())

    wall_clock = re.compile(
        r"\b(?:GetTime|GetFrameTime|clock_gettime)\s*\(|\btime\s*\(\s*NULL\s*\)")
    wall_hits = [name for name, text in source_text.items() if wall_clock.search(text)]
    check(not wall_hits,
          "Kern: keine Wanduhr (GetTime, GetFrameTime, clock_gettime, time(NULL))")

    tick_write = re.compile(r"world->tick\s*(?:\+=|=(?!=))")
    tick_files = sorted(name for name, text in source_text.items() if tick_write.search(text))
    check(set(tick_files) <= {"world_commands.c", "world_core.c", "world_load.c"},
          "Kern: Tick wird nur in Init, Tick-Pfad und Load geschrieben")
    commands = source_text["world_commands.c"]
    check(commands.count("world->tick += 1;") == 1,
          "Kern: genau eine Tick-Erhoehung je Schritt")

    day_division = re.compile(r"/\s*world->ticks_per_day")
    day_files = sorted(name for name, text in source_text.items() if day_division.search(text))
    check(day_files == ["world_core.c"],
          "Kern: Tick-zu-Tag nur im Normalizer world_day_of_tick")
    check(len(day_division.findall(source_text["world_core.c"])) == 1,
          "Kern: genau eine Division durch ticks_per_day")
    for name in ("world_knowledge.c", "world_pressure.c", "world_regions.c",
                 "world_threat.c"):
        check("world_day_of_tick(world)" in source_text[name],
              f"Kern: {name} fragt den Tages-Normalizer")

    check("world_step_day(world);" in commands,
          "Kern: der Tageswechsel laeuft im Tick-Pfad")
    day_callers = sorted(name for name, text in source_text.items()
                        if "world_step_day(world);" in text)
    check(day_callers == ["world_commands.c"],
          "Kern: genau ein Aufrufer der Tagesregel")

    check("rng_counter" not in all_source,
          "Kern: kein zweites Zeitfeld rng_counter")
    check("stored_rng != (uint64_t)tick" in source_text["world_load.c"],
          "Load: der Zeitspiegel muss dem Tick entsprechen")
    check("write_u64_le(out + pos, (uint64_t)world->tick);"
          in source_text["world_serialize.c"],
          "Save: Slot 24 spiegelt den Tick")

    day_rule = source_text["world_day.c"]
    check("settlement_store(world)" in day_rule,
          "Tag: die Ration bucht genau ein Lager")
    check("SIMCORE_SITE_STORE_TENT" not in day_rule,
          "Tag: keine Schleife ueber alle Vorratszelte")
    records = source_text["world_load_records.c"]
    check("stores > 1" in records and "SIMCORE_SITE_STORE_TENT" in records,
          "Load: ein zweites Vorratszelt wird abgewiesen")

    migration = source_text["world_migration.c"]
    check("void world_bury_dead" in migration
          and "world->deaths += 1" in migration,
          "Tod: der Tote wird entfernt und genau einmal gezaehlt")

    for item in passes:
        print(f"PASS {item}")
    for item in errors:
        print(f"BLOCK {item}")
    if errors:
        print(f"SSOT: {len(errors)} Verstoss/Verstoesse")
        return 1
    print(f"SSOT: {len(passes)} Pruefungen bestanden")
    return 0


if __name__ == "__main__":
    sys.exit(main())
