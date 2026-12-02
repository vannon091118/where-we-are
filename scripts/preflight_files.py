#!/usr/bin/env python3
"""Dateisammlung und Pfadnormalisierung für Preflight."""
from __future__ import annotations

import fnmatch
import os
from pathlib import Path
from typing import Any


def normalize(path: str) -> str:
    value = path.replace("\\", "/")
    return value[2:] if value.startswith("./") else value


def excluded(path: str, cfg: dict[str, Any]) -> bool:
    rel = normalize(path)
    ext = Path(rel).suffix.lower()
    if ext in {item.lower() for item in cfg["loc"]["exclude_extensions"]}:
        return True
    if rel in {normalize(item) for item in cfg["loc"].get("exclude_files", [])}:
        return True
    parts = rel.split("/")
    return any(part in cfg["loc"]["exclude_directories"] for part in parts)


def markdown_files(files: list[tuple[str, Path]]) -> list[str]:
    return [rel for rel, _ in files if Path(rel).suffix.lower() == ".md"]


def collect_files(root: Path, cfg: dict[str, Any]) -> list[tuple[str, Path]]:
    result: list[tuple[str, Path]] = []
    excluded_dirs = set(cfg["loc"]["exclude_directories"])
    for current, dirs, names in os.walk(root, followlinks=False):
        current_path = Path(current)
        dirs[:] = [d for d in dirs if d not in excluded_dirs and not (current_path / d).is_symlink()]
        for name in names:
            path = current_path / name
            rel = normalize(path.relative_to(root).as_posix())
            if path.is_symlink():
                continue
            if not excluded(rel, cfg):
                result.append((rel, path))
    result.sort(key=lambda item: item[0])
    return result


def collect_hotzone_files(root: Path, hot_zone: dict[str, Any], exclude_dirs: set[str]) -> list[tuple[str, Path]]:
    extensions = {str(item).lower() for item in hot_zone["extensions"]}
    result: list[tuple[str, Path]] = []
    for current, dirs, names in os.walk(root, followlinks=False):
        current_path = Path(current)
        dirs[:] = [name for name in dirs if name not in exclude_dirs and not (current_path / name).is_symlink()]
        for name in names:
            path = current_path / name
            if path.is_symlink() or path.suffix.lower() not in extensions:
                continue
            result.append((path.relative_to(root).as_posix(), path))
    return sorted(result)


def scratch_match(rel: str, cfg: dict[str, Any]) -> bool:
    name = Path(rel).name
    return any(
        fnmatch.fnmatch(name, pattern) or fnmatch.fnmatch(rel, pattern)
        for pattern in cfg.get("scratch_globs", [])
    )


def self_test() -> None:
    assert normalize(".\\a") == "a"
    assert normalize("docs/a.md") == "docs/a.md"
    assert markdown_files([("README.md", Path("README.md")), ("scripts/a.py", Path("scripts/a.py"))]) == ["README.md"]
    cfg = {
        "loc": {"exclude_extensions": [".png"], "exclude_directories": ["build"]},
        "scratch_globs": ["*.tmp"],
    }
    assert excluded("bild.png", cfg)
    assert excluded("build/a.c", cfg)
    assert not excluded("src/a.c", cfg)
    cfg["loc"]["exclude_files"] = ["state/lock"]
    assert excluded("state/lock", cfg)
    assert not excluded("state/other", cfg)
    assert scratch_match("a.tmp", cfg)
    assert not scratch_match("a.c", cfg)
    print("preflight_files: Selbsttest bestanden")


if __name__ == "__main__":
    self_test()
