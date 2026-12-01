#!/usr/bin/env python3
"""Adversarial Pre-Merge-Review.

Standalone-Werkzeug vor `git pull`, `git merge` und `gh pr merge`; nicht
automatisch verdrahtet. Aufruf von Hand oder ueber scripts/pre_merge_gate.py.

Pruefungen (alle muessen PASS liefern, sonst BLOCK):

1. Preflight (scripts/preflight.py) — Kompilation, C-Tests, JSON/Markdown/Kanon,
   Hotzone (500er Hardcap), Doc-IDs, Doku-Wahrheit (content/ vs docs),
   Parity-Gate, Golden-Gate, host/-Pfade, Arbeitsmarker, tote Links.
2. Parity-Check (scripts/parity.py --check) — content/parity.json gegen heutigen Kern.
3. Golden-Check (scripts/golden.py --check) — Golden-Register gegen HEAD und Messung.
4. Red-Team-Gegenproben (scripts/redteam.py, gewaehlte Stuecke) — jede Pruefung
   muss gruen fahren UND einen injizierten Fehler fangen.

Verwendung:

    python scripts/adversarial_review.py [--skip-redteam]

Ohne --skip-redteam laeuft eine Teilmenge der Red-Team-Gegenproben
(teilbar, damit der Hook zeitlich beherrschbar bleibt).
"""

from __future__ import annotations

import argparse
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent


def run(cmd: list[str], label: str) -> int:
    print(f"=== {label} ===")
    result = subprocess.run(
        [sys.executable, str(ROOT / cmd[0]), *cmd[1:]],
        cwd=ROOT,
        capture_output=True,
        text=True,
    )
    if result.stdout:
        print(result.stdout)
    if result.stderr:
        print(result.stderr, file=sys.stderr)
    if result.returncode != 0:
        print(f"BLOCK: {label} endete mit Exit {result.returncode}")
    return result.returncode


def main() -> int:
    parser = argparse.ArgumentParser(description="Adversarial Pre-Merge-Review")
    parser.add_argument("--skip-redteam", action="store_true", help="Red-Team-Gegenproben überspringen")
    args = parser.parse_args()

    blocking = 0

    # 1. Preflight (enthält Parity-Gate, Golden-Gate, Doc-IDs, Doku-Wahrheit, Hotzone)
    rc = run(["scripts/preflight.py"], "Preflight")
    blocking += rc

    # 2. Parity-Check (explizit, obwohl bereits im Preflight-Gate enthalten)
    rc = run(["scripts/parity.py", "--check"], "Parity-Check")
    blocking += rc

    # 3. Golden-Check (explizit, obwohl bereits im Preflight-Gate enthalten)
    rc = run(["scripts/golden.py", "--check"], "Golden-Check")
    blocking += rc

    # 4. Red-Team-Gegenproben (ausgewaehlte Stuecke, damit der Hook nicht blockiert)
    if not args.skip_redteam:
        rc = run(
            ["scripts/redteam.py", "--part", "1", "--size", "3"],
            "Red-Team (Stueck 1 von 3)",
        )
        blocking += rc

    if blocking:
        print(f"\nADVERSARIAL REVIEW: BLOCK ({blocking} Pruefungen fehlgeschlagen)")
        return 1

    print("\nADVERSARIAL REVIEW: PASS — alle Pruefungen gruen")
    return 0


if __name__ == "__main__":
    sys.exit(main())
