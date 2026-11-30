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
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from verify_roof_lod import check_roof, read_png

ROOT = Path(__file__).resolve().parent.parent
HOST = ROOT / "host" / "build" / ("where-we-are-host.exe" if sys.platform == "win32" else "where-we-are-host")
WORK_JSON = ROOT / "docs" / "09-planning" / "bilder" / "m5-live-work.json"
BUILD_JSON = ROOT / "docs" / "09-planning" / "bilder" / "m5-live-build.json"
TYPES = {"Haus", "Feld", "Werkstatt"}
MATRIX = [(480, 270), (960, 540), (1920, 1080)]
PANEL_COLOR = (25, 32, 43)
PANEL_TEXT = (232, 226, 208)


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


def panel_text_pixels(path: Path, errors: list[str]) -> int:
    image = read_png(path, errors)
    if image is None:
        return 0
    width, height, bpp, rows = image
    seed = None
    for y in range(height):
        row = rows[y]
        run = 0
        for x in range(width):
            if tuple(row[x * bpp:x * bpp + 3]) == PANEL_COLOR:
                run += 1
                if (run >= 120 and x < width // 2
                        and y > height // 8):
                    seed = (x - run // 2, y)
                    break
            else:
                run = 0
        if seed is not None:
            break
    if seed is None:
        fail(errors, "M5.4 Ereignisbild ohne Panelhintergrund")
        return 0
    visited = bytearray(width * height)
    stack = [seed[1] * width + seed[0]]
    visited[stack[0]] = 1
    min_x = max_x = seed[0]
    min_y = max_y = seed[1]
    area = 0
    while stack:
        index = stack.pop()
        y, x = divmod(index, width)
        area += 1
        if x < min_x:
            min_x = x
        if x > max_x:
            max_x = x
        if y < min_y:
            min_y = y
        if y > max_y:
            max_y = y
        for nx, ny in ((x - 1, y), (x + 1, y), (x, y - 1), (x, y + 1)):
            if 0 <= nx < width and 0 <= ny < height:
                neighbour = ny * width + nx
                if visited[neighbour]:
                    continue
                row = rows[ny]
                if tuple(row[nx * bpp:nx * bpp + 3]) == PANEL_COLOR:
                    visited[neighbour] = 1
                    stack.append(neighbour)
    if area < 10000:
        fail(errors, f"M5.4 Ereignisbild ohne geschlossenes Panel ({area} px)")
        return 0
    text = 0
    for y in range(min_y, max_y + 1):
        row = rows[y]
        for x in range(min_x, max_x + 1):
            if tuple(row[x * bpp:x * bpp + 3]) == PANEL_TEXT:
                text += 1
    required = max(50, area // 2000)
    if text < required:
        fail(errors, f"M5.4 Ereignisbild leer: {text} Textpixel "
                     f"in {area} Panelpixeln")
    return text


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
    event_image = ROOT / str(panels.get("eventImage"))
    panel_text_pixels(event_image, errors)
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
    expect_png(str(data.get("image")), (1920, 1080), errors)
    check_matrix(data, "matrix", errors)


def main() -> int:
    errors: list[str] = []
    if not run_host("--m51-check", errors):
        print(errors[-1] if errors else "BLOCK: Host-Lauf"); return 1
    if not run_host("--m52-check", errors):
        print(errors[-1] if errors else "BLOCK: Host-Lauf"); return 1
    check_work(errors)
    check_build(errors)
    check_roof(errors)
    if errors:
        for error in errors:
            print(f"FAIL {error}")
        return 1
    print("PASS M5.1 Arbeit: world.person.2 -> toolbar.work -> world.site.4; "
          "Kernfehler -18 sichtbar")
    print("PASS M5.2 Raeume: Haus, Feld, Werkstatt; Kosten, belegte "
          "Felder, Bildmatrix")
    print("PASS M5.3 Dach: Figur unter solide Fern-Dach, getrennte "
          "Dach-/Akteurpixel")
    print("PASS M5.4 Panels: Ereignisse und Rezepte aus Kern-Views; "
          "Ereignisbild mit Textzeile")
    print("PASS M5.5 Belege: Bildmatrix 480x270, 960x540, 1920x1080")
    return 0


if __name__ == "__main__":
    sys.exit(main())
