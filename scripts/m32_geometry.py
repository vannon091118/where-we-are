#!/usr/bin/env python3
"""PNG-Dekodierung und Rechteckprüfungen für den M3.2-Verifier.

Der Pixel-SHA läuft über das dekodierte RGBA, nicht über die PNG-Datei.
Die Geometriehelfer prüfen Rects, Textgrenzen und Überlappungen.
"""
from __future__ import annotations

import struct
import zlib
from pathlib import Path


def decode_rgba(path: Path) -> tuple[int, int, bytes]:
    blob = path.read_bytes()
    if blob[:8] != b"\x89PNG\r\n\x1a\n":
        raise ValueError("keine PNG-Signatur")
    pos, ihdr, idat = 8, None, b""
    while pos < len(blob):
        length = struct.unpack(">I", blob[pos:pos + 4])[0]
        kind = blob[pos + 4:pos + 8]
        chunk = blob[pos + 8:pos + 8 + length]
        pos += 12 + length
        if kind == b"IHDR":
            ihdr = struct.unpack(">IIBBBBB", chunk)
        elif kind == b"IDAT":
            idat += chunk
        elif kind == b"IEND":
            break
    if ihdr is None:
        raise ValueError("IHDR fehlt")
    width, height, depth, color, comp, filt, interlace = ihdr
    if (depth, color, comp, filt, interlace) != (8, 6, 0, 0, 0):
        raise ValueError(f"erwartet RGBA8 ohne Interlace, gefunden {ihdr}")
    raw = zlib.decompress(idat)
    stride = width * 4
    out = bytearray(height * stride)
    previous = bytearray(stride)
    pos = 0
    for row_index in range(height):
        filter_type = raw[pos]
        pos += 1
        row = bytearray(raw[pos:pos + stride])
        pos += stride
        if filter_type == 1:
            for i in range(4, stride):
                row[i] = (row[i] + row[i - 4]) & 255
        elif filter_type == 2:
            for i in range(stride):
                row[i] = (row[i] + previous[i]) & 255
        elif filter_type == 3:
            for i in range(stride):
                left = row[i - 4] if i >= 4 else 0
                row[i] = (row[i] + ((left + previous[i]) >> 1)) & 255
        elif filter_type == 4:
            for i in range(stride):
                left = row[i - 4] if i >= 4 else 0
                up = previous[i]
                corner = previous[i - 4] if i >= 4 else 0
                estimate = left + up - corner
                pa, pb, pc = abs(estimate - left), abs(estimate - up), abs(estimate - corner)
                predictor = left if pa <= pb and pa <= pc else (up if pb <= pc else corner)
                row[i] = (row[i] + predictor) & 255
        elif filter_type != 0:
            raise ValueError(f"PNG-Filter {filter_type}")
        out[row_index * stride:(row_index + 1) * stride] = row
        previous = row
    return width, height, bytes(out)


def inside(rect: list[float], outer: list[float]) -> bool:
    x, y, w, h = rect
    ox, oy, ow, oh = outer
    return x >= ox and y >= oy and x + w <= ox + ow and y + h <= oy + oh


def overlap(a: list[float], b: list[float]) -> bool:
    return (a[0] < b[0] + b[2] and b[0] < a[0] + a[2]
            and a[1] < b[1] + b[3] and b[1] < a[1] + a[3])


def text_bounds(widget: dict) -> list[float]:
    bounds = widget.get("textBounds", [0, 0, 0, 0])
    if len(bounds) != 4:
        return [0, 0, 0, 0]
    return [bounds[0], bounds[1], bounds[2], bounds[3]]
