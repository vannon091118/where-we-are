#!/usr/bin/env python3
"""Rot/Gruen-Matrix: erkennt jede Pruefung einen verfaelschten Goldwert?

Fuer jeden Fall wird eine Datei byte-genau gesichert, genau ein Goldwert
veraendert, die Pruefung gefahren (muss mit BLOCK rot werden), die Datei
zurueckgeschrieben und die Pruefung erneut gefahren (muss gruen werden).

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
import subprocess
import sys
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


def read(path: Path) -> str:
    return path.read_text(encoding="utf-8")


def flip(value: str) -> str:
    """Erste Hexziffer austauschen; das Ergebnis bleibt 64 Zeichen lang."""
    first = "1" if value[0] != "1" else "2"
    return first + value[1:]


def baseline_case(check: str, key: str) -> dict:
    """Erster Hash des angegebenen Baseline-Blocks, am Block verankert.

    Der blosse Hashwert reicht nicht: m1, m2 und m3 beginnen mit demselben
    Startwert. Der Anker enthaelt deshalb den Schluessel und die Einrueckung.
    """
    match = re.search(rf'("{key}": \[\s*")([0-9a-f]{{64}})"', read(BASELINE))
    if not match:
        raise SystemExit(f"BLOCK: Baseline-Eintrag {key} fehlt")
    return {"check": check, "name": f"Baseline {key}[0]", "path": BASELINE,
            "old": match.group(1) + match.group(2),
            "new": match.group(1) + flip(match.group(2)),
            "cmd": [f"verify_{check}.py"]}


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


def build_cases() -> list[dict]:
    p4 = pixel_hash(P4_IMAGE)
    p1 = pixel_hash("raylib-p1-assets.png")
    p2 = pixel_hash(P2_IMAGE)
    p5 = pixel_hash(P5_IMAGE)
    row = doc_row_hash()
    return [
        baseline_case("m1", "m1"),
        baseline_case("m2", "m2"),
        baseline_case("m3", "m3"),
        {"check": "m3.3", "name": "END_HASH", "path": M33,
         "old": "c0f3e224eeed5a6bf5e4cb37e4effcb1b24fcc2ba84a2d38809806e71fe08dae",
         "new": "d0f3e224eeed5a6bf5e4cb37e4effcb1b24fcc2ba84a2d38809806e71fe08dae",
         "cmd": ["verify_m33.py"]},
        {"check": "m3.4", "name": "END_HASH", "path": M34,
         "old": "c8416f86c03e6531d310adf728ba37c55cb77f1cd83cd17a30e03bdec3f29064",
         "new": "d8416f86c03e6531d310adf728ba37c55cb77f1cd83cd17a30e03bdec3f29064",
         "cmd": ["verify_m34_visible.py"]},
        {"check": "m4", "name": "Siedlungsanker", "path": M4,
         "old": "ANCHOR = (64, 40)", "new": "ANCHOR = (65, 40)",
         "cmd": ["verify_m4.py"]},
        {"check": "m4", "name": "P4-Bild Pixel-SHA", "path": M4,
         "old": p4, "new": flip(p4), "cmd": ["verify_m4.py"]},
        {"check": "m4", "name": "P1-Bild Pixel-SHA", "path": M4,
         "old": p1, "new": flip(p1), "cmd": ["verify_m4.py"]},
        {"check": "m4", "name": "P2-Bild Pixel-SHA", "path": M4,
         "old": p2, "new": flip(p2), "cmd": ["verify_m4.py"]},
        {"check": "m4", "name": "P5-Bild Pixel-SHA", "path": M4,
         "old": p5, "new": flip(p5), "cmd": ["verify_m4.py"]},
        {"check": "m4", "name": "Beleg-Takt P4", "path": P4_JSON,
         "old": '"clock": 0.55', "new": '"clock": 0.60',
         "cmd": ["verify_m4.py"]},
        {"check": "sequence", "name": "START_HASH", "path": SEQUENCE,
         "old": "START_HASH = \"1e6982f9228f232135747bd2b4b18557d7c14e113bee0e8f47c52a62c29e41f6\"",
         "new": "START_HASH = \"2e6982f9228f232135747bd2b4b18557d7c14e113bee0e8f47c52a62c29e41f6\"",
         "cmd": ["verify_sequence.py"]},
        {"check": "sequence", "name": "S1-Kernhash", "path": SEQUENCE,
         "old": "\"hash\": \"33a48ac08eff8b9b7c92ad1632664f7c351f003a2ba1582f833b2b56f4d18bde\"",
         "new": "\"hash\": \"43a48ac08eff8b9b7c92ad1632664f7c351f003a2ba1582f833b2b56f4d18bde\"",
         "cmd": ["verify_sequence.py"]},
        {"check": "sequence", "name": "Raum 61,38", "path": SEQUENCE,
         "old": "(4, 61, 38, 1, 1, 1, 0)", "new": "(4, 8, 0, 1, 1, 1, 0)",
         "cmd": ["verify_sequence.py"]},
        {"check": "sequence", "name": "Pixel-Zeile im Beleg", "path": EVIDENCE,
         "old": row, "new": flip(row), "cmd": ["verify_sequence.py"]},
        {"check": "sequence", "name": "START_HASH mit --repeat", "path": SEQUENCE,
         "old": "START_HASH = \"1e6982f9228f232135747bd2b4b18557d7c14e113bee0e8f47c52a62c29e41f6\"",
         "new": "START_HASH = \"2e6982f9228f232135747bd2b4b18557d7c14e113bee0e8f47c52a62c29e41f6\"",
         "cmd": ["verify_sequence.py", "--repeat"]},
    ]


def run(cmd: list[str]) -> tuple[int, str]:
    result = subprocess.run([sys.executable, *(str(ROOT / "scripts" / cmd[0]), *cmd[1:])],
                            cwd=ROOT, capture_output=True, text=True)
    return result.returncode, (result.stdout + result.stderr).strip()


def run_case(case: dict) -> tuple[bool, str]:
    path: Path = case["path"]
    original = path.read_bytes()
    try:
        text = original.decode("utf-8")
        if case["old"] not in text:
            return False, f"Anker fehlt in {path.name}"
        path.write_bytes(text.replace(case["old"], case["new"], 1).encode("utf-8"))
        mutant_rc, mutant_out = run(case["cmd"])
    finally:
        path.write_bytes(original)
    restored_rc, restored_out = run(case["cmd"])
    blocked = mutant_rc != 0 and "BLOCK" in mutant_out
    restored = restored_rc == 0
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

    print(f"{'Check':9} {'Fall':24} {'Ergebnis'}", flush=True)
    failed = 0
    for index in selected:
        case = cases[index]
        ok, detail = run_case(case)
        if not ok:
            failed += 1
        print(f"{case['check']:9} {case['name']:24} {'OK  ' if ok else 'BAD '} {detail}", flush=True)

    total = len(selected)
    print(f"GESAMT: {'PASS' if not failed else 'BLOCK'} ({total - failed}/{total} Faelle rot -> gruen)", flush=True)
    return 0 if not failed else 1


if __name__ == "__main__":
    sys.exit(main())
