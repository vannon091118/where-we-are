#!/usr/bin/env python3
"""C-Kapazitaeten: die Header-Werte sind die Quelle, nicht Literale im Preflight."""
from __future__ import annotations

import json
import re
import sys
from pathlib import Path

HEADER = "simcore/include/simcore_types.h"
DEFINES = {"siteInstances": "SIMCORE_MAX_SITES"}
ENUMS = {"resources": "SIMCORE_RES_COUNT", "siteTypes": "SIMCORE_SITE_TYPE_COUNT"}


def parse(text: str) -> dict[str, int] | None:
    werte: dict[str, int] = {}
    for name, makro in DEFINES.items():
        treffer = re.search(rf"^\s*#define\s+{makro}\s+(\d+)\b", text, re.MULTILINE)
        if treffer is None:
            return None
        werte[name] = int(treffer.group(1))
    for name, konstante in ENUMS.items():
        treffer = re.search(rf"\b{konstante}\s*=\s*(\d+)\b", text)
        if treffer is None:
            return None
        werte[name] = int(treffer.group(1))
    return werte


def load(root: Path) -> dict[str, int] | None:
    try:
        return parse((root / HEADER).read_text(encoding="utf-8"))
    except (OSError, UnicodeDecodeError):
        return None


def pruefe_vertrag(
    root: Path,
    contents: dict[str, str],
    site_rules: list[dict],
    site_instances: list[dict],
    blocking: list[str],
) -> None:
    kapazitaet = load(root)
    if kapazitaet is None:
        blocking.append("C-Kapazitaet nicht lesbar: simcore_types.h")
        return
    ressourcen = [item["numericId"] for item in json.loads(contents["content/resources.json"])["items"]]
    staetten = [item["numericId"] for item in site_rules]
    for label, werte, soll in (
        ("Ressourcen", ressourcen, kapazitaet["resources"]),
        ("Site", staetten, kapazitaet["siteTypes"]),
    ):
        if set(werte) != set(range(len(werte))) or len(werte) != soll:
            blocking.append(f"{label} numericId muss lückenlos 0..{soll - 1} sein (C-Kernkapazität)")
    grenze = kapazitaet["siteInstances"]
    if len(site_instances) > grenze:
        blocking.append(f"Zu viele Site-Instanzen: C-Kern unterstützt maximal {grenze}")


def self_test() -> None:
    vollstaendig = (
        "#define SIMCORE_MAX_SITES 32\n"
        "typedef enum {\n    SIMCORE_RES_COUNT = 23\n};\n"
        "typedef enum {\n    SIMCORE_SITE_TYPE_COUNT = 11\n};\n"
    )
    assert parse(vollstaendig) == {"siteInstances": 32, "resources": 23, "siteTypes": 11}
    assert parse("#define SIMCORE_MAX_SITES 32\n") is None
    assert parse("SIMCORE_RES_COUNT = 23\nSIMCORE_SITE_TYPE_COUNT = 11\n") is None
    print("kernel_capacity: Selbsttest bestanden")


if __name__ == "__main__":
    if "--self-test" in sys.argv:
        self_test()
        raise SystemExit(0)
    print("Aufruf: python3 scripts/kernel_capacity.py --self-test")
    raise SystemExit(2)
