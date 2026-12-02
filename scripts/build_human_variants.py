"""Adapter from the shared browser figure source to the JSON atlas builder.

The pixel drawing logic remains in preview/lib/figures.js. Node exports that
same figureSet; this module gives the Python preview server and native atlas
builder one validated, deterministic representation.
"""
from __future__ import annotations

import json
import shutil
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
EXPECTED_DRAWINGS = 96


def build_assets(root: Path = ROOT) -> list[dict]:
    root = Path(root).resolve()
    exporter = root / "scripts" / "export_human_variants.mjs"
    node = shutil.which("node")
    if not node:
        raise RuntimeError(
            "BLOCK: Node.js fehlt; der gemeinsame Figuren-Generator "
            "preview/lib/figures.js kann nicht exportiert werden"
        )
    if not exporter.is_file():
        raise RuntimeError(f"BLOCK: Figuren-Exporter fehlt: {exporter}")

    result = subprocess.run(
        [node, "--experimental-default-type=module", str(exporter)],
        cwd=root,
        capture_output=True,
        text=True,
        check=False,
    )
    if result.returncode != 0:
        detail = (result.stderr or result.stdout).strip()[-1200:]
        raise RuntimeError(f"BLOCK: Figuren-Exporter Exit {result.returncode}: {detail}")
    try:
        drawings = json.loads(result.stdout)
    except ValueError as exc:
        raise RuntimeError("BLOCK: Figuren-Exporter lieferte kein gültiges JSON") from exc
    if not isinstance(drawings, list) or len(drawings) != EXPECTED_DRAWINGS:
        count = len(drawings) if isinstance(drawings, list) else "kein Array"
        raise RuntimeError(
            f"BLOCK: {EXPECTED_DRAWINGS} Figuren-Assets erwartet, {count} erhalten"
        )

    seen: set[str] = set()
    for drawing in drawings:
        asset_id = drawing.get("id")
        if not isinstance(asset_id, str) or asset_id in seen:
            raise RuntimeError(f"BLOCK: Figuren-ID fehlt oder doppelt: {asset_id!r}")
        seen.add(asset_id)
        if drawing.get("width") != 16 or drawing.get("height") != 24:
            raise RuntimeError(f"BLOCK: {asset_id} ist kein 16x24-Sprite")
        for field in ("source", "generator"):
            source_path = drawing.get(field)
            if not isinstance(source_path, str) or not (root / source_path).is_file():
                raise RuntimeError(
                    f"BLOCK: {asset_id} hat keine reale {field}-Quelle: {source_path!r}"
                )
        frames = drawing.get("frames")
        if not isinstance(frames, list) or not 1 <= len(frames) <= 16:
            raise RuntimeError(f"BLOCK: {asset_id} hat eine ungültige Framezahl")
        for frame in frames:
            pixels = frame.get("pixels")
            if not isinstance(pixels, list) or len(pixels) != 24:
                raise RuntimeError(f"BLOCK: {asset_id} hat ein ungültiges Frame-Raster")
            if any(not isinstance(row, str) or len(row) != 16 for row in pixels):
                raise RuntimeError(f"BLOCK: {asset_id} enthält eine ungültige Pixelzeile")
    return drawings
