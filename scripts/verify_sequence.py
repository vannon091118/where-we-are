#!/usr/bin/env python3
"""Verifier für die M3.2-Sequenzen S1 und S2.

Prüft Sequenzdatei/Allowlist, Kernwerte und erwartete Diffs, alle neun
Auswahlbilder je Sequenz, UI-Dumps, Trefferflächen, Textgrenzen sowie die
dekodierten RGBA-Pixelhashes und die Pixel-SHA-Tabelle im M3.2-Beleg.
`--repeat` fährt beide Sequenzen erneut und
verlangt byte-identische Belege.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import re
import subprocess
import sys
from pathlib import Path

from m32_geometry import decode_rgba
from m32_ui_checks import check_ui

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "docs" / "09-planning" / "bilder"
EXE = ROOT / "host" / "build" / ("where-we-are-host.exe" if sys.platform == "win32" else "where-we-are-host")
SEED = 20261128
START_HASH = "1e6982f9228f232135747bd2b4b18557d7c14e113bee0e8f47c52a62c29e41f6"
EVIDENCE = ROOT / "docs" / "08-validation" / "raylib-m3.2-evidence.md"
TABLE_ROW = re.compile(
    r"^\| (S[12]) \| (Figur|Site|Raum) \| (\d+)×(\d+) \| `([0-9a-f]{64})` \|$",
    re.MULTILINE)

SEQUENCES = {
    "S1": {
        "file": ROOT / "host" / "s1_commands.txt",
        "run": OUT / "raylib-m3.2-s1-run.json",
        "state": OUT / "raylib-m3.2-s1-state.json",
        "hash": "33a48ac08eff8b9b7c92ad1632664f7c351f003a2ba1582f833b2b56f4d18bde",
        "tick": 144,
        "evidence": {
            "foodStart": 42000, "foodBeforeWork": 37625, "foodAfter": 37625,
            "bushBeforeWork": 50000, "bushAfter": 50000, "workerId": 0,
            "cyclesBeforeWork": 0, "cyclesAfter": 0, "workProgressAfter": 0,
            "workCyclePoints": 100, "rationMilli": 4375,
            "transferMilli": 0, "mealMilli": 0,
        },
        "store": 37625,
        "bush": 50000,
    },
    "S2": {
        "file": ROOT / "host" / "s2_commands.txt",
        "run": OUT / "raylib-m3.2-s2-run.json",
        "state": OUT / "raylib-m3.2-s2-state.json",
        "hash": "9abc1f802a7157ccf4f50ac039f4ded7dfbb42da8fc0c6eb356801887995e63c",
        "tick": 194,
        "evidence": {
            "foodStart": 42000, "foodBeforeWork": 37625, "foodAfter": 37750,
            "bushBeforeWork": 50000, "bushAfter": 49000, "workerId": 1,
            "cyclesBeforeWork": 2, "cyclesAfter": 3, "workProgressAfter": 58,
            "workCyclePoints": 100, "rationMilli": 4375,
            "transferMilli": 1000, "mealMilli": 875,
        },
        "store": 37750,
        "bush": 49000,
    },
}

VIEWS = (("figur", "person", 1), ("site", "site", 4), ("raum", "room", 1))
RESOLUTIONS = ((960, 540, 2, [0, 0]), (1280, 720, 2, [160, 90]),
               (1920, 1080, 4, [0, 0]))


def fail(errors: list[str], message: str) -> None:
    errors.append(message)


def load(path: Path, errors: list[str]) -> dict:
    try:
        return json.loads(path.read_text(encoding="utf-8"))
    except (OSError, ValueError) as exc:
        fail(errors, f"{path.name}: {exc}")
        return {}


def check_state_values(sequence: str, cfg: dict, state: dict, run: dict,
                       errors: list[str]) -> None:
    label = sequence
    if run.get("sequence") != sequence:
        fail(errors, f"{label}: Run-Sequenz falsch")
    if run.get("seed") != SEED:
        fail(errors, f"{label}: Seed weicht ab")
    if run.get("tick") != cfg["tick"] or state.get("tick") != cfg["tick"]:
        fail(errors, f"{label}: Tick {run.get('tick')}/{state.get('tick')} statt {cfg['tick']}")
    if state.get("day") != 1:
        fail(errors, f"{label}: Tag {state.get('day')} statt 1")
    if run.get("hash") != cfg["hash"] or state.get("hash") != cfg["hash"]:
        fail(errors, f"{label}: Kernhash weicht ab")
    if run.get("startHash") != START_HASH:
        fail(errors, f"{label}: StartHash weicht ab")
    if run.get("commands") != [line for line in cfg["file"].read_text(
            encoding="utf-8").splitlines() if line and not line.startswith("#")]:
        fail(errors, f"{label}: Run-Commands weichen von der Sequenzdatei ab")
    if state.get("commands") != run.get("commands"):
        fail(errors, f"{label}: State-Commands weichen ab")
    if state.get("selection") != {"kind": "room", "id": 1}:
        fail(errors, f"{label}: Endauswahl ist nicht der Raum")
    if state.get("selected") != 0:
        fail(errors, f"{label}: Kern-Auswahl muss nach Raumklick leer sein")

    commands = run.get("commands", [])
    allowed = True
    tick_sum = 0
    for command in commands:
        parts = command.split()
        if parts[0] == "tick" and len(parts) == 2 and parts[1].isdigit():
            tick_sum += int(parts[1])
        elif parts[0] == "work" and len(parts) == 3 and all(
                p.isdigit() for p in parts[1:]):
            continue
        else:
            allowed = False
    if not allowed:
        fail(errors, f"{label}: Command außerhalb der Allowlist")
    if tick_sum != cfg["tick"]:
        fail(errors, f"{label}: Tick-Summe {tick_sum} statt {cfg['tick']}")

    if run.get("evidence") != cfg["evidence"]:
        fail(errors, f"{label}: Evidenz {run.get('evidence')} statt {cfg['evidence']}")

    if len(state.get("citizens", [])) != 5:
        fail(errors, f"{label}: 5 Bürger erwartet")
    if len(state.get("sites", [])) != 9:
        fail(errors, f"{label}: 9 Stätten erwartet")
    if len(state.get("resources", [])) != 23:
        fail(errors, f"{label}: 23 Ressourcen erwartet")
    if len(state.get("regions", [])) != 12:
        fail(errors, f"{label}: 12 Regionen erwartet")
    if state.get("knowledge", {}).get("candidates") != 8:
        fail(errors, f"{label}: 8 Kandidaten erwartet")
    if state.get("provisions", {}).get("citizens") != 5:
        fail(errors, f"{label}: Versorgung ohne 5 Bürger")
    if state.get("status", {}).get("gameOver") != 0:
        fail(errors, f"{label}: Spiel ist vorzeitig beendet")

    rooms = state.get("rooms", [])
    if len(rooms) != 1:
        fail(errors, f"{label}: genau ein Raum erwartet")
    else:
        room = rooms[0]
        if (room.get("type"), room.get("col"), room.get("row"),
                room.get("width"), room.get("height"),
                room.get("costBranch"), room.get("costStone")) != (4, 61, 38, 1, 1, 1, 0):
            fail(errors, f"{label}: Raumdaten weichen ab: {room}")
        if room.get("typeName") != "Weg":
            fail(errors, f"{label}: Raumtyp 'Weg' erwartet")

    sites = {s["id"]: s for s in state.get("sites", [])}
    citizens = {c["id"]: c for c in state.get("citizens", [])}
    if sites.get(1, {}).get("stock") != cfg["store"]:
        fail(errors, f"{label}: Lagerbestand {sites.get(1, {}).get('stock')} statt {cfg['store']}")
    if sites.get(4, {}).get("stock") != cfg["bush"]:
        fail(errors, f"{label}: Staude {sites.get(4, {}).get('stock')} statt {cfg['bush']}")
    total_berries = sum(r.get("amount", 0) for r in state.get("resources", [])
                        if r.get("id") == 4)
    if total_berries != cfg["store"] + cfg["bush"]:
        fail(errors, f"{label}: Beeren-Gesamt {total_berries} statt {cfg['store'] + cfg['bush']}")

    c1 = citizens.get(1, {})
    c5 = citizens.get(5, {})
    if sequence == "S1":
        if (c1.get("hunger"), c1.get("rest"), c1.get("workplace"),
                c1.get("workCycles"), c1.get("workProgress")) != (320, 500, 2, 2, 58):
            fail(errors, f"{label}: Person 1 weicht ab: {c1}")
        if (c5.get("hunger"), c5.get("workCycles")) != (466, 2):
            fail(errors, f"{label}: Person 5 weicht ab: {c5}")
        if cfg["evidence"]["rationMilli"] != 5 * 875:
            fail(errors, f"{label}: Tagesration ist nicht 5 × 875")
    else:
        if (c1.get("hunger"), c1.get("rest"), c1.get("workplace"),
                c1.get("workCycles"), c1.get("workProgress")) != (667, 362, 4, 3, 58):
            fail(errors, f"{label}: Person 1 weicht ab: {c1}")
        if c5.get("hunger") != 14:
            fail(errors, f"{label}: Mahlzeit von Person 5 nicht gebucht")
        if cfg["evidence"]["cyclesAfter"] - cfg["evidence"]["cyclesBeforeWork"] != 1:
            fail(errors, f"{label}: kein voller Arbeitszyklus")
        if cfg["evidence"]["transferMilli"] != 1000:
            fail(errors, f"{label}: Transfer nicht 1000")
        if cfg["evidence"]["mealMilli"] != 875:
            fail(errors, f"{label}: Mahlzeit nicht 875")
        if cfg["evidence"]["bushBeforeWork"] - cfg["evidence"]["bushAfter"] != 1000:
            fail(errors, f"{label}: Stauden-Diff nicht 1000")


def check_sequence(sequence: str, cfg: dict, errors: list[str]) -> dict:
    run = load(cfg["run"], errors)
    state = load(cfg["state"], errors)
    if not run or not state:
        return run
    check_state_values(sequence, cfg, state, run, errors)

    shots = run.get("shots", [])
    if len(shots) != 9:
        fail(errors, f"{sequence}: {len(shots)} Shots statt 9")
        return run
    index = 0
    for view, kind, object_id in VIEWS:
        for width, height, scale, offset in RESOLUTIONS:
            shot = shots[index]
            label = f"{sequence}/{view}/{width}x{height}"
            index += 1
            if (shot.get("width"), shot.get("height")) != (width, height):
                fail(errors, f"{label}: Größe falsch")
            if shot.get("scale") != scale or shot.get("offset") != offset:
                fail(errors, f"{label}: Skalierung/Letterbox falsch")
            if shot.get("view") != view:
                fail(errors, f"{label}: Ansicht {shot.get('view')}")
            if shot.get("object") != {"kind": kind, "id": object_id}:
                fail(errors, f"{label}: Objektblock {shot.get('object')}")
            if shot.get("selectionWidget") != f"world.{kind}.{object_id}":
                fail(errors, f"{label}: selectionWidget falsch")
            png = ROOT / shot.get("file", "")
            ui_path = ROOT / shot.get("ui", "")
            try:
                real_w, real_h, rgba = decode_rgba(png)
            except (OSError, ValueError, zlib.error) as exc:
                fail(errors, f"{png.name}: {exc}")
                continue
            if (real_w, real_h) != (width, height):
                fail(errors, f"{png.name}: PNG ist {real_w}x{real_h}")
            if hashlib.sha256(rgba).hexdigest() != shot.get("pixelSha"):
                fail(errors, f"{png.name}: Pixel-SHA weicht ab")
            ui = load(ui_path, errors)
            if ui:
                check_ui(sequence, view, kind, object_id, ui, state, shot,
                         run.get("hash", ""), png.name, errors)
    return run


def check_evidence_table(runs: dict[str, dict], errors: list[str]) -> None:
    """Bindet die Pixel-SHA-Tabelle im Beleg an die geprueften Belege.

    Jede Zeile muss dem `pixelSha` des Run-JSONs entsprechen; diesen Wert hat
    `check_sequence` zuvor gegen das dekodierte RGBA des PNGs geprueft. So
    haengt die Tabelle an den Bildern, ohne sie ein zweites Mal zu dekodieren.
    """
    try:
        text = EVIDENCE.read_text(encoding="utf-8")
    except OSError as exc:
        fail(errors, f"{EVIDENCE.name}: {exc}")
        return
    rows = {(m.group(1), m.group(2).lower(), int(m.group(3)), int(m.group(4))):
            m.group(5) for m in TABLE_ROW.finditer(text)}
    if len(rows) != 18:
        fail(errors, f"{EVIDENCE.name}: {len(rows)} Pixel-Zeilen statt 18")
    for sequence, run in runs.items():
        for shot in run.get("shots", []):
            key = (sequence, shot.get("view"), shot.get("width"), shot.get("height"))
            if key not in rows:
                fail(errors, f"{EVIDENCE.name}: Zeile {key} fehlt")
            elif rows[key] != shot.get("pixelSha"):
                fail(errors, f"{EVIDENCE.name}: {key} weicht vom Beleg ab")


def repeat_run(sequence: str, errors: list[str]) -> None:
    result = subprocess.run([str(EXE), "--sequence", sequence], cwd=ROOT, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL) if EXE.exists() else None
    if result is None or result.returncode != 0:
        fail(errors, f"--repeat {sequence}: Host-Binary fehlt" if result is None else f"--repeat {sequence}: Host-Rückgabe {result.returncode}")


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--repeat", action="store_true",
                        help="S1/S2 erneut fahren und Bytes vergleichen")
    parser.add_argument("--sequence", choices=("S1", "S2"),
                        help="nur eine Sequenz prüfen; ihre Beleg-Zeilen werden mitgeprüft")
    args = parser.parse_args()
    errors: list[str] = []
    selected = [args.sequence] if args.sequence else ["S1", "S2"]

    before = {}
    if args.repeat:
        for sequence in selected:
            cfg = SEQUENCES[sequence]
            paths = [cfg["run"], cfg["state"], cfg["file"]]
            run = load(cfg["run"], errors)
            for shot in run.get("shots", []):
                paths.append(ROOT / shot.get("file", ""))
                paths.append(ROOT / shot.get("ui", ""))
            before[sequence] = {path: hashlib.sha256(path.read_bytes()).hexdigest()
                                for path in paths if path.exists()}
        for sequence in selected:
            repeat_run(sequence, errors)
        for sequence in selected:
            changed = [path.name for path, digest in before.get(sequence, {}).items()
                       if hashlib.sha256(path.read_bytes()).hexdigest() != digest]
            if changed:
                fail(errors, f"--repeat {sequence}: geänderte Dateien {', '.join(changed)}")

    runs = {sequence: check_sequence(sequence, SEQUENCES[sequence], errors)
            for sequence in selected}
    check_evidence_table(runs, errors)

    if errors:
        print("BLOCK:")
        for error in errors:
            print(" - " + error)
        return 1
    repeat = ", Wiederholung byte-identisch" if args.repeat else ""
    print(f"PASS M3.2 {'+'.join(selected)}: {9 * len(selected)} Shots, "
          f"{3 * len(selected)} Auswahlansichten, 9 UI-Dumps je Sequenz, "
          f"Pixel-SHA, Screen->Virtual, State-Diffs, Beleg-Tabelle{repeat}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
