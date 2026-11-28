"""Zeichnungen der Siedlung: Räume als kachelbare 16 x 16-Bausteine.

Dieselbe Materialsprache wie der Kartensatz: Lichtkante von oben links, Schatten
unten rechts, Struktur in der Fläche, nur Indizes der Atlas-Palette. Wände,
Böden, Wege und Zäune sind so gezeichnet, dass sie aneinanderliegen; Figuren und
Gerüste liegen durchscheinend über dem Boden.

Aufruf über `scripts/build_bau_atlas.py`.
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


def vline(g, x: int, y0: int, y1: int, ch: str) -> None:
    box(g, x, y0, x, y1, ch)


def dither(g, x0: int, y0: int, x1: int, y1: int, ch: str, step: int = 2, offset: int = 0) -> None:
    for y in range(max(0, y0), min(H - 1, y1) + 1):
        for x in range(max(0, x0), min(W - 1, x1) + 1):
            if (x + y + offset) % step == 0:
                g[y][x] = ch


def dots(g, points: list[tuple[int, int]], ch: str) -> None:
    for x, y in points:
        put(g, x, y, ch)


# ---------- Wände: Streifen am Feldrand, Licht von oben links ----------
# Wände liegen als 7 px breite Bänder auf der Kante eines Feldes: außen eine
# dunkle Silhouette, dann Lichtkante, dann Mauerwerk, innen Schatten. So bleibt
# der Boden eines Raums durchgehend, zwei Räume teilen sich eine Wandlinie.

BAND = 7


def wand_n() -> list[list[str]]:
    g = grid()
    box(g, 0, 0, 15, BAND - 1, "g")
    hline(g, 0, 0, 15, "1")
    hline(g, 1, 0, 15, "h")
    hline(g, 2, 0, 15, "q")
    for x in (3, 8, 12):
        vline(g, x, 3, 4, "f")
    dots(g, [(1, 3), (6, 3), (10, 4), (14, 3)], "h")
    hline(g, BAND - 1, 0, 15, "6")
    return g


def wand_s() -> list[list[str]]:
    g = grid()
    box(g, 0, H - BAND, 15, 15, "g")
    hline(g, H - BAND, 0, 15, "q")
    for x in (4, 9, 13):
        vline(g, x, H - BAND + 1, 13, "f")
    dots(g, [(2, H - 5), (7, H - 4), (11, H - 3), (15, H - 4)], "h")
    hline(g, 14, 0, 15, "6")
    hline(g, 15, 0, 15, "1")
    return g


def wand_w() -> list[list[str]]:
    g = grid()
    box(g, 0, 0, BAND - 1, 15, "g")
    vline(g, 0, 0, 15, "1")
    vline(g, 1, 0, 15, "h")
    vline(g, 2, 0, 15, "q")
    for y in (3, 8, 12):
        hline(g, y, 3, 4, "f")
    dots(g, [(3, 2), (3, 6), (4, 10), (3, 14)], "h")
    vline(g, BAND - 1, 0, 15, "6")
    return g


def wand_e() -> list[list[str]]:
    g = grid()
    box(g, W - BAND, 0, 15, 15, "g")
    vline(g, W - BAND, 0, 15, "q")
    for y in (4, 9, 13):
        hline(g, y, W - BAND + 1, 14, "f")
    dots(g, [(W - 5, 2), (W - 4, 7), (W - 3, 11), (W - 4, 15)], "h")
    vline(g, 14, 0, 15, "6")
    vline(g, 15, 0, 15, "1")
    return g


def wand_ecke() -> list[list[str]]:
    """Eckpfeiler: außen dunkle Kante, innen Quadermauer. Für die anderen Ecken gedreht."""
    g = grid()
    box(g, 0, 0, BAND + 2, BAND + 2, "g")
    hline(g, 0, 0, BAND + 2, "1")
    vline(g, 0, 0, BAND + 2, "1")
    hline(g, 1, 0, BAND + 2, "h")
    vline(g, 1, 0, BAND + 2, "h")
    hline(g, 2, 0, BAND + 1, "q")
    vline(g, 2, 0, BAND + 1, "q")
    box(g, BAND + 1, BAND + 1, BAND + 2, BAND + 2, "6")
    dots(g, [(3, 3), (4, 2), (5, 4)], "h")
    return g


# ---------- Boden und Tür ----------

def boden() -> list[list[str]]:
    """Dielen: Fugen versetzt, Licht oben auf jeder Diele."""
    g = grid()
    box(g, 0, 0, 15, 15, "a")
    for y in (3, 7, 11, 15):
        hline(g, y, 0, 15, "3")
        hline(g, y - 1, 0, 15, "b")
    for x, y0, y1 in ((5, 0, 2), (11, 4, 6), (3, 8, 10), (9, 12, 14)):
        vline(g, x, y0, y1, "3")
    dots(g, [(1, 1), (7, 5), (12, 9), (4, 13), (14, 2)], "j")
    dither(g, 0, 0, 15, 15, "i", 7, 2)
    return g


def tuer() -> list[list[str]]:
    """Tür in der Südwand: Steinrahmen, dunkler Durchgang, Holzflügel."""
    g = wand_s()
    box(g, 4, H - BAND, 11, 15, "f")
    box(g, 5, H - BAND + 1, 10, 15, "p")
    box(g, 6, H - BAND + 1, 9, 14, "i")
    vline(g, 6, H - BAND + 1, 14, "b")
    vline(g, 9, H - BAND + 1, 14, "3")
    put(g, 8, H - 4, "m")
    hline(g, 15, 6, 9, "c")
    return g


def boden_stein() -> list[list[str]]:
    """Werkstattboden: unregelmäßige Steinplatten mit Fugen."""
    g = grid()
    box(g, 0, 0, 15, 15, "f")
    for y, x0, x1 in ((5, 0, 6), (5, 8, 15), (10, 2, 9), (10, 12, 15)):
        hline(g, y, x0, x1, "6")
    for x, y0, y1 in ((7, 0, 4), (1, 6, 9), (10, 6, 9), (5, 11, 15), (13, 11, 15)):
        vline(g, x, y0, y1, "6")
    dots(g, [(2, 1), (9, 2), (13, 3), (4, 8), (12, 8), (8, 13), (2, 13)], "q")
    dots(g, [(6, 3), (11, 4), (3, 11), (14, 12), (9, 14)], "g")
    return g


# ---------- Einrichtung, durchscheinend ----------

def bett() -> list[list[str]]:
    g = grid()
    box(g, 2, 3, 12, 14, "b")
    box(g, 3, 4, 11, 13, "4")
    box(g, 3, 4, 6, 6, "s")
    hline(g, 10, 3, 11, "r")
    hline(g, 2, 2, 12, "j")
    vline(g, 2, 3, 14, "i")
    vline(g, 12, 3, 14, "3")
    hline(g, 15, 3, 11, "3")
    return g


def amboss() -> list[list[str]]:
    g = grid()
    box(g, 4, 4, 11, 7, "p")
    hline(g, 4, 4, 11, "q")
    box(g, 5, 8, 10, 9, "f")
    box(g, 6, 10, 9, 13, "a")
    hline(g, 14, 4, 11, "b")
    dots(g, [(3, 12), (12, 12)], "j")
    return g


def kiste() -> list[list[str]]:
    g = grid()
    box(g, 2, 5, 9, 13, "b")
    hline(g, 5, 2, 9, "j")
    hline(g, 9, 2, 9, "3")
    vline(g, 2, 5, 13, "i")
    vline(g, 9, 5, 13, "3")
    box(g, 11, 7, 14, 13, "b")
    hline(g, 7, 11, 14, "j")
    vline(g, 14, 7, 13, "3")
    dots(g, [(4, 11), (6, 6), (12, 11)], "c")
    return g


# ---------- Zaun, Weg, Gerüst, Marken ----------

def zaun() -> list[list[str]]:
    """Zaun: zwei durchlaufende Riegel und Pfosten. Riegel laufen über die Kachel."""
    g = grid()
    hline(g, 6, 0, 15, "3")
    hline(g, 7, 0, 15, "c")
    hline(g, 8, 0, 15, "b")
    hline(g, 10, 0, 15, "3")
    hline(g, 11, 0, 15, "c")
    hline(g, 12, 0, 15, "b")
    for x in (0, 7, 14):
        box(g, x, 3, x + 1, 14, "a")
        put(g, x, 3, "j")
        put(g, x + 1, 4, "3")
        box(g, max(0, x - 1), 14, min(15, x + 2), 15, "1")
    return g


def weg() -> list[list[str]]:
    """Fester Weg: Erde mit Kies, ohne Rand, damit Flächen zusammenwachsen."""
    g = grid()
    box(g, 0, 0, 15, 15, "b")
    dots(g, [(0, 0), (4, 0), (9, 0), (13, 0), (2, 1), (11, 1), (6, 2), (14, 3), (1, 3),
             (8, 4), (5, 5), (12, 5), (0, 6), (3, 7), (10, 7), (15, 8), (6, 8), (2, 9),
             (9, 10), (13, 10), (4, 11), (11, 12), (7, 12), (1, 13), (14, 14), (5, 14)], "a")
    dots(g, [(3, 2), (10, 3), (5, 6), (13, 7), (7, 9), (1, 11), (11, 14), (15, 4)], "c")
    dots(g, [(6, 4), (12, 12), (2, 8), (9, 13)], "g")
    return g


def weg_saum() -> list[list[str]]:
    """Übergang Weg zu Wiese: Kies und Gras, nur am Rand gezeichnet."""
    g = grid()
    hline(g, 0, 2, 13, "c")
    dots(g, [(0, 1), (5, 1), (9, 1), (15, 1), (3, 0), (12, 0)], "b")
    dots(g, [(1, 2), (7, 2), (13, 2), (4, 3), (10, 3)], "8")
    dots(g, [(2, 1), (8, 1), (14, 1)], "9")
    return g


def geruest() -> list[list[str]]:
    """Bauplatz: Pfosten, Streben, ein paar Bretter, obenauf nichts."""
    g = grid()
    for x, y in ((1, 1), (13, 1), (1, 12), (13, 12)):
        box(g, x, y, x + 1, y + 2, "a")
        put(g, x, y, "j")
    for i in range(11):
        put(g, 2 + i, 2 + i, "i")
        put(g, 13 - i, 2 + i, "i")
    hline(g, 7, 2, 13, "b")
    dots(g, [(4, 10), (5, 10), (6, 11), (10, 4), (11, 4), (8, 12), (9, 12)], "j")
    dots(g, [(3, 6), (12, 6), (7, 3), (7, 12)], "c")
    return g


def auswahl() -> list[list[str]]:
    """Auswahl: vier Klammern in der Ecke, Rest frei."""
    g = grid()
    for x, y, dx, dy in ((0, 0, 1, 1), (15, 0, -1, 1), (0, 15, 1, -1), (15, 15, -1, -1)):
        for step in range(4):
            put(g, x + dx * step, y, "m")
            put(g, x, y + dy * step, "m")
        put(g, x + dx, y + dy, "l")
    return g


def belegt() -> list[list[str]]:
    """Belegung: dichtes Kreuzmuster, das über jedem Boden lesbar bleibt."""
    g = grid()
    for y in range(1, 15, 4):
        for x in range(1, 15, 4):
            put(g, x + (y // 4) % 2 * 2, y, "v")
    dots(g, [(0, 0), (15, 0), (0, 15), (15, 15)], "v")
    return g


# ---------- Dach: der Baukörper im weiten Blick ----------
# Im weiten Blick deckt ein Dach den Grundriss; erst nah sieht man die Räume.
# Dieselbe Materialsprache: Licht oben, Schatten unten, Struktur in der Fläche.

def dach() -> list[list[str]]:
    """Strohdach: Schindelreihen mit Lichtkante und versetzten Stößen."""
    g = grid()
    box(g, 0, 0, 15, 15, "b")
    for row in range(4):
        y0 = row * 4
        hline(g, y0, 0, 15, "c")
        hline(g, y0 + 1, 0, 15, "i")
        for x in range(row % 2, 16, 3):
            put(g, x, y0 + 2, "a")
            put(g, (x + 1) % 16, y0 + 3, "j")
    dots(g, [(2, 2), (9, 6), (5, 10), (13, 14)], "a")
    return g


def dach_first() -> list[list[str]]:
    """First: helle Kammlinie in der Mitte, Schatten darunter, Schindeln außen."""
    g = dach()
    hline(g, 5, 0, 15, "c")
    hline(g, 6, 0, 15, "c")
    hline(g, 7, 0, 15, "j")
    hline(g, 8, 0, 15, "a")
    hline(g, 9, 0, 15, "i")
    dots(g, [(3, 5), (8, 5), (12, 6), (1, 6), (14, 5)], "s")
    return g


def dach_traufe() -> list[list[str]]:
    """Traufe: unterste Reihe mit dunkler Kante und Strohspitzen."""
    g = grid()
    box(g, 0, 0, 15, 8, "b")
    for y0 in (0, 4):
        hline(g, y0, 0, 15, "c")
        hline(g, y0 + 1, 0, 15, "i")
    hline(g, 8, 0, 15, "a")
    hline(g, 9, 0, 15, "1")
    hline(g, 10, 0, 15, "3")
    hline(g, 11, 0, 15, "1")
    for x in range(0, 16, 2):
        put(g, x, 10, "a")
        put(g, (x + 1) % 16, 12, "a")
    return g


TILES = [
    ("raum-wand-n", "Wand, Nordkante", wand_n),
    ("raum-wand-s", "Wand, Südkante", wand_s),
    ("raum-wand-w", "Wand, Westkante", wand_w),
    ("raum-wand-e", "Wand, Ostkante", wand_e),
    ("raum-wand-ecke", "Eckpfeiler", wand_ecke),
    ("raum-boden", "Dielenboden", boden),
    ("raum-boden-stein", "Steinboden", boden_stein),
    ("raum-tuer", "Tür in der Wand", tuer),
    ("raum-bett", "Bett", bett),
    ("raum-amboss", "Amboss", amboss),
    ("raum-kiste", "Kisten", kiste),
    ("raum-zaun", "Zaun", zaun),
    ("raum-weg", "Weg", weg),
    ("raum-weg-saum", "Wegsaum", weg_saum),
    ("raum-geruest", "Bauplatz-Gerüst", geruest),
    ("raum-auswahl", "Auswahlmarke", auswahl),
    ("raum-belegt", "Belegungsmarke", belegt),
    ("raum-dach", "Dach, Schindeln", dach),
    ("raum-dach-first", "Dach, First", dach_first),
    ("raum-dach-traufe", "Dach, Traufe", dach_traufe),
]


def drawings() -> list[dict]:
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
