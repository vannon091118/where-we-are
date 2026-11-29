#!/usr/bin/env python3
"""M1-Beleg prüfen: Host-Ausgabe gegen dieselbe simcore_cli-Sequenz.

Der Host-Modus M1 wurde bei der Repo-Hygiene entfernt; die Host-Hashes in
`raylib-m1-run.json` und die PNGs sind historische Belege. Geprüft wird, dass
der heutige `simcore_cli` die archivierte Sequenz bitgleich reproduziert
(`raylib-cli-baseline.json`).
"""
from __future__ import annotations

import json
import struct
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
RUN = ROOT / "docs/09-planning/bilder/raylib-m1-run.json"
BASELINE = ROOT / "docs/09-planning/bilder/raylib-cli-baseline.json"
START_PNG = ROOT / "docs/09-planning/bilder/raylib-m1-start.png"
END_PNG = ROOT / "docs/09-planning/bilder/raylib-m1-end.png"
SEQUENCE = ROOT / "host/m1_commands.txt"
CLI = ROOT / ("cpp-core/build/simcore_cli.exe" if sys.platform == "win32"
              else "cpp-core/build/simcore_cli")


def png_size(path: Path) -> tuple[int, int, int]:
    data = path.read_bytes()
    if data[:8] != b"\x89PNG\r\n\x1a\n" or data[12:16] != b"IHDR":
        raise SystemExit(f"BLOCK: {path.relative_to(ROOT)} ist kein PNG")
    width, height = struct.unpack(">II", data[16:24])
    return width, height, len(data)


def fail(message: str) -> None:
    raise SystemExit(f"BLOCK: {message}")


def main() -> int:
    for path in (RUN, BASELINE, START_PNG, END_PNG, SEQUENCE, CLI):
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
    if len(hashes) != 2:
        fail(f"CLI lieferte {len(hashes)} Hashes statt 2")

    run = json.loads(RUN.read_text(encoding="utf-8"))
    baseline = json.loads(BASELINE.read_text(encoding="utf-8"))
    print(f"Basis: {baseline['kind']} aus Commit {baseline['generatedFromCommit']}; "
          "keine Host-Parität, nur CLI-Reproduktion")
    expected = baseline["m1"]
    if hashes != expected:
        fail(f"CLI-Reproduktion verletzt: {hashes} != {expected}")
    if run["startTick"] != 0 or run["endTick"] != 144:
        fail("Tick-Stand im run.json falsch")
    if run["startDay"] != 0 or run["endDay"] != 1:
        fail("Tagesstand im run.json falsch")
    if run["citizens"] != 5 or run["siteCount"] != 9:
        fail("Bewohner- oder Stättenzahl im run.json falsch")
    if run["gameOver"] != 0:
        fail("Sandbox meldet gameOver, obwohl Bewohner leben")
    if run["branchEnd"] <= run["branchStart"]:
        fail("Ast wurde nicht veraendert")
    if run["foodEnd"] == run["foodStart"]:
        fail("Beeren wurden nicht veraendert")

    sw, sh, ssize = png_size(START_PNG)
    ew, eh, esize = png_size(END_PNG)
    if (sw, sh) != (1280, 720) or (ew, eh) != (1280, 720):
        fail(f"PNG-Groesse {sw}x{sh} / {ew}x{eh}, erwartet 1280x720")
    if START_PNG.read_bytes() == END_PNG.read_bytes():
        fail("Start- und End-PNG sind identisch")
    if ssize < 10000 or esize < 10000:
        fail("PNG ist zu klein fuer einen gerenderten Frame")

    print(f"M1 PASS  startHash={hashes[0]}")
    print(f"M1 PASS  endHash={hashes[1]}")
    print(f"M1 PASS  food={run['foodStart']}->{run['foodEnd']} "
          f"branch={run['branchStart']}->{run['branchEnd']}")
    print(f"M1 PASS  PNG {sw}x{sh} / {ew}x{eh}, "
          f"{ssize} + {esize} Bytes")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
