#!/usr/bin/env python3
"""M2-Beleg prüfen: 480x270-Skalierung, Klickpfad und echte Hash-Parität.

Der Host-Modus M2 wurde bei der Repo-Hygiene entfernt; die Host-Hashes in
`raylib-m2-run.json` und die PNGs sind historische Belege. Geprüft wird, dass
der heutige `simcore_cli` die archivierte M2-Sequenz bitgleich reproduziert
(`raylib-cli-baseline.json`).
"""
from __future__ import annotations

import json
import struct
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
RUN = ROOT / "docs/09-planning/bilder/raylib-m2-run.json"
BASELINE = ROOT / "docs/09-planning/bilder/raylib-cli-baseline.json"
SCALED = ROOT / "docs/09-planning/bilder/raylib-m2-scaled.png"
INTERACTION = ROOT / "docs/09-planning/bilder/raylib-m2-interaction.png"
SEQUENCE = ROOT / "host/m2_commands.txt"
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
    for path in (RUN, BASELINE, SCALED, INTERACTION, SEQUENCE, CLI):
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
    expected = baseline["m2"]
    if hashes != expected:
        fail(f"CLI-Reproduktion verletzt: {hashes} != {expected}")
    if run["ticks"] != 24 or run["endTick"] != 24 or run["endDay"] != 0:
        fail("Tick-/Tagesstand im run.json falsch")
    if run["selected"] != 2:
        fail("P2-Auswahl fehlt im run.json")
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
    if len(run.get("clicks", [])) != 3:
        fail("Klickfolge im run.json falsch")

    sw, sh, ssize = png_size(SCALED)
    iw, ih, isize = png_size(INTERACTION)
    if (sw, sh) != (1280, 720) or (iw, ih) != (1280, 720):
        fail(f"PNG-Groesse {sw}x{sh} / {iw}x{ih}, erwartet 1280x720")
    if SCALED.read_bytes() == INTERACTION.read_bytes():
        fail("Skalierungs- und Interaktions-PNG sind identisch")
    if ssize < 10000 or isize < 10000:
        fail("PNG ist zu klein fuer einen gerenderten Frame")

    print(f"M2 PASS  startHash={hashes[0]}")
    print(f"M2 PASS  midHash={hashes[1]}")
    print(f"M2 PASS  endHash={hashes[2]}")
    print(f"M2 PASS  ticks=24 selected={run['selected']} "
          f"scale={run['scale']} viewport={run['viewport']}")
    print(f"M2 PASS  PNG {sw}x{sh} / {iw}x{ih}, "
          f"{ssize} + {isize} Bytes")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
