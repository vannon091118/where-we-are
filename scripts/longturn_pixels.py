"""PNG lesen und reine Belegfarben zaehlen.

Die Meilenstein-Bilder tragen ihre Zahlen als Formen: ein 4x4-Punkt je
Buerger (Pink), ein 5x5-Punkt je Raum (Cyan), ein 6x6-Marker je eigener
Region (Orange), Tote als roter und Ankuenfte als gelber Balken. Der
Verifier vergleicht diese Formen mit playthrough.json.
"""
import hashlib
import struct
import zlib
from collections import deque
from pathlib import Path

PINK = (255, 105, 180)
CYAN = (0, 255, 255)
ORANGE = (255, 140, 0)
RED = (255, 0, 0)
YELLOW = (255, 255, 0)


def png_lesen(path):
    """Gibt (breite, hoehe, bpp, zeilen) zurueck; zeilen sind bytearray."""
    data = Path(path).read_bytes()
    if not data.startswith(b"\x89PNG\r\n\x1a\n"):
        return 0, 0, 0, []
    pos, idat, breite, hoehe, ctype = 8, b"", 0, 0, 0
    while pos + 8 <= len(data):
        laenge = struct.unpack(">I", data[pos:pos + 4])[0]
        art = data[pos + 4:pos + 8]
        stueck = data[pos + 8:pos + 8 + laenge]
        if art == b"IHDR":
            breite, hoehe = struct.unpack(">II", stueck[:8])
            ctype = stueck[9]
        elif art == b"IDAT":
            idat += stueck
        elif art == b"IEND":
            break
        pos += 12 + laenge
    if not breite or not hoehe or not idat or ctype not in (2, 6):
        return 0, 0, 0, []
    bpp = 4 if ctype == 6 else 3
    roh = zlib.decompress(idat)
    stride = breite * bpp
    vorher = bytearray(stride)
    zeilen = []
    for y in range(hoehe):
        start = y * (stride + 1)
        typ = roh[start]
        zeile = bytearray(roh[start + 1:start + 1 + stride])
        if typ == 1:
            for i in range(bpp, stride):
                zeile[i] = (zeile[i] + zeile[i - bpp]) & 255
        elif typ == 2:
            for i in range(stride):
                zeile[i] = (zeile[i] + vorher[i]) & 255
        elif typ == 3:
            for i in range(stride):
                links = zeile[i - bpp] if i >= bpp else 0
                zeile[i] = (zeile[i] + ((links + vorher[i]) >> 1)) & 255
        elif typ == 4:
            for i in range(stride):
                a = zeile[i - bpp] if i >= bpp else 0
                b = vorher[i]
                c = vorher[i - bpp] if i >= bpp else 0
                p = a + b - c
                pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
                pr = a if (pa <= pb and pa <= pc) else (b if pb <= pc else c)
                zeile[i] = (zeile[i] + pr) & 255
        zeilen.append(zeile)
        vorher = zeile
    return breite, hoehe, bpp, zeilen


def _punkte(zeilen, bpp, rgb):
    for y, zeile in enumerate(zeilen):
        for x in range(0, len(zeile), bpp):
            if zeile[x] == rgb[0] and zeile[x + 1] == rgb[1] \
                    and zeile[x + 2] == rgb[2]:
                yield x // bpp, y


def farbe_anzahl(zeilen, bpp, rgb):
    return sum(1 for _ in _punkte(zeilen, bpp, rgb))


def komponenten(zeilen, bpp, rgb, min_flaeche=4):
    """Zaehlt zusammenhaengende Farbflaechen (4-Nachbarn)."""
    punkte = set(_punkte(zeilen, bpp, rgb))
    anzahl = 0
    while punkte:
        start = punkte.pop()
        n = 1
        queue = deque([start])
        while queue:
            x, y = queue.popleft()
            for nx, ny in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)):
                if (nx, ny) in punkte:
                    punkte.remove((nx, ny))
                    n += 1
                    queue.append((nx, ny))
        if n >= min_flaeche:
            anzahl += 1
    return anzahl


def balken_breite(zeilen, bpp, rgb):
    xs = [x for x, _ in _punkte(zeilen, bpp, rgb)]
    return (max(xs) - min(xs) + 1) if xs else 0


def welt_anteil(zeilen, bpp, x0, y0, x1, y1):
    """Anteil nicht-schwarzer Pixel im Weltausschnitt."""
    gesamt = 0
    welt = 0
    for y in range(y0, min(y1, len(zeilen))):
        zeile = zeilen[y]
        for x in range(x0 * bpp, min(x1 * bpp, len(zeile)), bpp):
            gesamt += 1
            if zeile[x] > 20 or zeile[x + 1] > 20 or zeile[x + 2] > 20:
                welt += 1
    return (welt / gesamt) if gesamt else 0.0


def farben_anzahl(zeilen, bpp, grenze=24):
    """Grobe Farbvielfalt; genug, um einfarbige Frames abzulehnen."""
    farben = set()
    for zeile in zeilen[::8]:
        for x in range(0, len(zeile), bpp * 8):
            farben.add(bytes(zeile[x:x + 3]))
            if len(farben) > grenze:
                return len(farben)
    return len(farben)


def bild_hash(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()
