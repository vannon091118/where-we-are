#!/usr/bin/env python3
"""Zeichenentscheidungen statt Pixel: Kern-Draw-Liste gegen scene.js in Node.

Der Host schreibt mit --dump-draw Snapshot und Liste des Kerns als JSON. Die
Preview rechnet aus demselben Snapshot ihre Liste in Node nach, ohne Canvas.
Verglichen werden Id, Rasterfeld, Bildnummer und Ebene in Malreihenfolge.
"""
from __future__ import annotations

import argparse
import json
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DUMP = ROOT / "cpp-core" / "build" / ("host_headless.exe" if sys.platform == "win32" else "host_headless")
RUNNER = ROOT / "scripts" / "draw_list.mjs"
FIELDS = ("id", "x", "y", "frame", "layer")
MISMATCH = "Draw-Entscheidung weicht ab"


def build(blocking: list[str]) -> None:
    result = subprocess.run(["make", "-C", str(ROOT / "cpp-core"), "build/host_headless"],
                            capture_output=True, text=True)
    if result.returncode != 0:
        tail = (result.stderr or result.stdout).strip().splitlines()[-3:]
        blocking.append("BLOCK: draw_dump nicht gebaut: " + " | ".join(tail))


def host_dump(blocking: list[str]) -> dict | None:
    if not DUMP.exists():
        blocking.append(f"BLOCK: {DUMP.relative_to(ROOT).as_posix()} fehlt")
        return None
    result = subprocess.run([str(DUMP), "--dump-draw"], capture_output=True, text=True)
    if result.returncode != 0:
        blocking.append(f"BLOCK: --dump-draw Exit {result.returncode}: {result.stderr.strip()[:200]}")
        return None
    try:
        return json.loads(result.stdout.strip().splitlines()[-1])
    except (IndexError, json.JSONDecodeError) as exc:
        blocking.append(f"BLOCK: Dump unlesbar: {exc}")
        return None


def preview_entries(snapshot: dict, blocking: list[str]) -> list[dict] | None:
    source = ROOT / "scripts" / ".draw-snapshot.json"
    source.write_text(json.dumps(snapshot), encoding="utf-8")
    try:
        result = subprocess.run(["node", str(RUNNER), str(source)], capture_output=True, text=True)
    finally:
        source.unlink(missing_ok=True)
    if result.returncode != 0:
        blocking.append(f"BLOCK: Node-Lauf Exit {result.returncode}: {result.stderr.strip()[:300]}")
        return None
    return json.loads(result.stdout)


def compare(kernel: list[dict], preview: list[dict]) -> list[str]:
    problems: list[str] = []
    if len(kernel) != len(preview):
        problems.append(f"{MISMATCH}: Anzahl Kern {len(kernel)} != Preview {len(preview)}")
    for index, (left, right) in enumerate(zip(kernel, preview)):
        fields = [field for field in FIELDS if left.get(field) != right.get(field)]
        if fields:
            problems.append(f"{MISMATCH}: Eintrag {index} {', '.join(fields)}: "
                            f"Kern { {f: left.get(f) for f in FIELDS} } != "
                            f"Preview { {f: right.get(f) for f in FIELDS} }")
            break
    return problems


def tamper(entries: list[dict]) -> list[dict]:
    """Verfaelscht genau eine Entscheidung: die Bildnummer des ersten Eintrags."""
    rows = [dict(row) for row in entries]
    if rows:
        rows[0]["frame"] = rows[0]["frame"] + 1
    return rows


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--tamper", action="store_true", help="Gegenprobe: eine Entscheidung verfaelschen")
    args = parser.parse_args()
    blocking: list[str] = []
    build(blocking)
    snapshot = None if blocking else host_dump(blocking)
    preview = None if blocking or snapshot is None else preview_entries(snapshot, blocking)
    if preview is not None:
        if args.tamper:
            preview = tamper(preview)
            print("GEGENPROBE: Bildnummer von Eintrag 0 um 1 erhoeht")
        blocking.extend(compare(snapshot["entries"], preview))
    if blocking:
        for problem in blocking:
            print(f"BLOCK: {problem}")
        return 1
    print(f"DRAW-PARITAET PASS: {len(preview)} Entscheidungen, seed={snapshot['seed']} "
          f"tick={snapshot['tick']} Felder={','.join(FIELDS)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
