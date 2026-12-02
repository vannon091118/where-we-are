"""Baut den Laufzeit-Atlas aus JSON-Zeichnungen und einer globalen Palette.

Quelle bleibt JSON. Ausgabe sind atlas.png, atlas.bin und manifest.json unter
build/assets/. Der Host liest nur diese Ausgabe. Der Build ist deterministisch:
gleiche Quellen ergeben dieselben Bytes.
"""

from __future__ import annotations

import json
import struct
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
ATLAS_ROOT = ROOT / "assets/atlas"
DRAWINGS_ROOT = ROOT / "assets/drawings"
OUT = ROOT / "build/assets"
PALETTE_PATH = ATLAS_ROOT / "base-palette.json"
CATALOG_PATH = ATLAS_ROOT / "catalog.json"
ATLAS_WIDTH = 512
PADDING = 1
MAX_FRAMES = 16
MAGIC = b"WWAT"
VERSION = 1
RECORD_SIZE = 160
ID_SIZE = 40


class AssetError(Exception):
    pass


def hex_rgba(value: str, where: str) -> tuple[int, int, int, int]:
    if not isinstance(value, str) or not value.startswith("#") or len(value) != 7:
        raise AssetError(f"{where}: Farbe ist kein #rrggbb: {value!r}")
    try:
        return (int(value[1:3], 16), int(value[3:5], 16), int(value[5:7], 16), 255)
    except ValueError as exc:
        raise AssetError(f"{where}: Farbe unlesbar: {value!r}") from exc


def load_palette() -> dict[str, tuple[int, int, int, int]]:
    data = json.loads(PALETTE_PATH.read_text(encoding="utf-8"))
    if data.get("transparent", ".") != ".":
        raise AssetError("Palette: transparent muss '.' sein")
    colors = data.get("colors")
    if not isinstance(colors, dict) or not colors:
        raise AssetError("Palette: colors fehlt")
    allowed = set("123456789abcdefghijklmnopqrstuv")
    if set(colors) != allowed:
        raise AssetError("Palette: Schlüssel müssen 1-9 und a-v sein")
    return {key: hex_rgba(value, f"Palette {key}") for key, value in colors.items()}


def load_drawing(path: Path) -> dict:
    data = json.loads(path.read_text(encoding="utf-8"))
    where = path.relative_to(ROOT).as_posix()
    if not isinstance(data.get("id"), str) or not data["id"]:
        raise AssetError(f"{where}: id fehlt")
    if data.get("schemaVersion", 1) != 1:
        raise AssetError(f"{where}: schemaVersion ist nicht 1")
    if data.get("palette", "base") != "base":
        raise AssetError(f"{where}: palette muss 'base' sein")
    width, height = data.get("width"), data.get("height")
    if not isinstance(width, int) or not isinstance(height, int) or width <= 0 or height <= 0:
        raise AssetError(f"{where}: width/height ungültig")
    if width > ATLAS_WIDTH:
        raise AssetError(f"{where}: width {width} passt nicht in den Atlas")
    anchor = data.get("anchor", {})
    ax, ay = anchor.get("x"), anchor.get("y")
    if not isinstance(ax, int) or not isinstance(ay, int) or not (0 <= ax <= width and 0 <= ay <= height):
        raise AssetError(f"{where}: anchor liegt außerhalb der Zeichnung")
    frames = data.get("frames")
    if not isinstance(frames, list) or not 1 <= len(frames) <= MAX_FRAMES:
        raise AssetError(f"{where}: 1..{MAX_FRAMES} Frames erwartet")
    cleaned = []
    for index, frame in enumerate(frames):
        duration = frame.get("durationMs")
        if not isinstance(duration, int) or duration <= 0 or duration > 60000:
            raise AssetError(f"{where}: Frame {index} hat keine gültige Dauer")
        pixels = frame.get("pixels")
        if not isinstance(pixels, list) or len(pixels) != height:
            raise AssetError(f"{where}: Frame {index} hat nicht {height} Zeilen")
        for row_index, row in enumerate(pixels):
            if not isinstance(row, str) or len(row) != width:
                raise AssetError(f"{where}: Frame {index}, Zeile {row_index} ist nicht {width} Zeichen breit")
        cleaned.append({"durationMs": duration, "pixels": pixels})
    return {
        "id": data["id"],
        "display": data.get("display", data["id"]),
        "width": width,
        "height": height,
        "anchor": {"x": ax, "y": ay},
        "frames": cleaned,
        "source": where,
    }


def collect_drawings() -> list[dict]:
    catalog = json.loads(CATALOG_PATH.read_text(encoding="utf-8"))
    if catalog.get("schemaVersion") != 1:
        raise AssetError("catalog.json: schemaVersion ist nicht 1")
    entries = []
    seen: set[str] = set()
    for entry in catalog.get("drawings", []):
        path = ATLAS_ROOT / entry["file"]
        drawing = load_drawing(path)
        if drawing["id"] != entry.get("id"):
            raise AssetError(f"{path}: id stimmt nicht mit catalog.json überein")
        if drawing["id"] in seen:
            raise AssetError(f"doppelte id: {drawing['id']}")
        seen.add(drawing["id"])
        entries.append(drawing)
    # Figuren und freie Zeichnungen ergänzen. Der Atlas gewinnt bei gleicher id;
    # assets/drawings/world ist die ältere Quelle derselben Stättenzeichnungen.
    for path in sorted(DRAWINGS_ROOT.rglob("*.json")):
        drawing = load_drawing(path)
        if drawing["id"] in seen:
            continue
        seen.add(drawing["id"])
        entries.append(drawing)
    # Richtungsclips und Farbvarianten werden aus denselben Pixelquellen
    # generiert, die auch das Asset-Labor rendert. Keine PNG-Zweitquelle.
    from build_human_variants import build_assets
    for drawing in build_assets(ROOT):
        if drawing["id"] in seen:
            continue
        seen.add(drawing["id"])
        entries.append(drawing)
    entries.sort(key=lambda item: (-item["height"], -item["width"], item["id"]))
    return entries


def pack(entries: list[dict]) -> tuple[int, list[dict]]:
    x = y = shelf = 0
    placements = []
    for drawing in entries:
        frame_width = drawing["width"]
        frame_height = drawing["height"]
        box_width = frame_width * len(drawing["frames"])
        if x + box_width > ATLAS_WIDTH:
            x = 0
            y += shelf + PADDING
            shelf = 0
        if box_width > ATLAS_WIDTH:
            raise AssetError(f"{drawing['id']}: Animationsbreite passt nicht in den Atlas")
        placements.append({
            "drawing": drawing,
            "x": x,
            "y": y,
            "w": box_width,
            "h": frame_height,
            "frameW": frame_width,
            "frameH": frame_height,
        })
        x += box_width + PADDING
        shelf = max(shelf, frame_height)
    height = max((place["y"] + place["h"] for place in placements), default=1)
    return height, placements


def render_atlas(height: int, placements: list[dict], palette: dict[str, tuple[int, int, int, int]]) -> bytes:
    pixels = [[(0, 0, 0, 0) for _ in range(ATLAS_WIDTH)] for _ in range(height)]
    for place in placements:
        drawing = place["drawing"]
        frame_width = place["frameW"]
        for frame_index, frame in enumerate(drawing["frames"]):
            base_x = place["x"] + frame_index * frame_width
            for row_index, row in enumerate(frame["pixels"]):
                for col_index, char in enumerate(row):
                    if char == ".":
                        continue
                    pixels[place["y"] + row_index][base_x + col_index] = palette[char]
    raw = bytearray()
    for row in pixels:
        raw.append(0)
        for red, green, blue, alpha in row:
            raw.extend((red, green, blue, alpha))
    return png_bytes(ATLAS_WIDTH, height, bytes(raw))


def png_chunk(kind: bytes, data: bytes) -> bytes:
    body = kind + data
    return struct.pack(">I", len(data)) + body + struct.pack(">I", zlib.crc32(body) & 0xFFFFFFFF)


def png_bytes(width: int, height: int, raw: bytes) -> bytes:
    header = struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0)
    return (
        b"\x89PNG\r\n\x1a\n"
        + png_chunk(b"IHDR", header)
        + png_chunk(b"IDAT", zlib.compress(raw, 9))
        + png_chunk(b"IEND", b"")
    )


def write_index(placements: list[dict]) -> bytes:
    out = bytearray(struct.pack("<4sII", MAGIC, VERSION, len(placements)))
    for place in placements:
        drawing = place["drawing"]
        durations = [frame["durationMs"] for frame in drawing["frames"]]
        durations += [0] * (MAX_FRAMES - len(durations))
        record = struct.pack(
            "<40s9i16i",
            drawing["id"].encode("ascii")[:ID_SIZE - 1],
            place["x"], place["y"], place["w"], place["h"],
            place["frameW"], place["frameH"], len(drawing["frames"]),
            drawing["anchor"]["x"], drawing["anchor"]["y"],
            *durations,
        )
        out.extend(record)
        out.extend(b"\0" * (RECORD_SIZE - len(record)))
    return bytes(out)


def main() -> int:
    palette = load_palette()
    entries = collect_drawings()
    height, placements = pack(entries)
    OUT.mkdir(parents=True, exist_ok=True)
    (OUT / "atlas.png").write_bytes(render_atlas(height, placements, palette))
    (OUT / "atlas.bin").write_bytes(write_index(placements))
    manifest = {
        "schemaVersion": 1,
        "palette": "base",
        "texture": "atlas.png",
        "index": "atlas.bin",
        "atlas": {"width": ATLAS_WIDTH, "height": height},
        "drawings": [
            {
                "id": place["drawing"]["id"],
                "display": place["drawing"]["display"],
                "source": place["drawing"]["source"],
                **({"generator": place["drawing"]["generator"]}
                   if place["drawing"].get("generator") else {}),
                "rect": {"x": place["x"], "y": place["y"], "w": place["w"], "h": place["h"]},
                "frame": {"w": place["frameW"], "h": place["frameH"], "count": len(place["drawing"]["frames"])},
                "anchor": place["drawing"]["anchor"],
                "durationsMs": [frame["durationMs"] for frame in place["drawing"]["frames"]],
            }
            for place in placements
        ],
    }
    (OUT / "manifest.json").write_text(json.dumps(manifest, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    print(f"Atlas: {len(entries)} Zeichnungen, {ATLAS_WIDTH}x{height}, {OUT.relative_to(ROOT)}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
