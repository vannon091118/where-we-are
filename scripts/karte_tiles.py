"""Zeichnungen der Weltkarte: Gelände als kachelbare 16 x 16-Kacheln.

Jede Kachel nennt nur Indizes der Atlas-Palette (`assets/atlas/base-palette.json`).
Kacheln sind so gezeichnet, dass sie aneinanderliegen: gleiche Grundtöne, Rand
ohne harte Kante, Struktur in der Fläche. Die Ränder für Ufer, Wald, Fels, Sand
und Sumpf sind durchscheinend und werden über die Nachbarkachel gelegt.

Aufruf über `scripts/build_world_atlas.py`.
"""
from __future__ import annotations

W, H = 16, 16


def grid() -> list[list[str]]:
    return [["." for _ in range(W)] for _ in range(H)]


def rows(g: list[list[str]]) -> list[str]:
    return ["".join(row) for row in g]


def put(g, x: int, y: int, ch: str) -> None:
    if 0 <= y < H and 0 <= x < W:
        g[y][x] = ch


def box(g, x0: int, y0: int, x1: int, y1: int, ch: str) -> None:
    for y in range(max(0, y0), min(H - 1, y1) + 1):
        for x in range(max(0, x0), min(W - 1, x1) + 1):
            g[y][x] = ch


def hline(g, y: int, x0: int, x1: int, ch: str) -> None:
    box(g, x0, y, x1, y, ch)


def dither(g, x0: int, y0: int, x1: int, y1: int, ch: str, step: int = 2, offset: int = 0) -> None:
    """Schachbrettartige Streuung: bricht Flächen, ohne ein Muster zu wiederholen."""
    for y in range(max(0, y0), min(H - 1, y1) + 1):
        for x in range(max(0, x0), min(W - 1, x1) + 1):
            if (x + y + offset) % step == 0:
                g[y][x] = ch


def dots(g, points: list[tuple[int, int]], ch: str) -> None:
    for x, y in points:
        put(g, x, y, ch)


# ---------- Gras ----------

def gras(variant: int) -> list[list[str]]:
    """Wiese mit kurzen Halmen: heller Halm, dunkler Fuß, kein Raster."""
    g = grid()
    box(g, 0, 0, 15, 15, "8")
    halme = {
        0: [(1, 12), (2, 11), (5, 6), (6, 5), (9, 13), (10, 12), (13, 3), (14, 2),
            (4, 2), (11, 7), (3, 8), (8, 9), (12, 14), (0, 5), (7, 0), (15, 8)],
        1: [(0, 3), (1, 2), (4, 9), (5, 8), (8, 4), (9, 3), (12, 11), (13, 10),
            (2, 14), (6, 13), (10, 0), (14, 6), (3, 6), (7, 10), (11, 15), (15, 1)],
        2: [(2, 4), (3, 3), (7, 12), (8, 11), (12, 6), (13, 5), (5, 1), (9, 7),
            (1, 9), (14, 13), (6, 8), (10, 14), (0, 12), (4, 15), (11, 2), (15, 10)],
    }[variant]
    for x, y in halme:
        put(g, x, y, "9")
        put(g, x, y + 1, "7")
    dots(g, [(3, 12), (9, 2), (12, 8), (6, 6), (0, 8), (14, 4)], "t")
    return g


# ---------- Acker ----------

def acker(variant: int) -> list[list[str]]:
    """Bestelltes Land: gepflügte Erde, helle Krume, dunkle Furchensohle.
    Die Furchen sind gepunktet, damit die Kachel in jeder Größe weich bleibt."""
    g = grid()
    box(g, 0, 0, 15, 15, "a")
    dither(g, 0, 0, 15, 15, "b", 3, 1)
    if variant == 0:
        for y in (3, 7, 11, 15):
            for x in range(1, 16, 2 + (y % 3)):
                put(g, x, y, "b")
                put(g, x + 1, y, "j")
    else:
        for x in (3, 7, 11, 15):
            for y in range(1, 16, 3):
                put(g, x, y, "b")
                put(g, x, y + 1, "j")
    dots(g, [(2, 5), (9, 2), (13, 9), (5, 13), (11, 14)], "3")
    dots(g, [(6, 6), (14, 4), (1, 9)], "c")
    return g


# ---------- Wald ----------

def wald(variant: int) -> list[list[str]]:
    """Waldboden mit Kronen: Licht oben links, Schatten unten rechts."""
    g = grid()
    box(g, 0, 0, 15, 15, "5")
    dither(g, 0, 0, 15, 15, "7", 3, 0)
    crowns = {
        0: [(2, 3), (9, 2), (5, 9), (12, 10)],
        1: [(1, 2), (6, 1), (11, 3), (3, 8), (8, 7), (13, 9), (6, 13), (12, 14)],
        2: [(4, 4), (11, 5), (2, 11), (9, 12)],
    }[variant]
    for cx, cy in crowns:
        box(g, cx, cy - 1, cx + 2, cy + 1, "o")
        put(g, cx, cy - 1, "9")
        put(g, cx + 1, cy - 1, "9")
        put(g, cx, cy + 1, "n")
        put(g, cx + 2, cy + 1, "n")
    if variant == 2:
        box(g, 6, 6, 9, 8, "8")
        dots(g, [(6, 6), (9, 6), (7, 7)], "9")
    return g


# ---------- Hügel ----------

def huegel(variant: int) -> list[list[str]]:
    """Welliges Land: Rücken mit Lichtkante oben und Schatten unten."""
    g = grid()
    box(g, 0, 0, 15, 15, "8")
    dither(g, 0, 0, 15, 15, "t", 3, 1)
    ridges = {
        0: [(1, 4, 9), (7, 9, 14)],
        1: [(0, 2, 6), (5, 8, 12), (10, 13, 15)],
        2: [(2, 3, 8), (9, 10, 15)],
    }[variant]
    for y, x0, x1 in ridges:
        hline(g, y, x0, x1, "9")
        hline(g, y + 1, x0 + 1, x1, "8")
        hline(g, y + 2, x0 + 1, x1 - 1, "7")
        put(g, x0, y + 1, "7")
    if variant == 1:
        dots(g, [(8, 5), (3, 12)], "g")
    if variant == 2:
        box(g, 11, 3, 13, 5, "g")
        put(g, 11, 3, "h")
        put(g, 13, 5, "f")
    return g


# ---------- Berge ----------

def berg(variant: int) -> list[list[str]]:
    """Fels: Grate, helle Kammlinie, dunkler Schatten, wenig Schnee."""
    g = grid()
    box(g, 0, 0, 15, 15, "g")
    dither(g, 0, 0, 15, 15, "f", 3, 2)
    ridges = {
        0: [(2, 2, 12), (6, 1, 7), (10, 5, 14)],
        1: [(1, 8, 15), (8, 0, 6), (13, 7, 12)],
    }[variant]
    for y, x0, x1 in ridges:
        hline(g, y, x0, x1, "h")
        hline(g, y + 1, x0, x1, "q")
        hline(g, y + 2, x0 + 1, x1 - 1, "f")
    if variant == 0:
        dots(g, [(4, 0), (5, 1), (11, 3)], "s")
    else:
        dots(g, [(2, 6), (9, 11), (13, 4)], "s")
    dots(g, [(0, 15), (15, 15), (7, 8)], "7")
    return g


# ---------- Sand ----------

def sand(variant: int) -> list[list[str]]:
    """Trockener Sand mit Dünenlinien; die feuchte Fassung liegt am Ufer."""
    g = grid()
    base = "c" if variant == 0 else "b"
    box(g, 0, 0, 15, 15, base)
    if variant == 0:
        dither(g, 0, 0, 15, 15, "k", 4, 1)
        for y, x0, x1 in ((3, 2, 11), (8, 0, 7), (12, 6, 15)):
            hline(g, y, x0, x1, "k")
            hline(g, y + 1, x0 + 1, x1, "b")
        dots(g, [(1, 6), (13, 2), (9, 10)], "s")
    else:
        dither(g, 0, 0, 15, 15, "a", 3, 0)
        for y, x0, x1 in ((2, 0, 9), (7, 4, 15), (12, 1, 8)):
            hline(g, y, x0, x1, "c")
        dots(g, [(4, 4), (11, 9), (6, 14)], "k")
    return g


# ---------- Wasser ----------

def wasser(variant: int) -> list[list[str]]:
    """Wasser: ruhige Fläche mit kurzen Wellenlinien, Tiefe als dunkle Flecken."""
    g = grid()
    base = "e" if variant == 0 else "d"
    box(g, 0, 0, 15, 15, base)
    if variant == 0:
        dots(g, [(3, 2), (4, 2), (10, 3), (11, 3), (6, 7), (7, 7), (13, 8),
                 (1, 11), (2, 11), (9, 12), (14, 14), (5, 14)], "u")
        dots(g, [(0, 5), (12, 1), (7, 5), (2, 9), (11, 13)], "d")
    else:
        dots(g, [(2, 3), (3, 3), (9, 2), (5, 8), (6, 8), (12, 9), (0, 13), (8, 14)], "e")
        dots(g, [(4, 6), (10, 5), (14, 2), (1, 9)], "e")
    return g


def wasser_ufer() -> list[list[str]]:
    """Wasser dicht am Land: Schaumkante oben, darunter tiefes Wasser."""
    g = grid()
    box(g, 0, 0, 15, 15, "e")
    dither(g, 0, 0, 15, 15, "d", 3, 0)
    dots(g, [(0, 0), (2, 0), (4, 0), (7, 0), (9, 0), (12, 0), (15, 0)], "u")
    dots(g, [(1, 1), (5, 1), (10, 1), (14, 1)], "u")
    hline(g, 2, 0, 15, "d")
    hline(g, 6, 2, 9, "u")
    hline(g, 10, 8, 14, "u")
    return g


# ---------- Sumpf ----------

def sumpf(variant: int) -> list[list[str]]:
    """Moor: Wasserlöcher, Bulten, Röhricht. Tritt nur im feuchten Land auf."""
    g = grid()
    box(g, 0, 0, 15, 15, "d")
    dither(g, 0, 0, 15, 15, "e", 3, 0)
    pools = {0: [(2, 4), (9, 9)], 1: [(6, 3), (1, 10), (12, 12)]}[variant]
    for cx, cy in pools:
        box(g, cx, cy, cx + 3, cy + 1, "e")
        put(g, cx, cy, "d")
        put(g, cx + 3, cy + 1, "d")
    bulten = {0: [(5, 6), (12, 4), (3, 12)], 1: [(9, 6), (4, 8), (13, 3), (7, 13)]}[variant]
    for x, y in bulten:
        box(g, x, y, x + 1, y + 1, "7")
        put(g, x, y, "9")
    dots(g, [(1, 1), (8, 2), (14, 7), (6, 11), (11, 14), (2, 15)], "t")
    return g


# ---------- Ränder (durchscheinend, werden über die Nachbarkachel gelegt) ----------

def ufersaum() -> list[list[str]]:
    """Landseite am Wasser: nasser Sand, Kies, ein Saum aus Schaum."""
    g = grid()
    dots(g, [(0, 1), (3, 1), (6, 1), (9, 1), (12, 1), (15, 1)], "u")
    hline(g, 2, 0, 15, "k")
    hline(g, 3, 0, 15, "c")
    hline(g, 4, 0, 15, "c")
    hline(g, 5, 0, 15, "b")
    dither(g, 0, 6, 15, 9, "b", 2, 1)
    dots(g, [(2, 6), (11, 7), (6, 8)], "k")
    return g


def wassersaum() -> list[list[str]]:
    """Wasserseite am Land: Schaumlinie, flacheres Wasser, Übergang zur Tiefe."""
    g = grid()
    dots(g, [(0, 0), (2, 0), (5, 0), (8, 0), (11, 0), (14, 0)], "u")
    hline(g, 1, 0, 15, "e")
    hline(g, 2, 0, 15, "e")
    dither(g, 0, 3, 15, 5, "d", 2, 0)
    return g


def waldrand() -> list[list[str]]:
    """Waldkante: einzelne Kronen greifen auf die Wiese über."""
    g = grid()
    dither(g, 0, 3, 15, 6, "5", 2, 1)
    for cx in (1, 6, 11):
        box(g, cx, 4, cx + 2, 6, "o")
        put(g, cx, 4, "9")
        put(g, cx + 1, 4, "9")
        put(g, cx + 2, 6, "n")
    dots(g, [(0, 7), (4, 7), (9, 7), (13, 7), (15, 5)], "7")
    return g


def steinrand() -> list[list[str]]:
    """Felskante: Geröll und eine helle Kammkante zum flacheren Land."""
    g = grid()
    box(g, 2, 3, 7, 5, "g")
    box(g, 9, 4, 14, 6, "g")
    put(g, 2, 3, "h")
    put(g, 9, 4, "h")
    hline(g, 6, 2, 7, "f")
    hline(g, 7, 9, 14, "f")
    dither(g, 0, 6, 15, 9, "g", 3, 0)
    dots(g, [(1, 8), (8, 8), (15, 7), (5, 9)], "f")
    return g


def sandrand() -> list[list[str]]:
    """Sandkante: der Sand läuft in Tropfen ins Gras aus."""
    g = grid()
    hline(g, 3, 0, 15, "c")
    dither(g, 0, 4, 15, 6, "c", 2, 0)
    dither(g, 0, 5, 15, 8, "k", 4, 1)
    dots(g, [(2, 7), (7, 7), (13, 7), (4, 8), (10, 8)], "c")
    return g


def sumpfrand() -> list[list[str]]:
    """Sumpfkante: nasse Flecken und Röhricht am Übergang zum trockenen Land."""
    g = grid()
    dither(g, 0, 3, 15, 6, "d", 2, 1)
    dither(g, 0, 5, 15, 8, "e", 3, 0)
    dots(g, [(1, 4), (6, 3), (11, 5), (14, 4), (3, 7), (9, 7), (13, 7)], "t")
    return g


# ---------- Aufbau: was in den Atlas kommt ----------

TILES: list[tuple[str, str, object]] = [
    ("karte-gras-1", "Karte: Gras, Halme", lambda: gras(0)),
    ("karte-gras-2", "Karte: Gras, dichter", lambda: gras(1)),
    ("karte-gras-3", "Karte: Gras, dunkel", lambda: gras(2)),
    ("karte-acker-1", "Karte: Acker, Furchen quer", lambda: acker(0)),
    ("karte-acker-2", "Karte: Acker, Furchen längs", lambda: acker(1)),
    ("karte-wald-1", "Karte: Wald, Kronen", lambda: wald(0)),
    ("karte-wald-2", "Karte: Wald, dicht", lambda: wald(1)),
    ("karte-wald-3", "Karte: Wald, Lichtung", lambda: wald(2)),
    ("karte-huegel-1", "Karte: Hügel, Rücken", lambda: huegel(0)),
    ("karte-huegel-2", "Karte: Hügel, wellig", lambda: huegel(1)),
    ("karte-huegel-3", "Karte: Hügel, Fels im Gras", lambda: huegel(2)),
    ("karte-berg-1", "Karte: Berg, Grate", lambda: berg(0)),
    ("karte-berg-2", "Karte: Berg, scharf", lambda: berg(1)),
    ("karte-sand-1", "Karte: Sand, Dünen", lambda: sand(0)),
    ("karte-sand-2", "Karte: Sand, feucht", lambda: sand(1)),
    ("karte-wasser-1", "Karte: Wasser, offen", lambda: wasser(0)),
    ("karte-wasser-2", "Karte: Wasser, tief", lambda: wasser(1)),
    ("karte-wasser-ufer", "Karte: Wasser am Ufer", wasser_ufer),
    ("karte-sumpf-1", "Karte: Sumpf, Bulten", lambda: sumpf(0)),
    ("karte-sumpf-2", "Karte: Sumpf, Wasserlöcher", lambda: sumpf(1)),
    ("karte-ufersaum", "Karte: Ufersaum, Landseite", ufersaum),
    ("karte-wassersaum", "Karte: Wassersaum, Wasserseite", wassersaum),
    ("karte-waldrand", "Karte: Waldrand", waldrand),
    ("karte-steinrand", "Karte: Felskante", steinrand),
    ("karte-sandrand", "Karte: Sandkante", sandrand),
    ("karte-sumpfrand", "Karte: Sumpfkante", sumpfrand),
]


def drawings() -> list[dict]:
    """Zeichnungen im Atlasformat: 16 x 16, Anker in der Mitte, eine Dauer."""
    out = []
    for ident, display, build in TILES:
        out.append({
            "id": ident,
            "display": display,
            "width": W,
            "height": H,
            "palette": "base",
            "anchor": {"x": 8, "y": 8},
            "frames": [{"durationMs": 1000, "pixels": rows(build())}],
        })
    return out
