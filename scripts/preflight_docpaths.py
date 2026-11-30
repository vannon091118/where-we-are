#!/usr/bin/env python3
"""Prüft genannte host/-Dateien in Doku und Kommentaren gegen den Baum.

Changelog-Dateien halten vergangene Stände fest. Zeilen mit "historisch" oder
"geplant" sind ausdrücklich als Vergangenheit bzw. Vorhaben markiert.
"""
from __future__ import annotations

import re
from pathlib import Path

# DOC-009: Genannte host/-Dateien müssen existieren.
HOST_PATH_RE = re.compile(r"(?<![\w/])host/([A-Za-z0-9_.-]+\.(?:c|h|cpp))\b")
C_FAMILY = {".c", ".h", ".cpp", ".cc", ".cxx", ".hpp", ".js"}
LINE_MARKERS = {".py": "#", ".ps1": "#", ".lua": "--"}
SCAN_SUFFIXES = {".md", *C_FAMILY, *LINE_MARKERS}
HISTORY_PREFIX = "docs/changelog/"
SKIP_WORDS = ("historisch", "geplant")


def comment_lines(path: str, source: str) -> list[tuple[int, str]]:
    lines = source.splitlines()
    if path.endswith(".md"):
        return list(enumerate(lines, 1))
    marker = LINE_MARKERS.get(Path(path).suffix.lower())
    if marker:
        return [(number, line) for number, line in enumerate(lines, 1)
                if line.lstrip().startswith(marker)]
    found: list[tuple[int, str]] = []
    in_block = False
    for number, line in enumerate(lines, 1):
        stripped = line.lstrip()
        if in_block:
            found.append((number, line))
            if "*/" in line:
                in_block = False
        elif stripped.startswith("/*"):
            found.append((number, line))
            in_block = "*/" not in stripped
        elif stripped.startswith("//"):
            found.append((number, line))
    return found


def scan_host_paths(path: str, source: str) -> list[tuple[int, str]]:
    paths: list[tuple[int, str]] = []
    for number, line in comment_lines(path, source):
        if any(word in line.lower() for word in SKIP_WORDS):
            continue
        for match in HOST_PATH_RE.finditer(line):
            paths.append((number, "host/" + match.group(1)))
    return paths


def check_host_paths(root: Path, contents: dict[str, str], blocking: list[str]) -> None:
    for rel in sorted(contents):
        if rel.startswith(HISTORY_PREFIX):
            continue
        if Path(rel).suffix.lower() not in SCAN_SUFFIXES:
            continue
        for number, target in scan_host_paths(rel, contents[rel]):
            if not (root / target).is_file():
                blocking.append(f"fehlender host/-Pfad {rel}:{number} -> {target}")


def self_test() -> None:
    assert scan_host_paths("docs/a.md", "`host/fehlt.c`") == [(1, "host/fehlt.c")]
    assert scan_host_paths("docs/a.md", "historisch: host/fehlt.c") == []
    assert scan_host_paths("docs/a.md", "ein geplantes host/neu.c") == []
    assert scan_host_paths("scripts/a.py", 'x = "host/fehlt.c"') == []
    assert scan_host_paths("scripts/a.py", "# host/fehlt.c\n") == [(1, "host/fehlt.c")]
    assert scan_host_paths("host/a.c", "// host/fehlt.c\n") == [(1, "host/fehlt.c")]
    assert scan_host_paths("host/a.c", "/* host/fehlt.c */\n") == [(1, "host/fehlt.c")]
    assert scan_host_paths("docs/a.md", "host/build/x.exe") == []
    assert scan_host_paths("docs/a.md", "meinhost/a.c") == []
    contents = {"docs/changelog/x.md": "host/fehlt.c\n"}
    blocking: list[str] = []
    check_host_paths(Path("."), contents, blocking)
    assert not blocking
    contents = {"docs/x.md": "host/fehlt.c\n"}
    blocking = []
    check_host_paths(Path("."), contents, blocking)
    assert blocking
    print("preflight_docpaths: Selbsttest bestanden")


if __name__ == "__main__":
    self_test()
