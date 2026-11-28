"""Erzeugt die Zeichnungen der Weltkarte (assets/atlas/welt) und ein Kontaktblatt.

Aufruf: python3 scripts/build_world_atlas.py [--sheet artifacts/weltkarte-assets.png]

Die Kacheln sind 16 x 16 und wiederholen sich über eine Region. Symbole sind
16 x 16 und werden über die Karte gelegt. Alles nennt nur Indizes der
Atlas-Palette (assets/atlas/base-palette.json).
"""
from __future__ import annotations

import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
ATLAS = ROOT / "assets" / "atlas"
CATALOG = ATLAS / "catalog.json"
PALETTE = json.loads((ATLAS / "base-palette.json").read_text(encoding="utf-8"))["colors"]


def grid(width: int = 16, height: int = 16) -> list[list[str]]:
    return [["." for _ in range(width)] for _ in range(height)]


def rows(g: list[list[str]]) -> list[str]:
    return ["".join(row) for row in g]


def put(g, x: int, y: int, ch: str) -> None:
    if 0 <= y < len(g) and 0 <= x < len(g[0]):
        g[y][x] = ch


def box(g, x0: int, y0: int, x1: int, y1: int, ch: str) -> None:
    for y in range(y0, y1 + 1):
        for x in range(x0, x1 + 1):
            put(g, x, y, ch)


def hline(g, y: int, x0: int, x1: int, ch: str) -> None:
    box(g, x0, y, x1, y, ch)


def speckle(g, ch: str, points: list[tuple[int, int]]) -> None:
    for x, y in points:
        put(g, x, y, ch)


def karte_ebene() -> list[list[str]]:
    g = grid()
    box(g, 0, 0, 15, 15, "o")
    speckle(g, "t", [(2, 3), (3, 3), (9, 2), (13, 4), (5, 8), (6, 8), (11, 9),
                     (1, 12), (2, 12), (8, 13), (14, 11), (4, 15), (12, 15)])
    speckle(g, "7", [(7, 5), (10, 6), (3, 10), (9, 11), (13, 14)])
    return g


def karte_wald() -> list[list[str]]:
    g = grid()
    box(g, 0, 0, 15, 15, "n")
    for y0, x0 in ((0, 0), (0, 8), (8, 4)):
        box(g, x0 + 1, y0 + 1, x0 + 5, y0 + 4, "o")
    speckle(g, "7", [(1, 2), (3, 2), (2, 4), (9, 3), (12, 2), (11, 5),
                     (5, 9), (7, 10), (6, 12), (13, 9), (14, 12), (2, 12)])
    return g


def karte_huegel() -> list[list[str]]:
    g = grid()
    box(g, 0, 0, 15, 15, "t")
    for y, x0, x1 in ((2, 1, 5), (4, 9, 14), (8, 2, 7), (11, 8, 13), (13, 0, 4)):
        hline(g, y, x0, x1, "j")
        hline(g, y + 1, x0 + 1, x1, "7")
    speckle(g, "o", [(6, 3), (12, 6), (4, 10), (15, 2), (0, 7)])
    return g


def karte_berg() -> list[list[str]]:
    g = grid()
    box(g, 0, 0, 15, 15, "q")
    for y, x0, x1 in ((1, 2, 9), (3, 7, 14), (6, 0, 6), (9, 8, 15), (12, 3, 10)):
        hline(g, y, x0, x1, "h")
        hline(g, y + 1, x0 + 1, x1, "f")
        hline(g, y + 2, x0 + 1, x1 - 1, "g")
    speckle(g, "7", [(0, 15), (15, 15), (5, 5), (11, 11)])
    return g


def karte_kueste() -> list[list[str]]:
    g = grid()
    box(g, 0, 0, 15, 15, "e")
    box(g, 0, 0, 15, 4, "c")
    hline(g, 5, 0, 15, "k")
    for x in range(0, 16, 3):
        hline(g, 7 + (x % 4), x, min(15, x + 1), "u")
    for x in range(1, 16, 4):
        hline(g, 12, x, min(15, x + 1), "u")
    speckle(g, "q", [(2, 2), (7, 1), (11, 3), (14, 0)])
    return g


def karte_moor() -> list[list[str]]:
    g = grid()
    box(g, 0, 0, 15, 15, "d")
    for x0, y0 in ((0, 2), (8, 1), (3, 9), (11, 10)):
        box(g, x0 + 1, y0 + 1, x0 + 4, y0 + 3, "e")
    speckle(g, "t", [(1, 6), (6, 1), (12, 5), (5, 13), (14, 8), (9, 14)])
    speckle(g, "7", [(0, 0), (15, 15), (7, 7)])
    return g


def karawane(second: bool) -> list[list[str]]:
    g = grid()
    box(g, 2, 8, 9, 11, "j")
    box(g, 2, 8, 9, 8, "i")
    box(g, 3, 9, 4, 9, "a")
    box(g, 7, 9, 8, 9, "a")
    box(g, 11, 6, 13, 11, "6")
    put(g, 14, 5, "6")
    put(g, 10, 5, "i")
    if second:
        put(g, 3, 13, "p")
        put(g, 4, 13, "j")
        put(g, 7, 13, "j")
        put(g, 8, 13, "p")
    else:
        put(g, 3, 13, "j")
        put(g, 4, 13, "p")
        put(g, 7, 13, "p")
        put(g, 8, 13, "j")
    put(g, 5, 12, "i")
    put(g, 6, 12, "i")
    return g


def ereignis_wetter() -> list[list[str]]:
    g = grid()
    box(g, 3, 3, 11, 6, "q")
    box(g, 4, 2, 9, 2, "h")
    box(g, 2, 5, 12, 6, "g")
    for x, y in ((4, 8), (6, 10), (8, 8), (10, 10), (5, 12), (9, 12)):
        put(g, x, y, "u")
        put(g, x, y + 1, "e")
    return g


def ereignis_wachstum() -> list[list[str]]:
    g = grid()
    box(g, 7, 7, 8, 12, "t")
    box(g, 3, 5, 6, 6, "t")
    box(g, 9, 5, 12, 6, "t")
    box(g, 5, 3, 7, 4, "9")
    box(g, 9, 3, 11, 4, "9")
    hline(g, 13, 4, 11, "7")
    hline(g, 14, 5, 10, "j")
    return g


def ereignis_ueberfall() -> list[list[str]]:
    g = grid()
    for i in range(9):
        put(g, 3 + i, 3 + i, "h")
        put(g, 4 + i, 3 + i, "q")
        put(g, 12 - i, 3 + i, "h")
        put(g, 11 - i, 3 + i, "q")
    box(g, 6, 9, 9, 10, "i")
    put(g, 7, 10, "v")
    put(g, 8, 10, "v")
    hline(g, 13, 5, 10, "f")
    return g


def ereignis_anschluss() -> list[list[str]]:
    g = grid()
    box(g, 4, 2, 4, 13, "i")
    box(g, 5, 2, 10, 6, "u")
    box(g, 6, 3, 9, 5, "e")
    box(g, 3, 13, 6, 13, "a")
    put(g, 7, 4, "k")
    return g


def banner_eigen() -> list[list[str]]:
    g = grid()
    box(g, 4, 1, 4, 14, "i")
    box(g, 5, 2, 11, 7, "l")
    box(g, 6, 3, 10, 6, "j")
    box(g, 3, 14, 6, 14, "a")
    put(g, 8, 4, "m")
    return g


DRAWINGS = [
    ("karte-ebene", "Karte: Ebene", karte_ebene, 1),
    ("karte-wald", "Karte: Wald", karte_wald, 1),
    ("karte-huegel", "Karte: Hügel", karte_huegel, 1),
    ("karte-berg", "Karte: Gebirge", karte_berg, 1),
    ("karte-kueste", "Karte: Küste", karte_kueste, 1),
    ("karte-moor", "Karte: Moor", karte_moor, 1),
    ("karawane", "Karawane auf der Weltkarte", karawane, 2),
    ("ereignis-wetter", "Ereignis: Unwetter", ereignis_wetter, 1),
    ("ereignis-wachstum", "Ereignis: Wachstum", ereignis_wachstum, 1),
    ("ereignis-ueberfall", "Ereignis: Überfall", ereignis_ueberfall, 1),
    ("ereignis-anschluss", "Ereignis: Anschluss", ereignis_anschluss, 1),
    ("banner-eigen", "Banner der eigenen Region", banner_eigen, 1),
]


def build() -> list[dict]:
    entries = []
    for drawing_id, display, painter, frame_count in DRAWINGS:
        frames = []
        for index in range(frame_count):
            g = painter(True) if frame_count > 1 and index == 1 else painter(0) if frame_count > 1 else painter()
            frames.append({"durationMs": 420 if frame_count > 1 else 1000, "pixels": rows(g)})
        data = {
            "id": drawing_id,
            "display": display,
            "width": 16,
            "height": 16,
            "palette": "base",
            "anchor": {"x": 8, "y": 8},
            "frames": frames,
        }
        path = ATLAS / "welt" / f"{drawing_id}.json"
        path.write_text(json.dumps(data, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
        entries.append({"id": drawing_id, "display": display, "group": "welt",
                        "file": f"welt/{drawing_id}.json", "span": [1, 1], "place": "nw",
                        "siteId": None})
    return entries


def write_catalog(catalog: dict) -> None:
    """Eine Zeile je Zeichnung. Der Katalog bleibt lesbar und die Datei kurz genug
    für die Hotzone-Regel; sortierte Schlüssel machen Diffs vergleichbar."""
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


def update_catalog(entries: list[dict]) -> None:
    catalog = json.loads(CATALOG.read_text(encoding="utf-8"))
    known = {item["id"] for item in catalog["drawings"]}
    added = [entry for entry in entries if entry["id"] not in known]
    if added:
        catalog["drawings"].extend(added)
    write_catalog(catalog)


def contact_sheet(target: Path) -> None:
    """PNG ohne Fremdbibliothek: eigenes Minimum an PNG-Schreiben."""
    import struct
    import zlib

    scale = 6
    cols = 6
    tiles = [json.loads((ATLAS / "welt" / f"{drawing_id}.json").read_text(encoding="utf-8"))
             for drawing_id, *_ in DRAWINGS]
    width = cols * 16 * scale
    height = ((len(tiles) + cols - 1) // cols) * 16 * scale
    pixels = [[(24, 26, 22)] * width for _ in range(height)]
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
        target = Path(sys.argv[sys.argv.index("--sheet") + 1])
        contact_sheet(ROOT / target)
        print(f"Kontaktblatt: {target}")
    print(f"{len(entries)} Zeichnungen der Weltkarte geschrieben")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
