"""Dachkacheln: Material und Rolle getrennt, ein Satz je Baustoff.

Drei Materialien mit eigener Farbe und Textur — Stroh (Wohnung), Ziegel
(Werkstatt), Schindel (Lager) — und je Material vier Rollen:

  Fläche   waagerechte Lagen, laufen ohne Fuge durch
  First    helle Kappe mit Schattenkante darunter
  Traufe   dunkler Überstand am Rand

Die Giebelseiten zeichnet `preview/lib/rooms.js` als zwei Pixel Kante, damit
die Lagen der Fläche nicht verdreht werden.

Die Form kommt aus `preview/lib/rooms.js`: Satteldach mit First für Wohnung
und Werkstatt, Pultdach für das Lager. Dazu Schornstein (Werkstatt) und
Ladeluke (Lager), die die Raumart schon im weiten Blick verraten.

Alle Kacheln sind 16 x 16, nur Indizes der Atlas-Palette, Licht von oben links.
Aufruf über `scripts/build_bau_atlas.py`.
"""
from __future__ import annotations

W, H = 16, 16


def grid() -> list[list[str]]:
    return [[c for c in "................"] for _ in range(H)]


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


# ---------- Stroh: heller, dichter Belag mit schrägen Halmen ----------

def stroh() -> list[list[str]]:
    """Reet: warme Fläche mit kurzen, schräg versetzten Halmstrichen.

    Die Striche laufen in Reihen, aber versetzt und dünn — in der Nahsicht
    liest sich das als Stroh, im weiten Blick bleibt es eine Fläche.
    """
    g = grid()
    box(g, 0, 0, 15, 15, "c")
    for y in range(16):
        for x in range((y % 4) * 2, 16, 4):
            put(g, x, y, "k")
            put(g, (x + 1) % 16, y, "m")
        for x in range(((y + 2) % 5) * 3, 16, 11):
            put(g, x, y, "s")
    for x, y in ((6, 2), (13, 7), (2, 11), (10, 14)):
        put(g, x, y, "i")
    return g


def stroh_first() -> list[list[str]]:
    """First aus Stroh: dunklere Kappe, die die beiden Dachflächen trennt."""
    g = stroh()
    hline(g, 4, 0, 15, "i")
    for y in range(5, 9):
        hline(g, y, 0, 15, "j")
    hline(g, 9, 0, 15, "a")
    hline(g, 10, 0, 15, "i")
    return g


def stroh_traufe() -> list[list[str]]:
    g = stroh()
    hline(g, 10, 0, 15, "j")
    hline(g, 11, 0, 15, "i")
    hline(g, 12, 0, 15, "a")
    hline(g, 13, 0, 15, "1")
    hline(g, 14, 0, 15, "a")
    for x in range(0, 16, 2):
        put(g, x, 12, "i")
        put(g, (x + 1) % 16, 14, "1")
    return g


# ---------- Ziegel: rote Reihen mit versetzten Fugen ----------

def ziegel() -> list[list[str]]:
    g = grid()
    box(g, 0, 0, 15, 15, "r")
    for band in range(4):
        y0 = band * 4
        hline(g, y0, 0, 15, "2")
        hline(g, y0 + 3, 0, 15, "4")
        for x in range(band % 2 * 2, 16, 4):
            for y in range(y0, y0 + 4):
                put(g, x, y, "4")
    return g


def ziegel_first() -> list[list[str]]:
    """Firstziegel: glatte rote Kappe, darunter eine harte Schattenkante."""
    g = ziegel()
    hline(g, 4, 0, 15, "4")
    for y in range(5, 9):
        hline(g, y, 0, 15, "r")
    hline(g, 9, 0, 15, "1")
    hline(g, 10, 0, 15, "3")
    return g


def ziegel_traufe() -> list[list[str]]:
    g = ziegel()
    hline(g, 10, 0, 15, "4")
    hline(g, 11, 0, 15, "1")
    hline(g, 12, 0, 15, "3")
    hline(g, 13, 0, 15, "1")
    hline(g, 14, 0, 15, "3")
    return g


# ---------- Schindel: Holz mit feinen Stößen ----------

def schindel() -> list[list[str]]:
    g = grid()
    box(g, 0, 0, 15, 15, "b")
    for band in range(4):
        y0 = band * 4
        hline(g, y0, 0, 15, "j")
        hline(g, y0 + 1, 0, 15, "i")
        for x in range(band % 2, 16, 4):
            for y in range(y0 + 2, y0 + 4):
                put(g, x, y, "i")
    return g


def schindel_first() -> list[list[str]]:
    """Firstbohle: eine helle Diele, darunter der Schatten der Kante."""
    g = schindel()
    hline(g, 4, 0, 15, "j")
    for y in range(5, 9):
        hline(g, y, 0, 15, "j")
    hline(g, 9, 0, 15, "3")
    hline(g, 10, 0, 15, "1")
    return g


def schindel_traufe() -> list[list[str]]:
    g = schindel()
    hline(g, 10, 0, 15, "i")
    hline(g, 11, 0, 15, "3")
    hline(g, 12, 0, 15, "a")
    hline(g, 13, 0, 15, "1")
    hline(g, 14, 0, 15, "3")
    for x in range(0, 16, 2):
        put(g, x, 12, "i")
    return g


# ---------- Aufbauten ----------

def schornstein() -> list[list[str]]:
    """Steinerner Schornstein mit Rauch: Werkstatt."""
    g = grid()
    box(g, 5, 5, 10, 13, "g")
    box(g, 6, 6, 9, 12, "q")
    box(g, 6, 7, 9, 9, "1")
    hline(g, 5, 4, 11, "h")
    hline(g, 13, 4, 11, "f")
    for y in range(5, 14):
        put(g, 5, y, "h")
        put(g, 10, y, "f")
    for x, y in ((7, 3), (8, 2), (9, 4), (8, 5)):
        put(g, x, y, "g")
    return g


def luke() -> list[list[str]]:
    """Ladeluke im Pultdach: Rahmen und offener Deckel, Lager."""
    g = grid()
    box(g, 3, 5, 12, 10, "a")
    box(g, 4, 6, 11, 9, "i")
    hline(g, 6, 5, 11, "b")
    hline(g, 7, 5, 11, "j")
    hline(g, 8, 5, 11, "i")
    hline(g, 5, 3, 12, "j")
    vline(g, 3, 5, 10, "b")
    vline(g, 12, 5, 10, "3")
    for x in (5, 8, 11):
        put(g, x, 9, "c")
    return g


MATERIALS = (("stroh", "Stroh", stroh, stroh_first, stroh_traufe),
             ("ziegel", "Ziegel", ziegel, ziegel_first, ziegel_traufe),
             ("schindel", "Schindel", schindel, schindel_first, schindel_traufe))

TILES = []
for _id, _display, _field, _first, _eave in MATERIALS:
    TILES.append((f"dach-{_id}", f"Dach, {_display}, Fläche", _field))
    TILES.append((f"dach-{_id}-first", f"Dach, {_display}, First", _first))
    TILES.append((f"dach-{_id}-traufe", f"Dach, {_display}, Traufe", _eave))
TILES.append(("dach-schornstein", "Dach, Schornstein", schornstein))
TILES.append(("dach-luke", "Dach, Ladeluke", luke))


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
