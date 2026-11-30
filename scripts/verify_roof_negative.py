#!/usr/bin/env python3
"""Negativbeleg für die First-/Traufenprüfung im M5.2-Dachbild."""

from __future__ import annotations

import sys

from roof_construction import check_roof_construction
from verify_roof_lod import M5_JSON, ROOT, load, read_png


def main() -> int:
    if len(sys.argv) != 3 or sys.argv[1] != "--negative" \
            or sys.argv[2] not in ("first", "eave"):
        print("Aufruf: verify_roof_negative.py --negative first|eave")
        return 2
    choice = sys.argv[2]
    errors: list[str] = []
    data = load(M5_JSON, errors)
    construction = data.get("roofConstruction")
    matrix = data.get("roofMatrix")
    if (not isinstance(construction, dict) or not isinstance(matrix, list)
            or len(matrix) != 3):
        print("FAIL Negativprobe: Dachkonstruktion oder Dachmatrix fehlt")
        return 1
    image = read_png(ROOT / str(matrix[0].get("path", "")), errors)
    if errors or image is None:
        print("FAIL Negativprobe: " + "; ".join(errors))
        return 1
    width, height, bpp, rows = image
    rects = construction.get(f"{choice}Rects")
    if not isinstance(rects, list) or not rects:
        print(f"FAIL Negativprobe: {choice}Rects fehlt")
        return 1
    for entry in rects:
        rect = entry.get("rect") if isinstance(entry, dict) else None
        if not isinstance(rect, list) or len(rect) != 4:
            print("FAIL Negativprobe: Rechteck fehlt")
            return 1
        x, y, w, h = rect
        for yy in range(max(0, y), min(height, y + h)):
            for xx in range(max(0, x), min(width, x + w)):
                offset = xx * bpp
                rows[yy][offset:offset + 3] = b"\x00\x00\x00"
                if bpp == 4:
                    rows[yy][offset + 3] = 255
    detected: list[str] = []
    check_roof_construction(construction, image, detected)
    if not detected:
        print(f"FAIL Negativprobe: {choice} ohne Fehler erkannt")
        return 1
    print(f"NEGATIV PASS: {choice}-Rechtecke entfernt, "
          f"{len(detected)} Fehler erkannt")
    return 0


if __name__ == "__main__":
    sys.exit(main())
