"""Geländevarianten: mehrere Zeichnungen je Fläche gegen die Kachelwiederholung.

Die Grundkacheln (`grass`, `grass-tuft`, `grass-dry`, `forest-floor`, `sand`)
bleiben, wie sie sind. Dazu kommen Varianten mit anderem Muster, gleicher
Grundfarbe und ohne Kante: beim Backen wählt `preview/lib/terrain.js` je Feld
deterministisch anhand der Feldkoordinate dieselbe Variante. So bleibt die Welt
reproduzierbar, und große Flächen zeigen kein wiederkehrendes Muster.

Aufruf über `scripts/build_gelaende_atlas.py`.
"""
from __future__ import annotations

W, H = 16, 16


def grid(base: str = ".") -> list[list[str]]:
    return [[base for _ in range(W)] for _ in range(H)]


def rows(g: list[list[str]]) -> list[str]:
    return ["".join(row) for row in g]


def put(g, x: int, y: int, ch: str) -> None:
    if 0 <= y < H and 0 <= x < W:
        g[y][x] = ch


def box(g, x0: int, y0: int, x1: int, y1: int, ch: str) -> None:
    for y in range(max(0, y0), min(H - 1, y1) + 1):
        for x in range(max(0, x0), min(W - 1, x1) + 1):
            g[y][x] = ch


def dots(g, points, ch: str) -> None:
    for x, y in points:
        put(g, x, y, ch)


# ---------- Gras: zwei Muster, gleiche Grundfarbe ----------

def grass_clover() -> list[list[str]]:
    """Gras mit Klee: kleine Blattgruppen aus drei hellen Punkten."""
    g = grid("8")
    for cx, cy in ((2, 3), (9, 2), (5, 9), (12, 11), (3, 14), (13, 6)):
        dots(g, [(cx, cy + 1), (cx - 1, cy + 2), (cx + 1, cy + 2), (cx, cy + 2)], "o")
        put(g, cx, cy, "9")
    for x, y in ((7, 1), (14, 0), (1, 8), (10, 7), (6, 13), (15, 9), (8, 15)):
        dots(g, [(x, y), (x, y + 1)], "7")
    return g


def grass_patch() -> list[list[str]]:
    """Gras mit hellem Hof: weicher Fleck, der über die Kante läuft.

    Kein geschlossener Kreis — der Rand ist ausgefranst und die Fläche mit
    dunklen Halmen durchsetzt, sonst wiederholt sich ein Motiv statt Gras.
    """
    g = grid("8")
    for y in range(16):
        for x in range(16):
            far = ((x - 5) ** 2 + (y - 10) ** 2) ** 0.5
            wobble = ((x * 7 + y * 11) % 4) * 0.45
            if far < 6.4 - wobble:
                g[y][x] = "t" if (x * 3 + y * 5) % 5 else "8"
            elif far < 7.6 - wobble:
                g[y][x] = "t" if (x + y) % 3 else "8"
            elif (x * 5 + y * 3) % 19 == 0:
                g[y][x] = "9"
    for x, y in ((3, 8), (6, 12), (9, 7), (4, 13), (11, 4)):
        put(g, x, y, "7")
    return g


def grass_tuft_alt() -> list[list[str]]:
    """Gras mit Büscheln, andere Ecken und dichtere Horste."""
    g = grid("8")
    for cx, cy in ((3, 2), (11, 5), (6, 12), (14, 14)):
        box(g, cx - 1, cy, cx + 1, cy + 3, "t")
        dots(g, [(cx, cy), (cx - 1, cy + 2), (cx + 1, cy + 2)], "7")
        put(g, cx, cy + 1, "9")
    for x, y in ((0, 6), (8, 8), (2, 10), (13, 1), (9, 14)):
        dots(g, [(x, y), (x, y + 1), (x, y - 1)], "t")
    return g


def grass_dry_alt() -> list[list[str]]:
    """Trockengras: lange Halme statt kurzer Striche."""
    g = grid("9")
    for x, y0, y1 in ((2, 1, 6), (7, 4, 10), (12, 0, 5), (4, 9, 15), (10, 11, 15), (14, 7, 12)):
        for y in range(y0, y1 + 1):
            put(g, x + (y // 4), y, "t")
    for x, y in ((1, 3), (6, 2), (9, 8), (13, 13), (5, 12)):
        dots(g, [(x, y), (x + 1, y + 2)], "8")
    for x, y in ((3, 7), (11, 3), (15, 10), (8, 13)):
        dots(g, [(x, y), (x, y + 1)], "c")
    return g


def forest_alt() -> list[list[str]]:
    """Waldboden, dichter: Blätterhaufen und Wurzeln."""
    g = grid("7")
    for cx, cy in ((3, 4), (10, 2), (7, 10), (13, 13)):
        dots(g, [(cx, cy), (cx + 1, cy), (cx, cy + 1), (cx - 1, cy + 1)], "5")
        put(g, cx + 1, cy + 1, "o")
    for x, y in ((5, 5), (12, 7), (2, 12), (9, 14)):
        dots(g, [(x, y), (x + 1, y + 1), (x + 2, y + 1)], "n")
    for x, y in ((0, 0), (15, 4), (6, 15), (8, 6)):
        put(g, x, y, "i")
    return g


def sand_alt() -> list[list[str]]:
    """Sand mit Rippeln: wellige Linien statt Punkte."""
    g = grid("c")
    for y in range(2, 16, 5):
        for x in range(16):
            put(g, x, y + (x % 4 < 2), "s")
            put(g, (x + 2) % 16, y + 2 + (x % 3 == 0), "b")
    for x, y in ((1, 7), (9, 1), (6, 12), (14, 9)):
        put(g, x, y, "2")
    return g



# ---------- Zusätzliche Bodentexturen und transparente Animationen ----------

def grass_wildflower() -> list[list[str]]:
    """Grasfläche mit kleinen, räumlich verteilten Wildblumen."""
    g = grid("8")
    for x, y in ((2, 3), (11, 2), (7, 8), (13, 12), (3, 14)):
        put(g, x, y, "t")
        put(g, x, y - 1, "m")
        put(g, x - 1, y - 2, "s")
        put(g, x + 1, y - 2, "s")
        put(g, x, y - 3, "m")
    for x, y in ((5, 1), (9, 5), (1, 10), (10, 14), (15, 7), (6, 12)):
        put(g, x, y, "7")
    return g


def forest_roots() -> list[list[str]]:
    """Dunkler Waldboden mit flachen Wurzeln und Laub."""
    g = grid("7")
    for x in range(16):
        if 2 <= x <= 6:
            put(g, x, 4 + (x // 3), "n")
        if 8 <= x <= 14:
            put(g, x, 11 - (x // 5), "n")
    for x, y in ((2, 2), (4, 9), (8, 3), (12, 6), (14, 14), (6, 13)):
        dots(g, [(x, y), (x + 1, y), (x, y + 1)], "5")
        put(g, x + 1, y + 1, "o")
    for x, y in ((1, 6), (10, 9), (5, 1), (13, 3), (8, 14)):
        put(g, x, y, "i")
    return g


def sand_pebbles() -> list[list[str]]:
    """Warmer Sand mit vereinzelten Kieseln und feinen Lichtpunkten."""
    g = grid("c")
    for x, y in ((2, 2), (8, 4), (13, 2), (5, 8), (11, 11), (2, 14), (14, 14)):
        put(g, x, y, "b")
        put(g, x + 1, y, "a")
        put(g, x, y + 1, "s")
    for x, y in ((5, 1), (10, 7), (1, 9), (7, 13), (14, 8), (4, 15)):
        put(g, x, y, "s")
    for y in range(0, 16, 5):
        for x in range((y // 5) % 3, 16, 7):
            put(g, x, y, "b")
    return g


def grass_wind_frames() -> list[list[list[str]]]:
    """Vier transparente Frames: Grasbüschel neigen sich im Wind."""
    frames = []
    bends = (-1, 0, 1, 0)
    for bend in bends:
        g = grid(".")
        for base_x, height, weight in ((3, 5, 0), (8, 7, 1), (13, 4, -1)):
            for step in range(height):
                y = 15 - step
                drift = int(round(bend * step / 3.0))
                x = base_x + drift + (weight if step > 3 else 0)
                put(g, x, y, "t" if step < height - 2 else "9")
            tip_x = base_x + int(round(bend * height / 3.0))
            put(g, tip_x - 1, 15 - height + 1, "o")
            put(g, tip_x + 1, 15 - height + 2, "o")
        frames.append(g)
    return frames


def water_glint_frames() -> list[list[list[str]]]:
    """Vier transparente Wasserreflexe, die über eine Kachel wandern."""
    frames = []
    patterns = (
        ((1, 3, 3), (9, 6, 4), (4, 12, 3)),
        ((3, 4, 3), (11, 5, 3), (6, 11, 4)),
        ((5, 3, 4), (2, 8, 3), (10, 12, 4)),
        ((3, 2, 3), (7, 7, 4), (12, 10, 3)),
    )
    for phase, streaks in enumerate(patterns):
        g = grid(".")
        for x, y, width in streaks:
            for offset in range(width):
                put(g, x + offset, y, "u" if offset != width // 2 else "s")
            put(g, x + (phase % width), y + 1, "u")
        frames.append(g)
    return frames


# ---------- Wasser: gleiche Fläche, andere Wellenlage ----------

def water(deep: bool, phase: int) -> list[list[str]]:
    """Wasser mit gestreuten Wellen: dieselbe Tiefe, andere Lage der Kämme.

    Die Funken liegen nach einem festen Zufallsstrom aus der Phase, nicht in
    Reihen — Reihen hätten auf großen Flächen diagonale Linien ergeben.
    """
    g = grid("d" if deep else "e")
    value = 1 + phase * 7919
    for y in range(16):
        for x in range(16):
            value = (value * 1103515245 + 12345) & 0x7FFFFFFF
            roll = value / 0x7FFFFFFF
            if roll < 0.12:
                g[y][x] = "u"
            elif roll < 0.15:
                g[y][x] = "e" if deep else "d"
    return g


def water_shallow_b() -> list[list[str]]:
    return water(False, 3)


def water_shallow_c() -> list[list[str]]:
    return water(False, 5)


def water_deep_b() -> list[list[str]]:
    return water(True, 2)


def water_deep_c() -> list[list[str]]:
    return water(True, 6)


def water_shallow_d() -> list[list[str]]:
    return water(False, 9)


def water_deep_d() -> list[list[str]]:
    return water(True, 11)


TILES = [
    ("grass-b", "Gras, Klee", grass_clover),
    ("grass-c", "Gras, Fleck", grass_patch),
    ("grass-tuft-b", "Gras mit Büscheln, Horste", grass_tuft_alt),
    ("grass-dry-b", "Trockengras, Halme", grass_dry_alt),
    ("forest-floor-b", "Waldboden, Laub", forest_alt),
    ("sand-b", "Sand, Rippeln", sand_alt),
    ("water-shallow-b", "Flaches Wasser, Wellen versetzt", water_shallow_b),
    ("water-shallow-c", "Flaches Wasser, ruhig", water_shallow_c),
    ("water-deep-b", "Tiefes Wasser, Wellen versetzt", water_deep_b),
    ("water-deep-c", "Tiefes Wasser, ruhig", water_deep_c),
    ("water-shallow-d", "Flaches Wasser, offen", water_shallow_d),
    ("water-deep-d", "Tiefes Wasser, offen", water_deep_d),
    ("grass-wildflower", "Gras mit Wildblumen", grass_wildflower),
    ("forest-floor-roots", "Waldboden mit Wurzeln", forest_roots),
    ("sand-pebbles", "Sand mit Kieseln", sand_pebbles),
    ("grass-wind", "Gras im Wind, transparent animiert", grass_wind_frames),
    ("water-glint", "Wasserreflexe, transparent animiert", water_glint_frames),
]


def drawings() -> list[dict]:
    out = []
    animated = {
        "grass-wind": (grass_wind_frames, 220),
        "water-glint": (water_glint_frames, 240),
    }
    for ident, display, build in TILES:
        if ident in animated:
            frame_builder, duration = animated[ident]
            frames = [
                {"durationMs": duration, "pixels": rows(frame)}
                for frame in frame_builder()
            ]
            anchor = {"x": 0, "y": 0}
        else:
            frames = [{"durationMs": 1000, "pixels": rows(build())}]
            anchor = {"x": 8, "y": 15}
        out.append({
            "id": ident,
            "display": display,
            "width": W,
            "height": H,
            "palette": "base",
            "anchor": anchor,
            "frames": frames,
        })
    return out
