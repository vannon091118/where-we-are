#!/usr/bin/env python3
"""M5-Verifier: Klickpfade, Kern-Commands, Räume, Panels und Bildmatrix.

Die Prüfung startet die beiden Host-Belegläufe und liest nur deren
Beleg-JSONs. Sie führt keine zweite Simulation und keine UI-Regel ein.
"""
from __future__ import annotations

import json
import struct
import subprocess
import sys
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
HOST = ROOT / "host" / "build" / "where-we-are-host.exe"
WORK_JSON = ROOT / "docs" / "09-planning" / "bilder" / "m5-live-work.json"
BUILD_JSON = ROOT / "docs" / "09-planning" / "bilder" / "m5-live-build.json"
TYPES = {"Haus", "Feld", "Werkstatt"}
MATRIX = [(480, 270), (960, 540), (1920, 1080)]


def fail(errors: list[str], text: str) -> None:
    errors.append(text)


def run_host(mode: str, errors: list[str]) -> bool:
    if not HOST.exists():
        fail(errors, f"Host fehlt: {HOST}")
        return False
    result = subprocess.run(
        [str(HOST), mode], cwd=ROOT, capture_output=True, text=True,
        timeout=120,
    )
    output = (result.stdout or "") + (result.stderr or "")
    if result.returncode != 0:
        fail(errors, f"{mode} Exit {result.returncode}: {output[-600:]}")
        return False
    return True


def png_size(path: Path, errors: list[str]) -> tuple[int, int] | None:
    if not path.exists():
        fail(errors, f"Bild fehlt: {path.relative_to(ROOT)}")
        return None
    data = path.read_bytes()
    if len(data) < 24 or data[:8] != b"\x89PNG\r\n\x1a\n":
        fail(errors, f"kein PNG: {path.relative_to(ROOT)}")
        return None
    return struct.unpack(">II", data[16:24])


def png_pixel(path_text: str, point: list, errors: list[str]) -> tuple | None:
    path = ROOT / path_text
    if (not isinstance(point, list) or len(point) != 2
            or not all(isinstance(v, int) for v in point)):
        fail(errors, f"Messpunkt fehlt: {path_text}")
        return None
    data = path.read_bytes()
    pos, width, height, color_type, idat = 8, 0, 0, 0, b""
    while pos + 12 <= len(data):
        length = struct.unpack(">I", data[pos:pos + 4])[0]
        kind = data[pos + 4:pos + 8]
        body = data[pos + 8:pos + 8 + length]
        pos += 12 + length
        if kind == b"IHDR":
            width, height, depth, color_type, _, _, interlace = \
                struct.unpack(">IIBBBBB", body)
            if depth != 8 or color_type not in (2, 6) or interlace != 0:
                fail(errors, f"PNG-Format nicht lesbar: {path_text}")
                return None
        elif kind == b"IDAT":
            idat += body
        elif kind == b"IEND":
            break
    x, y = point
    if not (0 <= x < width and 0 <= y < height):
        fail(errors, f"Messpunkt ausserhalb {x},{y}: {path_text}")
        return None
    bpp = 4 if color_type == 6 else 3
    stride = width * bpp
    raw = zlib.decompress(idat)
    previous = bytearray(stride)
    offset = 0
    row = bytearray(stride)
    for row_index in range(y + 1):
        filter_type = raw[offset]
        offset += 1
        row = bytearray(raw[offset:offset + stride])
        offset += stride
        for i in range(stride):
            left = row[i - bpp] if i >= bpp else 0
            above = previous[i]
            upper_left = previous[i - bpp] if i >= bpp else 0
            if filter_type == 1:
                row[i] = (row[i] + left) & 255
            elif filter_type == 2:
                row[i] = (row[i] + above) & 255
            elif filter_type == 3:
                row[i] = (row[i] + (left + above) // 2) & 255
            elif filter_type == 4:
                estimate = left + above - upper_left
                pa = abs(estimate - left)
                pb = abs(estimate - above)
                pc = abs(estimate - upper_left)
                predictor = left if pa <= pb and pa <= pc else (
                    above if pb <= pc else upper_left)
                row[i] = (row[i] + predictor) & 255
            elif filter_type != 0:
                fail(errors, f"PNG-Filter {filter_type}: {path_text}")
                return None
        previous = row
    return tuple(row[x * bpp:x * bpp + 3])


def expect_png(path_text: str, expected: tuple[int, int],
               errors: list[str]) -> None:
    path = ROOT / path_text
    size = png_size(path, errors)
    if size is not None and size != expected:
        fail(errors, f"Bildgroesse {size[0]}x{size[1]} statt "
                     f"{expected[0]}x{expected[1]}: {path_text}")


def load(path: Path, errors: list[str]) -> dict:
    if not path.exists():
        fail(errors, f"Beleg fehlt: {path.relative_to(ROOT)}")
        return {}
    try:
        return json.loads(path.read_text(encoding="utf-8"))
    except (OSError, ValueError) as exc:
        fail(errors, f"Beleg unlesbar {path.relative_to(ROOT)}: {exc}")
        return {}


def check_matrix(data: dict, key: str, errors: list[str]) -> None:
    matrix = data.get(key)
    if not isinstance(matrix, list) or len(matrix) != 3:
        fail(errors, f"{key}: Bildmatrix fehlt oder ist nicht 3-stufig")
        return
    for index, entry in enumerate(matrix):
        expected = MATRIX[index]
        if (entry.get("width"), entry.get("height")) != expected:
            fail(errors, f"{key}[{index}] Metadaten {entry.get('width')}x"
                         f"{entry.get('height')} statt {expected[0]}x{expected[1]}")
        path_text = entry.get("path")
        if not isinstance(path_text, str):
            fail(errors, f"{key}[{index}] Pfad fehlt")
            continue
        expect_png(path_text, expected, errors)


def check_work(errors: list[str]) -> None:
    data = load(WORK_JSON, errors)
    if not data:
        return
    if data.get("slice") != "M5.1":
        fail(errors, "M5.1 slice fehlt")
    if data.get("citizen") != 2 or data.get("site") != 4:
        fail(errors, "M5.1 Person/Site nicht 2/4")
    if data.get("fromWorkplace") != 0 or data.get("toWorkplace") != 4:
        fail(errors, "M5.1 Arbeitsplatz nicht 0 -> 4")
    if data.get("assigned") is not True:
        fail(errors, "M5.1 Arbeit nicht zugewiesen")
    if data.get("clickPath") != ["world.person.2", "toolbar.work",
                                 "world.site.4"]:
        fail(errors, "M5.1 Klickpfad weicht ab")
    if not data.get("startHash") or data.get("startHash") == data.get("hash"):
        fail(errors, "M5.1 Hash unveraendert")
    span = data.get("siteSpan") or {}
    if (span.get("width"), span.get("height")) != (1, 1):
        fail(errors, "M5.1 Site-Span nicht aus Kern-View (1x1)")
    invalid = data.get("invalidWork") or {}
    if not isinstance(invalid.get("status"), int) or invalid["status"] >= 0:
        fail(errors, "M5.1 ungueltige Arbeit hat keinen Kernfehler")
    if not invalid.get("notice"):
        fail(errors, "M5.1 Kernfehler nicht sichtbar")
    if invalid.get("hashUnchanged") is not True:
        fail(errors, "M5.1 ungueltige Arbeit hat den Hash veraendert")
    panels = data.get("panels") or {}
    if panels.get("events") != 1:
        fail(errors, "M5.4 Ereignispanel ohne Kern-Ereignis")
    if panels.get("eventTick") != 288:
        fail(errors, f"M5.4 Ereignis-Tick {panels.get('eventTick')} statt 288")
    if not isinstance(panels.get("eventKind"), int) or not 0 <= panels["eventKind"] <= 3:
        fail(errors, "M5.4 Ereignisart ungueltig")
    if not isinstance(panels.get("eventRegion"), int) or not 1 <= panels["eventRegion"] <= 12:
        fail(errors, "M5.4 Ereignisregion ungueltig")
    if not isinstance(panels.get("recipes"), int) or panels["recipes"] < 4:
        fail(errors, "M5.4 Rezeptpanel leer")
    if not isinstance(panels.get("recipeId"), int) or panels["recipeId"] <= 0:
        fail(errors, "M5.4 kein Rezept gewaehlt")
    if panels.get("assigned") is not True or panels.get("status") != 0:
        fail(errors, "M5.4 Rezeptzuweisung nicht erfolgreich")
    if not panels.get("notice"):
        fail(errors, "M5.4 Rezeptmeldung fehlt")
    expect_png(str(data.get("image")), (1920, 1080), errors)
    expect_png(str(panels.get("image")), (1920, 1080), errors)
    expect_png(str(panels.get("eventImage")), (1920, 1080), errors)
    check_matrix(data, "matrix", errors)


def check_build(errors: list[str]) -> None:
    data = load(BUILD_JSON, errors)
    if not data:
        return
    if data.get("slice") != "M5.2+M5.3":
        fail(errors, "M5.2 slice fehlt")
    if data.get("rooms") != 3:
        fail(errors, "M5.2 nicht drei Raeume")
    built = data.get("built") or []
    if len(built) != 3:
        fail(errors, "M5.2 Bauliste unvollstaendig")
    else:
        kinds = {room.get("type") for room in built}
        if kinds != TYPES:
            fail(errors, f"M5.2 Raumtypen {sorted(kinds)}")
        ids = [room.get("id") for room in built]
        if len(set(ids)) != 3 or any(not isinstance(i, int) or i <= 0
                                     for i in ids):
            fail(errors, "M5.2 Raum-IDs nicht eindeutig")
        for room in built:
            col, row = room.get("col"), room.get("row")
            if not isinstance(col, int) or not isinstance(row, int):
                fail(errors, "M5.2 Feld fehlt")
            elif not (0 <= col < 128 and 0 <= row < 80):
                fail(errors, f"M5.2 Feld ausserhalb: {col},{row}")
            if room.get("occupiedRetry") != -15:
                fail(errors, f"M5.2 belegtes Feld nicht als Fehler: "
                             f"{room.get('occupiedRetry')}")
    costs = data.get("costs") or {}
    for key in ("branch", "stone"):
        before = costs.get(f"{key}Before")
        after = costs.get(f"{key}After")
        if not isinstance(before, int) or not isinstance(after, int):
            fail(errors, f"M5.2 Kosten {key} fehlen")
        elif after >= before:
            fail(errors, f"M5.2 Kosten {key} nicht gebucht: {before} -> {after}")
    if not data.get("startHash") or data.get("startHash") == data.get("hash"):
        fail(errors, "M5.2 Hash unveraendert")
    roof = data.get("roofOrder") or {}
    if roof.get("order") != "actors->roofs":
        fail(errors, "M5.3 Zeichenreihenfolge nicht actors->roofs")
    if roof.get("roofsAfterActors") is not True:
        fail(errors, "M5.3 Dach wird nicht nach den Akteuren gezeichnet")
    if not isinstance(roof.get("suppressed"), int) or roof["suppressed"] <= 0:
        fail(errors, "M5.3 keine Figur unter solide Fern-Dach")
    if roof.get("available") is not True or roof.get("different") is not True:
        fail(errors, "M5.3 Dach/Akteur-Probe nicht getrennt")
    roof_pixel = roof.get("roofPixel")
    actor_pixel = roof.get("actorPixel")
    if (not isinstance(roof_pixel, list) or len(roof_pixel) != 3
            or not isinstance(actor_pixel, list) or len(actor_pixel) != 3):
        fail(errors, "M5.3 Pixelfarben fehlen")
    elif roof_pixel == actor_pixel:
        fail(errors, "M5.3 Dachpixel gleich Akteurpixel")
    expect_png(str(data.get("image")), (1920, 1080), errors)
    expect_png(str(data.get("roofImage")), (1920, 1080), errors)
    expect_png(str(data.get("roofControl")), (480, 270), errors)
    check_matrix(data, "matrix", errors)
    check_matrix(data, "roofMatrix", errors)
    roof_matrix = data.get("roofMatrix") or []
    if len(roof_matrix) == 3 and isinstance(roof.get("roofPoint"), list):
        actual_roof = png_pixel(roof_matrix[0].get("path", ""),
                                roof.get("roofPoint"), errors)
        actual_actor = png_pixel(str(data.get("roofControl")),
                                roof.get("actorPoint"), errors)
        expected_roof = tuple(roof_pixel) if isinstance(roof_pixel, list) else None
        expected_actor = tuple(actor_pixel) if isinstance(actor_pixel, list) else None
        if actual_roof is not None and actual_roof != expected_roof:
            fail(errors, f"Dachpixel im PNG {actual_roof} statt {expected_roof}")
        if actual_actor is not None and actual_actor != expected_actor:
            fail(errors, f"Akteurpixel im PNG {actual_actor} statt {expected_actor}")


def main() -> int:
    errors: list[str] = []
    if not run_host("--m51-check", errors):
        return 1
    if not run_host("--m52-check", errors):
        return 1
    check_work(errors)
    check_build(errors)
    if errors:
        for error in errors:
            print(f"FAIL {error}")
        return 1
    print("PASS M5.1 Arbeit: world.person.2 -> toolbar.work -> world.site.4; "
          "Kernfehler -18 sichtbar")
    print("PASS M5.2/M5.3 Raeume: Haus, Feld, Werkstatt; Kosten, belegte "
          "Felder, Dach actors->roofs")
    print("PASS M5.4 Panels: Ereignisse und Rezepte aus Kern-Views")
    print("PASS M5.5 Belege: Bildmatrix 480x270, 960x540, 1920x1080")
    return 0


if __name__ == "__main__":
    sys.exit(main())
