"""Deterministische Figurenzeichnungen für Asset-Lab und Raylib-Atlas.

Die vorhandenen Aktionssprites bleiben Quelle der Grundfigur. Dieses Modul
ergänzt echte Richtungsansichten und zurückhaltende Farbvarianten, ohne
generierte PNGs oder eine zweite Asset-Quelle im Repository zu benötigen.
"""
from __future__ import annotations

import copy
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SOURCE_FILES = {
    "human-worker-idle": "examples/human-worker-idle.json",
    "human-worker-walk": "human/human-worker-walk.json",
    "human-worker-carry": "human/human-worker-carry.json",
    "human-worker-eat": "human/human-worker-eat.json",
    "human-worker-rest": "human/human-worker-rest.json",
}
VARIANT_PALETTES = {
    1: {"3": "i", "4": "e"},
    2: {"3": "j", "4": "v"},
    3: {"3": "q", "4": "o"},
    4: {"3": "b", "4": "d"},
}


def _side_frame(step: int) -> list[str]:
    grid = [["." for _ in range(16)] for _ in range(24)]

    def put(x: int, y: int, color: str) -> None:
        if 0 <= x < 16 and 0 <= y < 24:
            grid[y][x] = color

    def box(x0: int, y0: int, x1: int, y1: int, color: str) -> None:
        for y in range(y0, y1 + 1):
            for x in range(x0, x1 + 1):
                put(x, y, color)

    # Seitliches Profil nach Osten, im gleichen 16x24-Raster und Farbvertrag.
    box(6, 2, 10, 2, "3")
    box(5, 3, 10, 3, "3")
    box(5, 4, 8, 4, "3")
    box(7, 4, 10, 6, "2")
    put(11, 5, "2")
    put(10, 5, "1")
    put(6, 5, "3")
    box(7, 7, 9, 7, "2")
    box(6, 8, 10, 13, "4")
    put(5, 8, "1")
    put(11, 8, "1")
    box(5, 9, 5, 11, "4")
    box(11, 9, 11, 11, "4")
    put(12, 10, "2")
    box(7, 13, 10, 13, "1")

    if step == 0:
        box(7, 14, 8, 20, "5")
        box(9, 14, 10, 20, "5")
        box(6, 21, 8, 22, "6")
        box(9, 21, 11, 22, "6")
    elif step == 1:
        box(7, 14, 8, 18, "5")
        box(9, 14, 10, 20, "5")
        box(6, 19, 7, 20, "5")
        box(5, 21, 8, 22, "6")
        box(10, 21, 12, 22, "6")
    elif step == 2:
        box(7, 14, 8, 20, "5")
        box(9, 14, 10, 20, "5")
        box(7, 21, 9, 22, "6")
        box(10, 21, 11, 22, "6")
    else:
        box(7, 14, 8, 20, "5")
        box(9, 14, 10, 18, "5")
        box(11, 19, 12, 20, "5")
        box(6, 21, 9, 22, "6")
        box(11, 21, 13, 22, "6")
    if step in (1, 3):
        box(11, 8, 12, 9, "4")
        put(13, 10, "2")
    return ["".join(row) for row in grid]


def _side_drawing(asset_id: str, display: str, mirrored: bool = False) -> dict:
    frames = []
    for step in range(4):
        pixels = _side_frame(step)
        if mirrored:
            pixels = [row[::-1] for row in pixels]
        frames.append({"durationMs": 120, "pixels": pixels})
    return {
        "id": asset_id, "display": display, "width": 16, "height": 24,
        "palette": "base", "anchor": {"x": 8, "y": 22},
        "frames": frames, "schemaVersion": 1,
    }


def _north_drawing(source: dict) -> dict:
    drawing = copy.deepcopy(source)
    drawing["id"] = "human-worker-walk-north"
    drawing["display"] = "Arbeiter, gehend, Rückansicht"
    for frame in drawing["frames"]:
        rows = [list(row) for row in frame["pixels"]]
        for y in range(4, min(7, len(rows))):
            for x, color in enumerate(rows[y]):
                if color in {"1", "2"}:
                    rows[y][x] = "3"
        frame["pixels"] = ["".join(row) for row in rows]
    return drawing


def build_assets(root: Path = ROOT) -> list[dict]:
    source_root = root / "assets" / "drawings"
    base: dict[str, dict] = {}
    for asset_id, relative in SOURCE_FILES.items():
        drawing = json.loads((source_root / relative).read_text(encoding="utf-8"))
        if drawing.get("id") != asset_id:
            raise ValueError(f"{relative}: unerwartete ID {drawing.get('id')!r}")
        base[asset_id] = drawing

    base["human-worker-walk-north"] = _north_drawing(base["human-worker-walk"])
    base["human-worker-walk-east"] = _side_drawing(
        "human-worker-walk-east", "Arbeiter, gehend, Seitenansicht Ost"
    )
    base["human-worker-walk-west"] = _side_drawing(
        "human-worker-walk-west", "Arbeiter, gehend, Seitenansicht West", mirrored=True
    )

    output: list[dict] = []
    for asset_id, drawing in base.items():
        original = copy.deepcopy(drawing)
        original["source"] = (
            f"assets/drawings/{SOURCE_FILES[asset_id]}"
            if asset_id in SOURCE_FILES
            else f"generated/figuren/{asset_id}.json"
        )
        output.append(original)
        for variant, remap in VARIANT_PALETTES.items():
            palette_variant = copy.deepcopy(drawing)
            palette_variant["id"] = f"{asset_id}-v{variant}"
            palette_variant["display"] = f"{drawing['display']} · Variante {variant}"
            palette_variant["source"] = (
                f"generated/figuren/{palette_variant['id']}.json"
            )
            for frame in palette_variant["frames"]:
                frame["pixels"] = [
                    "".join(remap.get(pixel, pixel) for pixel in row)
                    for row in frame["pixels"]
                ]
            output.append(palette_variant)
    return output
