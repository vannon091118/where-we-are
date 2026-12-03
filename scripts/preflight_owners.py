#!/usr/bin/env python3
"""Owner der Hotzone-Kategorien gegen das Systeminventar prüfen.

Der Owner ist keine Etikette: jede Kategorie nennt einen Owner, und dieser
Owner muss im Inventar stehen. Ein Tippfehler blockt den Lauf.
"""
from __future__ import annotations

import json
import sys
from pathlib import Path

from preflight_docids import INVENTORY_PATH, _owners

CONFIG_PATH = "config/preflight.json"


def pruefe_kategorien(kategorien: list[dict], owners: set[str]) -> list[str]:
    if not owners:
        return ["Systeminventar ohne Owner: Owner-Pruefung nicht moeglich"]
    meldungen: list[str] = []
    for kategorie in kategorien:
        if not isinstance(kategorie, dict):
            continue
        owner = str(kategorie.get("owner", "")).strip()
        if owner and owner not in owners:
            meldungen.append(f"Hotzone-Kategorie {kategorie.get('id', '?')}: Owner unbekannt: {owner}")
    return meldungen


def run(root: Path, contents: dict[str, str], blocking: list[str]) -> None:
    owners = _owners(contents.get(INVENTORY_PATH, ""))
    try:
        config = json.loads((root / CONFIG_PATH).read_text(encoding="utf-8"))
    except (OSError, UnicodeDecodeError, json.JSONDecodeError) as exc:
        blocking.append(f"Owner-Pruefung: {CONFIG_PATH} unlesbar: {exc}")
        return
    blocking.extend(pruefe_kategorien(config.get("hot_zone", {}).get("categories", []), owners))


def self_test() -> None:
    owners = {"Kernel", "Presentation"}
    assert pruefe_kategorien([{"id": "core", "owner": "Kernel"}], owners) == []
    assert pruefe_kategorien([{"id": "host", "owner": "Presentation"}], owners) == []
    assert pruefe_kategorien([{"id": "x", "owner": "Kernal"}], owners)
    assert pruefe_kategorien([{"id": "y", "owner": "Kernel"}], set())
    assert pruefe_kategorien([{"id": "z"}], owners) == []
    print("preflight_owners: Selbsttest bestanden")


if __name__ == "__main__":
    if "--self-test" in sys.argv:
        self_test()
        raise SystemExit(0)
    print("Aufruf: python scripts/preflight_owners.py --self-test")
    raise SystemExit(2)
