#!/usr/bin/env python3
"""Syntax- und Linkprüfungen für Preflight."""
from __future__ import annotations

import json
import os
from pathlib import Path
from typing import Any


def validate_syntax(rel: str, text: str, cfg: dict[str, Any]) -> list[str]:
    validator = cfg["syntax_validators"].get(Path(rel).suffix.lower())
    if not validator:
        return []
    try:
        if validator == "builtin:json":
            json.loads(text)
        elif validator == "builtin:py-compile":
            compile(text, rel, "exec")
        elif validator == "builtin:markdown-links":
            if not rel.endswith(".md"):
                return [f"Validator {validator} passt nicht zu {rel}"]
        else:
            return [f"unbekannter Syntaxvalidator für {rel}: {validator}"]
    except json.JSONDecodeError as exc:
        return [f"JSON {rel}: {exc}"]
    except SyntaxError as exc:
        return [f"Python-Syntax {rel}:{exc.lineno}: {exc.msg}"]
    return []


def resolve_local_link(root: Path, source: Path, target: str) -> Path | None:
    clean = target.split("#", 1)[0].split("?", 1)[0].strip()
    if not clean or clean.startswith("#"):
        return None
    lower = clean.lower()
    if lower.startswith(("http://", "https://", "mailto:", "data:")):
        return None
    candidate = (root / clean.lstrip("/")) if clean.startswith("/") else (source.parent / clean)
    resolved = candidate.resolve()
    try:
        if os.path.commonpath([str(root.resolve()), str(resolved)]) != str(root.resolve()):
            return Path("__outside_repo__")
    except ValueError:
        return Path("__outside_repo__")
    return resolved


def self_test() -> None:
    cfg = {
        "syntax_validators": {
            ".json": "builtin:json",
            ".py": "builtin:py-compile",
            ".md": "builtin:markdown-links",
        }
    }
    assert validate_syntax("a.json", '{"a": 1}', cfg) == []
    assert validate_syntax("a.json", "{", cfg)
    assert validate_syntax("a.py", "def x(:\n", cfg)
    assert validate_syntax("a.md", "", cfg) == []
    assert validate_syntax("a.txt", "", cfg) == []
    root = Path(".").resolve()
    assert resolve_local_link(root, root / "README.md", "https://example.com") is None
    assert resolve_local_link(root, root / "README.md", "mailto:a@b.c") is None
    assert resolve_local_link(root, root / "README.md", "README.md") == root / "README.md"
    print("preflight_syntax: Selbsttest bestanden")


if __name__ == "__main__":
    self_test()
