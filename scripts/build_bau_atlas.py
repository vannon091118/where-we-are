"""Schreibt den Gebäude-Kartensatz nach assets/atlas/gebaeude und in den Katalog.

Aufruf: python3 scripts/build_bau_atlas.py [--sheet artifacts/gebaeude-tiles.png]

Quelle ist `scripts/gebaeude_tiles.py`: 14 gezeichnete 16 x 16-Kacheln für
Wände, Böden, Türen, Einrichtung, Zäune, Wege, Gerüst und Marken. Der Katalog
bekommt eine Zeile je Zeichnung; Zeichnungen, die das Skript nicht mehr erzeugt,
fallen aus Katalog und Verzeichnis.
"""
from __future__ import annotations

import json
import struct
import sys
import zlib
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import dach_tiles  # noqa: E402  (liegt neben diesem Skript)
import gebaeude_tiles  # noqa: E402  (liegt neben diesem Skript)

ROOT = Path(__file__).resolve().parent.parent
ATLAS = ROOT / "assets" / "atlas"
CATALOG = ATLAS / "catalog.json"
PALETTE = json.loads((ATLAS / "base-palette.json").read_text(encoding="utf-8"))["colors"]
GROUP = "gebaeude"


def write_catalog(catalog: dict) -> None:
    """Eine Zeile je Zeichnung, sortierte Schlüssel: kurze Datei, lesbare Diffs."""
    body = []
    for key, value in catalog.items():
        if key == "drawings":
            items = ",\n".join(
                "    " + json.dumps(entry, ensure_ascii=False, sort_keys=True) for entry in value
            )
            body.append(f'  "drawings": [\n{items}\n  ]')
        else:
            body.append(f"  {key!r}: {json.dumps(value, ensure_ascii=False)}".replace("'", '"', 2))
    CATALOG.write_text("{\n" + ",\n".join(body) + "\n}\n", encoding="utf-8")


def build() -> list[dict]:
    entries = []
    for drawing in gebaeude_tiles.drawings() + dach_tiles.drawings():
        path = ATLAS / GROUP / f"{drawing['id']}.json"
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(json.dumps(drawing, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
        entries.append({
            "id": drawing["id"],
            "display": drawing["display"],
            "group": GROUP,
            "file": f"{GROUP}/{drawing['id']}.json",
            "span": [1, 1],
            "place": "nw",
            "siteId": None,
        })
    return entries


def update_catalog(entries: list[dict]) -> None:
    catalog = json.loads(CATALOG.read_text(encoding="utf-8"))
    produced = {entry["id"] for entry in entries}
    stale_ids = {item["id"] for item in catalog["drawings"]
                 if (item["id"].startswith("raum-") or item["id"].startswith("dach-"))
                 and item["id"] not in produced}
    kept = []
    for item in catalog["drawings"]:
        if item["id"] in stale_ids:
            stale = ATLAS / item["file"]
            if stale.exists():
                stale.unlink()
            continue
        kept.append(item)
    known = {item["id"] for item in kept}
    kept.extend(entry for entry in entries if entry["id"] not in known)
    catalog["drawings"] = kept
    write_catalog(catalog)


def contact_sheet(target: Path) -> None:
    """Kontaktblatt mit Schachbrett, damit durchscheinende Kacheln sichtbar sind."""
    scale = 6
    cols = 7
    tiles = [json.loads(path.read_text(encoding="utf-8"))
             for path in sorted((ATLAS / GROUP).glob("*.json"))
             if path.name.startswith(("raum-", "dach-"))]
    width = cols * 16 * scale
    height = ((len(tiles) + cols - 1) // cols) * 16 * scale
    pixels = [[(24, 26, 22)] * width for _ in range(height)]
    for y in range(height):
        for x in range(width):
            if ((x // 8) + (y // 8)) % 2 == 0:
                pixels[y][x] = (38, 42, 34)
    for index, drawing in enumerate(tiles):
        ox = (index % cols) * 16 * scale
        oy = (index // cols) * 16 * scale
        for y, row in enumerate(drawing["frames"][0]["pixels"]):
            for x, ch in enumerate(row):
                hex_value = PALETTE.get(ch)
                if not hex_value:
                    continue
                color = (int(hex_value[1:3], 16), int(hex_value[3:5], 16), int(hex_value[5:7], 16))
                for dy in range(scale):
                    for dx in range(scale):
                        pixels[oy + y * scale + dy][ox + x * scale + dx] = color

    raw = b"".join(b"\x00" + b"".join(bytes(pixel) for pixel in row) for row in pixels)

    def chunk(kind: bytes, data: bytes) -> bytes:
        return (struct.pack(">I", len(data)) + kind + data
                + struct.pack(">I", zlib.crc32(kind + data) & 0xFFFFFFFF))

    png = (b"\x89PNG\r\n\x1a\n"
           + chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0))
           + chunk(b"IDAT", zlib.compress(raw, 9))
           + chunk(b"IEND", b""))
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_bytes(png)


def main() -> int:
    entries = build()
    update_catalog(entries)
    if "--sheet" in sys.argv:
        contact_sheet(ROOT / sys.argv[sys.argv.index("--sheet") + 1])
    print(f"{len(entries)} Gebäudekacheln geschrieben")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
