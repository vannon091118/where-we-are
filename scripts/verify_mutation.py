#!/usr/bin/env python3
"""Rot/Gruen-Matrix: erkennt jede Pruefung einen verfaelschten Goldwert?

Jeder Fall laeuft in einer Wegwerf-Kopie des Arbeitsbaums. Die Quelle wird nie
in-place veraendert; ein harter Abbruch kann hoechstens die Temp-Kopie treffen,
nie den Arbeitsbaum. Nach dem Lauf wird die Kopie geloescht.

Fuer jeden Fall wird eine Datei in der Kopie byte-genau gesichert, genau ein
Goldwert veraendert, die Pruefung gefahren (muss mit BLOCK rot werden), die
Datei zurueckgeschrieben und die Pruefung erneut gefahren (muss gruen werden).

Ohne `--only` laufen alle Faelle; das dauert einige Minuten. `--only 0,1,2`
beschraenkt den Lauf, `--list` zeigt die Nummern. Rueckgabe 0 nur, wenn jeder
Fall rot -> gruen zeigt.

Aufruf:
    python scripts/verify_mutation.py
    python scripts/verify_mutation.py --only 0-5
    python scripts/verify_mutation.py --list
"""
from __future__ import annotations

import argparse
import json
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BASELINE = ROOT / "docs/09-planning/bilder/raylib-cli-baseline.json"
SEQUENCE = ROOT / "scripts/verify_sequence.py"
M33 = ROOT / "scripts/verify_m33.py"
M34 = ROOT / "scripts/verify_m34_visible.py"
M4 = ROOT / "scripts/verify_m4.py"
P4_JSON = ROOT / "docs/09-planning/bilder/raylib-p4-world.json"
EVIDENCE = ROOT / "docs/08-validation/raylib-m3.2-evidence.md"

P4_IMAGE = "raylib-p4-world-450.png"
P2_IMAGE = "raylib-p2-map.png"
P5_IMAGE = "raylib-p5-hud-4x.png"

# Verifier brauchen diese Teile des Arbeitsbaums; alles andere bleibt draussen.
SANDBOX_PARTS = ("config", "content", "docs", "scripts", "simcore", "host",
                 "cpp-core/build", "assets", "build/assets")


def read(path: Path) -> str:
    return path.read_text(encoding="utf-8")


def flip(value: str) -> str:
    """Erste Hexziffer austauschen; das Ergebnis bleibt 64 Zeichen lang."""
    first = "1" if value[0] != "1" else "2"
    return first + value[1:]


def gold_case(check: str, name: str, path: Path, old: str, new: str,
              cmd: list[str], marker: str | None = None, host_free: bool = False) -> dict:
    return {"check": check, "name": name, "path": path, "old": old, "new": new,
            "cmd": cmd, "marker": marker, "host_free": host_free}


def baseline_case(check: str, key: str) -> dict:
    """Erster Hash des angegebenen Baseline-Blocks, am Block verankert.

    Der blosse Hashwert reicht nicht: m1, m2 und m3 beginnen mit demselben
    Startwert. Der Anker enthaelt deshalb den Schluessel und die Einrueckung.
    """
    match = re.search(rf'("{key}": \[\s*")([0-9a-f]{{64}})"', read(BASELINE))
    if not match:
        raise SystemExit(f"BLOCK: Baseline-Eintrag {key} fehlt")
    return gold_case(check, f"Baseline {key}[0]", BASELINE,
                     match.group(1) + match.group(2),
                     match.group(1) + flip(match.group(2)),
                     [f"verify_{check}.py"])


def end_hash_case(check: str, path: Path, cmd: str) -> dict:
    """END_HASH aus dem Verifier lesen, nicht im Mutationsskript duplizieren."""
    match = re.search(r'^END_HASH = "([0-9a-f]{64})"$', read(path), re.MULTILINE)
    if not match:
        raise SystemExit(f"BLOCK: END_HASH in {path.name} fehlt")
    value = match.group(1)
    return gold_case(check, "END_HASH", path,
                     f'END_HASH = "{value}"', f'END_HASH = "{flip(value)}"',
                     [cmd])


def sequence_start_hash() -> str:
    match = re.search(r'^START_HASH = "([0-9a-f]{64})"$', read(SEQUENCE),
                      re.MULTILINE)
    if not match:
        raise SystemExit("BLOCK: START_HASH im Sequenz-Verifier fehlt")
    return match.group(1)


def doc_row_hash() -> str:
    match = re.search(r"^\| S1 \| Figur \| 960×540 \| `([0-9a-f]{64})` \|$",
                      read(EVIDENCE), re.MULTILINE)
    if not match:
        raise SystemExit("BLOCK: Pixel-Zeile im M3.2-Beleg fehlt")
    return match.group(1)


def pixel_hash(image: str) -> str:
    """Liest den Goldwert aus der Pixel-Tabelle des M4-Verifiers."""
    sys.path.insert(0, str(ROOT / "scripts"))
    import verify_m4

    entry = verify_m4.PIXEL_SHA.get(image)
    if not entry:
        raise SystemExit(f"BLOCK: Pixel-SHA fuer {image} fehlt")
    return entry[1]


def pixel_case(label: str, image: str) -> dict:
    value = pixel_hash(image)
    return gold_case("m4", f"{label}-Bild Pixel-SHA", M4,
                     value, flip(value), ["verify_m4.py"])


def build_cases() -> list[dict]:
    row = doc_row_hash()
    start = sequence_start_hash()
    return [
        baseline_case("m1", "m1"),
        baseline_case("m2", "m2"),
        baseline_case("m3", "m3"),
        end_hash_case("m3.3", M33, "verify_m33.py"),
        end_hash_case("m3.4", M34, "verify_m34_visible.py"),
        gold_case("m4", "Siedlungsanker", M4,
                  "ANCHOR = (64, 40)", "ANCHOR = (65, 40)", ["verify_m4.py"]),
        pixel_case("P4", P4_IMAGE),
        pixel_case("P1", "raylib-p1-assets.png"),
        pixel_case("P2", P2_IMAGE),
        pixel_case("P5", P5_IMAGE),
        gold_case("m4", "Beleg-Takt P4", P4_JSON,
                  '"clock": 0.55', '"clock": 0.60', ["verify_m4.py"]),
        gold_case("sequence", "START_HASH", SEQUENCE,
                  f'START_HASH = "{start}"', f'START_HASH = "{flip(start)}"',
                  ["verify_sequence.py"]),
        gold_case("sequence", "S1-Kernhash", SEQUENCE,
                  '"hash": "33a48ac08eff8b9b7c92ad1632664f7c351f003a2ba1582f833b2b56f4d18bde"',
                  '"hash": "43a48ac08eff8b9b7c92ad1632664f7c351f003a2ba1582f833b2b56f4d18bde"',
                  ["verify_sequence.py"]),
        gold_case("sequence", "Raum 61,38", SEQUENCE,
                  "(4, 61, 38, 1, 1, 1, 0)", "(4, 8, 0, 1, 1, 1, 0)",
                  ["verify_sequence.py"]),
        gold_case("sequence", "Pixel-Zeile im Beleg", EVIDENCE,
                  row, flip(row), ["verify_sequence.py"]),
        gold_case("sequence", "START_HASH mit --repeat", SEQUENCE,
                  f'START_HASH = "{start}"', f'START_HASH = "{flip(start)}"',
                  ["verify_sequence.py", "--repeat"],
                  marker="StartHash weicht ab", host_free=True),
    ]


def make_sandbox() -> Path:
    """Kopie des Arbeitsbaums; Mutationen treffen nie die Quelle."""
    sandbox = Path(tempfile.mkdtemp(prefix="wwa-mutation-"))
    try:
        for part in SANDBOX_PARTS:
            source = ROOT / part
            if not source.exists():
                raise SystemExit(f"BLOCK: Sandbox-Quelle fehlt: {part}")
            destination = sandbox / part
            destination.parent.mkdir(parents=True, exist_ok=True)
            shutil.copytree(
                source, destination,
                ignore=shutil.ignore_patterns("__pycache__", "*.pyc"),
            )
    except BaseException:
        shutil.rmtree(sandbox, ignore_errors=True)
        raise
    return sandbox


def remap_case(case: dict, sandbox: Path) -> dict:
    mapped = dict(case)
    mapped["path"] = sandbox / case["path"].relative_to(ROOT)
    return mapped


def run(cmd: list[str], sandbox: Path) -> tuple[int, str]:
    result = subprocess.run(
        [sys.executable, str(sandbox / "scripts" / cmd[0]), *cmd[1:]],
        cwd=sandbox, capture_output=True, text=True,
    )
    return result.returncode, (result.stdout + result.stderr).strip()


def run_case(case: dict, sandbox: Path) -> tuple[bool, str]:
    path: Path = case["path"]
    marker = case.get("marker")
    original = path.read_bytes()
    base_rc, base_out = run(case["cmd"], sandbox) if marker else (0, "")
    try:
        text = original.decode("utf-8")
        if case["old"] not in text:
            return False, f"Anker fehlt in {path.name}"
        path.write_bytes(text.replace(case["old"], case["new"], 1).encode("utf-8"))
        mutant_rc, mutant_out = run(case["cmd"], sandbox)
    finally:
        path.write_bytes(original)
    restored_rc, restored_out = run(case["cmd"], sandbox)
    if marker:
        blocked = mutant_rc != 0 and marker in mutant_out and marker not in base_out
    else:
        blocked = mutant_rc != 0 and "BLOCK" in mutant_out
    restored = restored_rc == 0 or (bool(marker) and case.get("host_free"))
    detail = next((line for line in mutant_out.splitlines() if line.startswith("BLOCK")),
                  "kein BLOCK")
    return blocked and restored, f"rc={mutant_rc} -> rc={restored_rc} {detail[:80]}"


def parse_only(value: str, total: int) -> list[int]:
    selected: list[int] = []
    for part in value.split(","):
        if "-" in part:
            start, end = part.split("-", 1)
            selected.extend(range(int(start), int(end) + 1))
        elif part:
            selected.append(int(part))
    invalid = [index for index in selected if not 0 <= index < total]
    if invalid:
        raise SystemExit(f"BLOCK: Fall {invalid} gibt es nicht")
    return selected


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--only", help="Nummern, z. B. 0,3-5")
    parser.add_argument("--list", action="store_true", help="Faelle auflisten")
    args = parser.parse_args()

    cases = build_cases()
    if args.list:
        for index, case in enumerate(cases):
            print(f"{index:2}  {case['check']:8}  {case['name']}")
        return 0
    selected = parse_only(args.only, len(cases)) if args.only else list(range(len(cases)))

    sandbox = make_sandbox()
    try:
        cases = [remap_case(case, sandbox) for case in cases]
        print(f"{'Check':9} {'Fall':24} {'Ergebnis'}", flush=True)
        failed = 0
        for index in selected:
            case = cases[index]
            ok, detail = run_case(case, sandbox)
            if not ok:
                failed += 1
            print(f"{case['check']:9} {case['name']:24} "
                  f"{'OK  ' if ok else 'BAD '} {detail}", flush=True)

        total = len(selected)
        print(f"GESAMT: {'PASS' if not failed else 'BLOCK'} "
              f"({total - failed}/{total} Faelle rot -> gruen)", flush=True)
        return 0 if not failed else 1
    finally:
        shutil.rmtree(sandbox, ignore_errors=True)


if __name__ == "__main__":
    sys.exit(main())
