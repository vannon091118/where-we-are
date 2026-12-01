#!/usr/bin/env python3
"""Pre-Merge-Gate fuer git pull / git merge / gh pr merge.

Standalone-Werkzeug, nicht automatisch verdrahtet: Es prueft den uebergebenen
Befehl und startet nur bei einem Pull/Merge adversarial_review.py. Bei jedem
anderen Befehl endet es sofort mit Exit 0.

    python scripts/pre_merge_gate.py git pull
    python scripts/pre_merge_gate.py gh pr merge 82 --squash
"""

import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

MERGE_CMDS = ("git pull", "git merge", "gh pr merge")


def is_merge_command(argv: list[str]) -> bool:
    text = " ".join(argv)
    return any(cmd in text for cmd in MERGE_CMDS)


def main() -> int:
    if not is_merge_command(sys.argv[1:]):
        return 0

    import subprocess
    result = subprocess.run(
        [sys.executable, str(ROOT / "scripts" / "adversarial_review.py")],
        cwd=ROOT,
    )
    return result.returncode


if __name__ == "__main__":
    sys.exit(main())
