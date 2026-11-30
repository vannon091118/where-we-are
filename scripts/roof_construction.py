#!/usr/bin/env python3
"""Fail-closed-Prüfung der First-/Traufenflächen im M5.2-Dachbild."""

from __future__ import annotations


def check_roof_construction(construction: object, image: object,
                            errors: list[str]) -> None:
    if not isinstance(construction, dict):
        errors.append("Dachkonstruktion fehlt")
        return
    if construction.get("canvas") != "480x270":
        errors.append("Dachkonstruktion nicht auf 480x270 belegt")
    if not isinstance(image, tuple) or len(image) != 4:
        errors.append("Dachbild nicht lesbar")
        return
    width, height, bpp, rows = image
    for name in ("firstRects", "eaveRects"):
        entries = construction.get(name)
        if not isinstance(entries, list) or len(entries) < 2:
            errors.append(f"{name} fehlt oder ist unvollstaendig")
            continue
        for index, entry in enumerate(entries):
            if not isinstance(entry, dict):
                errors.append(f"{name}[{index}] ist kein Objekt")
                continue
            rect, color = entry.get("rect"), entry.get("color")
            if (not isinstance(rect, list) or len(rect) != 4
                    or not all(isinstance(value, int) for value in rect)):
                errors.append(f"{name}[{index}] Rechteck fehlt")
                continue
            if (not isinstance(color, list) or len(color) != 3
                    or not all(isinstance(value, int) and 0 <= value <= 255
                               for value in color)):
                errors.append(f"{name}[{index}] Farbe fehlt")
                continue
            x, y, w, h = rect
            if w <= 0 or h <= 0 or x < 0 or y < 0 \
                    or x + w > width or y + h > height:
                errors.append(f"{name}[{index}] ausserhalb des Bildes")
                continue
            expected = tuple(color)
            count = sum(
                1
                for yy in range(y, y + h)
                for xx in range(x, x + w)
                if tuple(rows[yy][xx * bpp:xx * bpp + 3]) == expected
            )
            needed = max(8, (w * h) // 16)
            if count < needed:
                errors.append(f"{name}[{index}] nur {count} Pixel "
                              f"statt mindestens {needed}")
