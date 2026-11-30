#!/usr/bin/env python3
"""Git-Status für Preflight, getrennt vom Prüfmonolithen."""
from __future__ import annotations

import subprocess
from pathlib import Path


def _normalize(path: str) -> str:
    value = path.replace("\\", "/")
    return value[2:] if value.startswith("./") else value


def git_status(root: Path) -> tuple[bool, dict[str, str], str | None]:
    try:
        probe = subprocess.run(
            ["git", "rev-parse", "--is-inside-work-tree"],
            cwd=root, text=True, capture_output=True, check=True,
        )
        if probe.stdout.strip() != "true":
            return False, {}, None
        status = subprocess.run(
            ["git", "status", "--short", "--untracked-files=all"],
            cwd=root, text=True, capture_output=True, check=True,
        )
    except FileNotFoundError:
        return False, {}, None
    except subprocess.CalledProcessError as exc:
        error = exc.stderr.strip()
        if "not a git repository" in error.lower() or "not a git repository" in exc.stdout.lower():
            return False, {}, None
        return False, {}, error or "git status fehlgeschlagen"

    changes: dict[str, str] = {}
    for line in status.stdout.splitlines():
        if len(line) < 4:
            continue
        state = line[:2]
        path = line[3:]
        if " -> " in path:
            path = path.rsplit(" -> ", 1)[-1]
        changes[_normalize(path)] = state
    return True, changes, None
