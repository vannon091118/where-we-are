"""Kernvertrag: content/kernel.json darf keine zweite Wahrheit neben dem C-Kern sein."""
from __future__ import annotations

import re

CORE_CONTRACT = (
    ("preludeYears", "SIMCORE_HISTORY_YEARS"),
    ("regionCap", "SIMCORE_MAX_REGIONS"),
    ("regionsAtStart", "SIMCORE_MAX_REGIONS"),
    ("settlementsPerRegionCap", "SIMCORE_REGION_MAX_SITES"),
)


def check_kernel_core_contract(kernel: dict, contents: dict[str, str], blocking: list[str]) -> None:
    header = contents.get("simcore/include/simcore_types.h")
    if header is None:
        blocking.append("Kernvertrag nicht prüfbar: simcore/include/simcore_types.h fehlt")
        return
    for field, macro in CORE_CONTRACT:
        match = re.search(rf"^#define\s+{macro}\s+(\d+)u?\s*$", header, re.MULTILINE)
        if match is None:
            blocking.append(f"Kernvertrag: #define {macro} fehlt")
        elif kernel.get(field) != int(match.group(1)):
            blocking.append(
                f"Kernvertrag: kernel.json {field}={kernel.get(field)!r}, "
                f"C-Kern {macro}={int(match.group(1))}"
            )
