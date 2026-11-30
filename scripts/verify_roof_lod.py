#!/usr/bin/env python3
"""Dach-/LOD-Abnahme: M5.3-Dachokklusion plus aktuelle M6-Agenten-LOD.

Die alte Dachprobe sitzt nicht mehr im M5-Verifier. Diese Abnahme startet
denselben M5.2-Beleg und einen frischen M6-LOD-Lauf; sie prüft die Dachdaten
und die vier aktuellen Zoomstufen fail-closed.
"""
from __future__ import annotations

import json
import os
import struct
import subprocess
import sys
import tempfile
import zlib
from pathlib import Path

from roof_construction import check_roof_construction

ROOT = Path(__file__).resolve().parent.parent
HOST = ROOT / "host" / "build" / (
    "where-we-are-host.exe" if sys.platform == "win32" else "where-we-are-host"
)
M5_JSON = ROOT / "docs" / "09-planning" / "bilder" / "m5-live-build.json"
MATRIX = [(480, 270), (960, 540), (1920, 1080)]
LOD = [
    (0.20, "m6-agents-20.png", 8),
    (0.45, "m6-agents-45.png", 8),
    (1.00, "m6-agents-100.png", 1),
    (4.50, "m6-agents-450.png", 1),
]


def fail(errors: list[str], text: str) -> None:
    errors.append(text)


def run_host(mode: str, errors: list[str],
             extra_env: dict[str, str] | None = None) -> bool:
    if not HOST.exists():
        fail(errors, f"Host fehlt: {HOST}")
        return False
    env = os.environ.copy()
    if extra_env:
        env.update(extra_env)
    try:
        result = subprocess.run(
            [str(HOST), mode], cwd=ROOT, capture_output=True, text=True,
            timeout=180, env=env,
        )
    except (OSError, subprocess.TimeoutExpired) as exc:
        fail(errors, f"{mode} nicht ausführbar: {exc}")
        return False
    output = (result.stdout or "") + (result.stderr or "")
    if result.returncode != 0:
        fail(errors, f"{mode} Exit {result.returncode}: {output[-600:]}")
        return False
    return True


def load(path: Path, errors: list[str]) -> dict:
    try:
        value = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, ValueError) as exc:
        fail(errors, f"Beleg unlesbar {path}: {exc}")
        return {}
    return value if isinstance(value, dict) else {}


def png_size(path: Path, errors: list[str]) -> tuple[int, int] | None:
    try:
        raw = path.read_bytes()
    except OSError:
        fail(errors, f"Bild fehlt: {path}")
        return None
    if len(raw) < 24 or raw[:8] != b"\x89PNG\r\n\x1a\n":
        fail(errors, f"kein PNG: {path}")
        return None
    return struct.unpack(">II", raw[16:24])


def read_png(path: Path, errors: list[str]) \
        -> tuple[int, int, int, list[bytearray]] | None:
    try:
        data = path.read_bytes()
    except OSError:
        fail(errors, f"Bild fehlt: {path}")
        return None
    pos, width, height, color_type, idat = 8, 0, 0, 0, b""
    while pos + 12 <= len(data):
        length = struct.unpack(">I", data[pos:pos + 4])[0]
        kind = data[pos + 4:pos + 8]
        body = data[pos + 8:pos + 8 + length]
        pos += 12 + length
        if kind == b"IHDR":
            width, height, depth, color_type, _, _, interlace = \
                struct.unpack(">IIBBBBB", body)
            if depth != 8 or color_type not in (2, 6) or interlace != 0:
                fail(errors, f"PNG-Format nicht lesbar: {path}")
                return None
        elif kind == b"IDAT":
            idat += body
        elif kind == b"IEND":
            break
    bpp = 4 if color_type == 6 else 3
    stride = width * bpp
    try:
        raw = zlib.decompress(idat)
    except zlib.error as exc:
        fail(errors, f"PNG-Daten unlesbar {path}: {exc}")
        return None
    rows: list[bytearray] = []
    previous = bytearray(stride)
    offset = 0
    for _ in range(height):
        filter_type = raw[offset]
        offset += 1
        row = bytearray(raw[offset:offset + stride])
        offset += stride
        for i in range(stride):
            left = row[i - bpp] if i >= bpp else 0
            above = previous[i]
            upper_left = previous[i - bpp] if i >= bpp else 0
            if filter_type == 1:
                row[i] = (row[i] + left) & 255
            elif filter_type == 2:
                row[i] = (row[i] + above) & 255
            elif filter_type == 3:
                row[i] = (row[i] + (left + above) // 2) & 255
            elif filter_type == 4:
                estimate = left + above - upper_left
                pa = abs(estimate - left)
                pb = abs(estimate - above)
                pc = abs(estimate - upper_left)
                predictor = left if pa <= pb and pa <= pc else (
                    above if pb <= pc else upper_left)
                row[i] = (row[i] + predictor) & 255
            elif filter_type != 0:
                fail(errors, f"PNG-Filter {filter_type}: {path}")
                return None
        rows.append(row)
        previous = row
    return width, height, bpp, rows


def png_pixel(path: Path, point: object, errors: list[str]) -> tuple | None:
    if (not isinstance(point, list) or len(point) != 2
            or not all(isinstance(value, int) for value in point)):
        fail(errors, f"Messpunkt fehlt: {path}")
        return None
    image = read_png(path, errors)
    if image is None:
        return None
    width, height, bpp, rows = image
    x, y = point
    if not (0 <= x < width and 0 <= y < height):
        fail(errors, f"Messpunkt ausserhalb {x},{y}: {path}")
        return None
    return tuple(rows[y][x * bpp:x * bpp + 3])


def check_png(path: Path, expected: tuple[int, int],
              errors: list[str]) -> None:
    size = png_size(path, errors)
    if size is not None and size != expected:
        fail(errors, f"Bildgroesse {size[0]}x{size[1]} statt "
                     f"{expected[0]}x{expected[1]}: {path}")


def check_matrix(data: dict, errors: list[str]) -> None:
    matrix = data.get("roofMatrix")
    if not isinstance(matrix, list) or len(matrix) != 3:
        fail(errors, "Dachmatrix fehlt oder ist nicht 3-stufig")
        return
    for index, entry in enumerate(matrix):
        if not isinstance(entry, dict):
            fail(errors, f"Dachmatrix[{index}] ist kein Objekt")
            continue
        expected = MATRIX[index]
        if (entry.get("width"), entry.get("height")) != expected:
            fail(errors, f"Dachmatrix[{index}] Metadaten falsch")
        path_text = entry.get("path")
        if not isinstance(path_text, str):
            fail(errors, f"Dachmatrix[{index}] Pfad fehlt")
        else:
            check_png(ROOT / path_text, expected, errors)


def check_roof(errors: list[str]) -> None:
    data = load(M5_JSON, errors)
    if not data:
        return
    if not str(data.get("slice", "")).startswith("M5.2"):
        fail(errors, "M5.2/M5.3-Beleg fehlt")
    roof = data.get("roofOrder")
    if not isinstance(roof, dict):
        fail(errors, "Dachordnung fehlt")
        return
    if roof.get("order") != "actors->roofs":
        fail(errors, "Dachreihenfolge nicht actors->roofs")
    if roof.get("roofsAfterActors") is not True:
        fail(errors, "Dach wird nicht nach den Akteuren gezeichnet")
    if not isinstance(roof.get("suppressed"), int) or roof["suppressed"] <= 0:
        fail(errors, "keine Figur unter solidem Fern-Dach")
    if roof.get("available") is not True or roof.get("different") is not True:
        fail(errors, "Dach/Akteur-Probe nicht getrennt")
    roof_pixel, actor_pixel = roof.get("roofPixel"), roof.get("actorPixel")
    if (not isinstance(roof_pixel, list) or len(roof_pixel) != 3
            or not isinstance(actor_pixel, list) or len(actor_pixel) != 3):
        fail(errors, "Dach-/Akteurpixel fehlen")
        return
    if roof_pixel == actor_pixel:
        fail(errors, "Dachpixel gleich Akteurpixel")
    check_png(ROOT / str(data.get("roofImage")), (1920, 1080), errors)
    check_png(ROOT / str(data.get("roofControl")), (480, 270), errors)
    check_matrix(data, errors)
    matrix = data.get("roofMatrix") or []
    if len(matrix) == 3 and isinstance(roof.get("roofPoint"), list):
        actual_roof = png_pixel(ROOT / str(matrix[0].get("path", "")),
                                roof.get("roofPoint"), errors)
        actual_actor = png_pixel(ROOT / str(data.get("roofControl")),
                                 roof.get("actorPoint"), errors)
        expected_roof = tuple(roof_pixel)
        expected_actor = tuple(actor_pixel)
        if actual_roof is not None and actual_roof != expected_roof:
            fail(errors, f"Dachpixel im PNG {actual_roof} statt {expected_roof}")
        if actual_actor is not None and actual_actor != expected_actor:
            fail(errors, f"Akteurpixel im PNG {actual_actor} statt {expected_actor}")
    image = read_png(ROOT / str(matrix[0].get("path", "")), errors) \
        if len(matrix) == 3 else None
    check_roof_construction(data.get("roofConstruction"), image, errors)


def check_lod(base: Path, errors: list[str]) -> None:
    data = load(base / "m6-live.json", errors)
    if not data:
        return
    if data.get("slice") != "M6.5" or data.get("citizenCount") != 20:
        fail(errors, "M6-LOD-Beleg nennt nicht 20 Buerger")
    rows = data.get("lod")
    if not isinstance(rows, list) or len(rows) != 4:
        fail(errors, "M6-LOD hat nicht vier Zoomstufen")
        return
    for row, (zoom, name, stride) in zip(rows, LOD):
        if not isinstance(row, dict):
            fail(errors, f"LOD-Eintrag {name} ist kein Objekt")
            continue
        if abs(float(row.get("zoom", -1)) - zoom) > 1e-9:
            fail(errors, f"LOD-Zoom {row.get('zoom')} statt {zoom}")
        path = Path(str(row.get("path")))
        if path.name != name:
            fail(errors, f"LOD-Pfad {row.get('path')!r} statt {name}")
        if row.get("stride") != stride:
            fail(errors, f"LOD-Stride bei {zoom}: {row.get('stride')} statt {stride}")
        visible, drawn = row.get("visible"), row.get("drawn")
        if not (isinstance(visible, int) and isinstance(drawn, int)
                and 0 <= drawn <= visible <= 20):
            fail(errors, f"LOD-Zaehler bei {zoom}: {visible}/{drawn}")
            continue
        if zoom < 1.0 and drawn >= visible:
            fail(errors, f"Fern-LOD bei {zoom} zeichnet nicht ausgeduennt")
        if zoom >= 1.0 and drawn != visible:
            fail(errors, f"Nah-LOD bei {zoom} zeichnet nicht alle")
        check_png(path, (1920, 1080), errors)
    if not (isinstance(data.get("hash"), str) and len(data["hash"]) == 64):
        fail(errors, "M6-Hash fehlt")


def main() -> int:
    errors: list[str] = []
    if not run_host("--m52-check", errors):
        return 1
    with tempfile.TemporaryDirectory(prefix="roof-lod-") as temp:
        base = Path(temp)
        if run_host("--m6-check", errors, {"M6_OUT_DIR": base.as_posix()}):
            check_lod(base, errors)
        check_roof(errors)
    if errors:
        for error in errors:
            print(f"FAIL {error}")
        return 1
    print("PASS Roof-LOD: Dachokklusion und getrennte Pixel; "
          "M6-LOD 20/45/100/450")
    return 0


if __name__ == "__main__":
    sys.exit(main())
