#!/usr/bin/env python3
"""Pre-Merge-Gate: PreToolUse-Hook vor git pull / git merge / gh pr merge.

Wird vom Harness als PreToolUse-Hook (`.claude/settings.local.json`) aufgerufen.
Nur wenn der abgehende Bash-Befehl ein Pull/Merge ist, wird der
adversarial_review.py gestartet. Bei jedem anderen Bash-Befehl beendet sich das
Skript sofort mit Exit 0 (kein Overhead).

Der Hook übergibt den Bash-Befehl als Argumente an dieses Skript.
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
