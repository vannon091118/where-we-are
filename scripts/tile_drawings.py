"""Atlas-Form der 16 x 16-Kachelkataloge: eine Zeichnung je Kachel."""


def drawings(tiles, width, height, rows) -> list[dict]:
    out = []
    for ident, display, build in tiles:
        out.append({
            "id": ident,
            "display": display,
            "width": width,
            "height": height,
            "palette": "base",
            "anchor": {"x": 8, "y": 8},
            "frames": [{"durationMs": 1000, "pixels": rows(build())}],
        })
    return out
