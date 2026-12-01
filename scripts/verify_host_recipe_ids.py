#!/usr/bin/env python3
"""Jede Rezept-ID in den Host-Sequenzen gegen das heutige Register aufloesen.

Die Sequenzen in `host/` nennen Rezept-IDs in zwei Formen: `recipe <id> <site> ...`
(Anmeldung im Kern) und `recipe <person> <id>` (Zuordnung im archivierten
M3.4-Lauf). Dieses Skript sammelt beide Formen, loest sie gegen
`server_config.RECIPES` und die M3.4-Fixture auf und prueft die Bindung von
`s4_commands.txt` an den archivierten Lauf. Reine Statik: kein Host, kein
Kernlauf, keine Grafik.

Die S4-Eingabe gehoert zu einem Lauf, dessen Runner entfernt wurde. Ihre IDs
stehen in der Nummerierung von damals (Basis 15) und werden ueber die
Reihenfolge der M3.4-Rezepte auf heute abgebildet, nicht umgeschrieben.
"""
from __future__ import annotations

import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "preview"))
sys.path.insert(0, str(ROOT / "scripts"))

import m34_content as m34  # noqa: E402
import server_config as sc  # noqa: E402

ARCHIVE = ROOT / "host" / "s4_commands.txt"
ARCHIVE_BASE = 15
ARCHIVE_RUN = ROOT / "docs" / "09-planning" / "bilder" / "raylib-m3.4-s4-run.json"


def lines_of(path: Path) -> list[str]:
    return [line.strip() for line in path.read_text(encoding="utf-8").splitlines()
            if line.strip() and not line.startswith("#")]


def archive_map() -> dict[int, int]:
    return {ARCHIVE_BASE + offset: int(recipe["id"])
            for offset, recipe in enumerate(m34.M34_RECIPES)}


def recipe_ids(path: Path) -> list[int]:
    found: list[int] = []
    for line in lines_of(path):
        parts = line.split()
        if parts[0] != "recipe":
            continue
        found.append(int(parts[1]) if len(parts) == 10 else int(parts[2]))
    return found


def main() -> int:
    live = {int(recipe["id"]) for recipe in sc.RECIPES}
    live |= {int(recipe["id"]) for recipe in m34.M34_RECIPES}
    mapping = archive_map()
    problems: list[str] = []
    if sorted(mapping) != list(range(ARCHIVE_BASE, ARCHIVE_BASE + len(mapping))):
        problems.append("Archivabbildung ist keine lueckenlose Folge ab Basis 15")
    if set(mapping.values()) != {int(recipe["id"]) for recipe in m34.M34_RECIPES}:
        problems.append("Archivabbildung zeigt nicht auf die M3.4-Rezepte von heute")
    total = 0
    for path in sorted((ROOT / "host").glob("*_commands.txt")):
        ids = recipe_ids(path)
        if not ids:
            continue
        total += len(ids)
        resolved: list[str] = []
        for recipe_id in ids:
            if path == ARCHIVE:
                target = mapping.get(recipe_id, recipe_id)
            else:
                target = recipe_id if recipe_id in live else mapping.get(recipe_id)
            if target is None or target not in live:
                problems.append(f"{path.name}: Rezept {recipe_id} nicht im Register")
                resolved.append(f"{recipe_id}->?")
            else:
                resolved.append(str(recipe_id) if target == recipe_id else f"{recipe_id}->{target}")
        print(f"{path.name}: {len(ids)} IDs :: {' '.join(dict.fromkeys(resolved))}")
    names = {int(recipe["id"]): recipe["contentId"] for recipe in m34.M34_RECIPES}
    print("Archiv S4: " + ", ".join(f"{old}->{new} {names[new]}" for old, new in sorted(mapping.items())))
    try:
        archived = json.loads(ARCHIVE_RUN.read_text(encoding="utf-8")).get("commands")
    except (OSError, ValueError) as exc:
        problems.append(f"Archivlauf unlesbar: {exc}")
        archived = None
    if archived is not None and archived != lines_of(ARCHIVE):
        problems.append("s4_commands.txt weicht vom archivierten Lauf ab")
    elif archived is not None:
        print(f"Archivbindung: {len(archived)} Befehle identisch mit {ARCHIVE_RUN.name}")
    print(f"Rezept-IDs gesamt: {total}, Register: {len(live)} Rezepte")
    for problem in problems:
        print("BLOCK: " + problem)
    if problems:
        return 1
    print("PASS Rezept-IDs: jede ID in host/*_commands.txt loest auf")
    return 0


if __name__ == "__main__":
    sys.exit(main())
