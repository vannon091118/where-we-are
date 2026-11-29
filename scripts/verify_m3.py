#!/usr/bin/env python3
"""M3-Beleg prüfen: UI-Schale, Arbeit, Ereignisse und echte Hash-Parität.

Der Host-Modus M3 wurde bei der Repo-Hygiene entfernt; die Host-Hashes in
`raylib-m3-run.json` und die PNGs sind historische Belege. Geprüft wird, dass
der heutige `simcore_cli` die archivierte M3-Sequenz bitgleich reproduziert
(`raylib-cli-baseline.json`).
"""
from __future__ import annotations

import json
import struct
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
RUN = ROOT / "docs/09-planning/bilder/raylib-m3-run.json"
BASELINE = ROOT / "docs/09-planning/bilder/raylib-cli-baseline.json"
SHELL = ROOT / "docs/09-planning/bilder/raylib-m3-shell.png"
INTERACTION = ROOT / "docs/09-planning/bilder/raylib-m3-interaction.png"
EVENTS = ROOT / "docs/09-planning/bilder/raylib-m3-events.png"
SEQUENCE = ROOT / "host/m3_commands.txt"
CLI = ROOT / ("cpp-core/build/simcore_cli.exe" if sys.platform == "win32"
              else "cpp-core/build/simcore_cli")


def fail(message: str) -> None:
    raise SystemExit(f"BLOCK: {message}")


def png_size(path: Path) -> tuple[int, int, int]:
    data = path.read_bytes()
    if data[:8] != b"\x89PNG\r\n\x1a\n" or data[12:16] != b"IHDR":
        raise SystemExit(f"BLOCK: {path.relative_to(ROOT)} ist kein PNG")
    width, height = struct.unpack(">II", data[16:24])
    return width, height, len(data)


def main() -> int:
    for path in (RUN, BASELINE, SHELL, INTERACTION, EVENTS, SEQUENCE, CLI):
        if not path.exists():
            fail(f"fehlt: {path.relative_to(ROOT)}")

    result = subprocess.run(
        [str(CLI)], input=SEQUENCE.read_text(encoding="utf-8"),
        text=True, capture_output=True, check=False,
    )
    if result.returncode != 0:
        fail(f"simcore_cli Exit {result.returncode}: {result.stderr.strip()}")
    hashes = []
    for line in result.stdout.splitlines():
        try:
            item = json.loads(line)
        except json.JSONDecodeError:
            continue
        if "hash" in item:
            hashes.append(item["hash"])
    if len(hashes) != 3:
        fail(f"CLI lieferte {len(hashes)} Hashes statt 3")

    run = json.loads(RUN.read_text(encoding="utf-8"))
    baseline = json.loads(BASELINE.read_text(encoding="utf-8"))
    print(f"Basis: {baseline['kind']} aus Commit {baseline['generatedFromCommit']}; "
          "keine Host-Parität, nur CLI-Reproduktion")
    expected = baseline["m3"]
    if hashes != expected:
        fail(f"CLI-Reproduktion verletzt: {hashes} != {expected}")
    if run["ticks"] != 288 or run["endTick"] != 288 or run["endDay"] != 2:
        fail("Tick-/Tagesstand im run.json falsch")
    if run["selected"] != 2 or run["workplace"] != 4:
        fail("Auswahl oder Arbeitsplatz im run.json falsch")
    if run["eventCount"] < 1 or run["eventTick"] != 288:
        fail("Ereignis aus dem Kern fehlt")
    if not 0 <= run["eventKind"] <= 3:
        fail("Ereignisart im run.json ungueltig")
    if not 1 <= run["eventRegion"] <= 12:
        fail("Ereignisregion im run.json ungueltig")
    if run["citizens"] != 5 or run["siteCount"] != 9:
        fail("Bewohner- oder Stättenzahl im run.json falsch")
    if run["gameOver"] != 0:
        fail("gameOver trotz lebender Bewohner")
    if run["renderTarget"] != "480x270" or run["window"] != "1280x720":
        fail("Renderpuffer/Fenster im run.json falsch")
    if run["scale"] != 2 or run["offsetX"] != 160 or run["offsetY"] != 90:
        fail("Letterbox-Geometrie im run.json falsch")
    if run["viewport"] != "960x540":
        fail("Viewport im run.json falsch")
    if run["tickClicks"] != 24:
        fail("Tick-Klickfolge im run.json falsch")
    checks = run.get("layoutChecks", [])
    expected_checks = [
        ("960x540", 2, [0, 0]),
        ("1280x720", 2, [160, 90]),
        ("1920x1080", 4, [0, 0]),
    ]
    if len(checks) != len(expected_checks):
        fail("Fenster-Layoutpruefungen fehlen")
    for check, expected in zip(checks, expected_checks):
        window, scale, offset = expected
        if check.get("window") != window or check.get("scale") != scale \
                or check.get("offset") != offset:
            fail(f"Layoutpruefung {window} falsch")
        virtual = check.get("virtual", [0, 0])
        mapped = check.get("mapped", [0, 0])
        if abs(virtual[0] - mapped[0]) > 0.01 \
                or abs(virtual[1] - mapped[1]) > 0.01:
            fail(f"Mausabbildung bei {window} falsch")
    clicks = run.get("clicks", [])
    if len(clicks) != 2 or clicks[0].get("target") != "P2" \
            or clicks[1].get("target") != "#4":
        fail("Interaktionsfolge im run.json falsch")

    images = [png_size(path) for path in (SHELL, INTERACTION, EVENTS)]
    if any((w, h) != (1280, 720) for w, h, _ in images):
        fail(f"PNG-Groessen {[ (w, h) for w, h, _ in images ]}, erwartet 1280x720")
    data = [path.read_bytes() for path in (SHELL, INTERACTION, EVENTS)]
    if data[0] == data[1] or data[1] == data[2] or data[0] == data[2]:
        fail("M3-PNGs sind nicht paarweise verschieden")
    if any(size < 10000 for _, _, size in images):
        fail("PNG ist zu klein fuer einen gerenderten Frame")

    print(f"M3 PASS  startHash={hashes[0]}")
    print(f"M3 PASS  midHash={hashes[1]}")
    print(f"M3 PASS  endHash={hashes[2]}")
    print(f"M3 PASS  ticks=288 selected={run['selected']} "
          f"workplace={run['workplace']} events={run['eventCount']}")
    print(f"M3 PASS  scale={run['scale']} viewport={run['viewport']} "
          f"tickClicks={run['tickClicks']}")
    print(f"M3 PASS  PNG {images[0][0]}x{images[0][1]}, "
          f"{images[0][2]} + {images[1][2]} + {images[2][2]} Bytes")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
