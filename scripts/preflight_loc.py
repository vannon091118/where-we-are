#!/usr/bin/env python3
"""LOC-Scanner: Code- und Kommentarzeilen, Kategorien und Pfadzuordnung.

Nichtleere Zeilen sind die Basis. Eine Code-Zeile enthält nach dem Entfernen
der Kommentare mindestens ein Code-Token; eine Kommentarzeile enthält nur
Kommentar. Docstrings zählen als Code, weil sie Laufzeitstrings sind.
Markdown hat keine Kommentare; dort gilt die Zeilenzahl.
"""
from __future__ import annotations

import io
import re
import sys
import tokenize
from dataclasses import dataclass
from functools import lru_cache
from pathlib import Path
from typing import Any

C_SUFFIXES = {".c", ".cc", ".cpp", ".cxx", ".h", ".hh", ".hpp", ".hxx", ".java"}
SUPPORTED_SUFFIXES = C_SUFFIXES | {".py", ".ps1", ".lua", ".md"}


@dataclass(frozen=True)
class Measure:
    code: int
    comments: int
    nonblank: int


def _nonblank(text: str) -> int:
    return sum(1 for line in text.splitlines() if line.strip())


def _count_c(text: str) -> tuple[int, int]:
    code = comments = 0
    in_block = in_string = False
    quote = ""
    for raw in text.splitlines():
        if not raw.strip():
            continue
        i = 0
        has_code = has_comment = False
        while i < len(raw):
            if in_block:
                has_comment = True
                end = raw.find("*/", i)
                if end < 0:
                    i = len(raw)
                else:
                    in_block = False
                    i = end + 2
                continue
            if in_string:
                has_code = True
                while i < len(raw):
                    if raw[i] == "\\":
                        i += 2
                    elif raw[i] == quote:
                        in_string = False
                        i += 1
                        break
                    else:
                        i += 1
                continue
            ch = raw[i]
            nxt = raw[i + 1] if i + 1 < len(raw) else ""
            if ch == "/" and nxt == "/":
                has_comment = True
                break
            if ch == "/" and nxt == "*":
                has_comment = True
                in_block = True
                i += 2
            elif ch in "\"'":
                has_code = True
                in_string = True
                quote = ch
                i += 1
            else:
                if not ch.isspace():
                    has_code = True
                i += 1
        if has_code:
            code += 1
        elif has_comment:
            comments += 1
    return code, comments


def _count_python(text: str) -> tuple[int, int]:
    code_rows: set[int] = set()
    comment_rows: set[int] = set()
    ignore = {tokenize.NL, tokenize.NEWLINE, tokenize.INDENT, tokenize.DEDENT, tokenize.ENDMARKER}
    try:
        for token in tokenize.generate_tokens(io.StringIO(text).readline):
            if token.type == tokenize.COMMENT:
                comment_rows.add(token.start[0])
            elif token.type not in ignore:
                code_rows.update(range(token.start[0], token.end[0] + 1))
    except (tokenize.TokenError, IndentationError) as exc:
        raise ValueError(f"Python-Tokenizer: {exc}") from exc
    return len(code_rows), len(comment_rows - code_rows)


def _count_powershell(text: str) -> tuple[int, int]:
    code = comments = 0
    in_block = False
    for raw in text.splitlines():
        if not raw.strip():
            continue
        i = 0
        has_code = has_comment = False
        while i < len(raw):
            if in_block:
                has_comment = True
                end = raw.find("#>", i)
                if end < 0:
                    i = len(raw)
                else:
                    in_block = False
                    i = end + 2
                continue
            if raw.startswith("<#", i):
                has_comment = True
                in_block = True
                i += 2
            elif raw[i] == "#":
                has_comment = True
                break
            elif raw[i] in "'\"":
                has_code = True
                quote = raw[i]
                i += 1
                while i < len(raw):
                    if raw[i] == "`":
                        i += 2
                    elif raw[i] == quote:
                        i += 1
                        break
                    else:
                        i += 1
            else:
                if not raw[i].isspace():
                    has_code = True
                i += 1
        if has_code:
            code += 1
        elif has_comment:
            comments += 1
    return code, comments


def _count_lua(text: str) -> tuple[int, int]:
    code = comments = 0
    in_block = False
    for raw in text.splitlines():
        if not raw.strip():
            continue
        i = 0
        has_code = has_comment = False
        while i < len(raw):
            if in_block:
                has_comment = True
                end = raw.find("]]", i)
                if end < 0:
                    i = len(raw)
                else:
                    in_block = False
                    i = end + 2
                continue
            if raw.startswith("--[[", i):
                has_comment = True
                in_block = True
                i += 4
            elif raw.startswith("--", i):
                has_comment = True
                break
            elif raw[i] in "'\"":
                has_code = True
                quote = raw[i]
                i += 1
                while i < len(raw):
                    if raw[i] == "\\":
                        i += 2
                    elif raw[i] == quote:
                        i += 1
                        break
                    else:
                        i += 1
            else:
                if not raw[i].isspace():
                    has_code = True
                i += 1
        if has_code:
            code += 1
        elif has_comment:
            comments += 1
    return code, comments


def measure_text(rel: str, text: str) -> Measure:
    suffix = Path(rel).suffix.lower()
    nonblank = _nonblank(text)
    if suffix in C_SUFFIXES:
        code, comments = _count_c(text)
    elif suffix == ".py":
        code, comments = _count_python(text)
    elif suffix == ".ps1":
        code, comments = _count_powershell(text)
    elif suffix == ".lua":
        code, comments = _count_lua(text)
    elif suffix == ".md":
        code, comments = nonblank, 0
    else:
        raise ValueError(f"kein LOC-Scanner für {suffix or 'ohne Endung'}")
    return Measure(code, comments, nonblank)


def read_source(path: Path) -> str:
    try:
        return path.read_text(encoding="utf-8")
    except (OSError, UnicodeDecodeError) as exc:
        raise ValueError(f"unlesbar: {exc}") from exc


@lru_cache(maxsize=128)
def _glob_regex(pattern: str) -> re.Pattern[str]:
    out = ["^"]
    i = 0
    while i < len(pattern):
        if pattern.startswith("**/", i):
            out.append("(?:.*/)?")
            i += 3
        elif pattern.startswith("**", i):
            out.append(".*")
            i += 2
        elif pattern[i] == "*":
            out.append("[^/]*")
            i += 1
        elif pattern[i] == "?":
            out.append("[^/]")
            i += 1
        else:
            out.append(re.escape(pattern[i]))
            i += 1
    out.append("$")
    return re.compile("".join(out))


def category_for(rel: str, categories: list[dict[str, Any]]) -> dict[str, Any] | None:
    rel = rel.replace("\\", "/")
    for category in categories:
        if any(_glob_regex(pattern).fullmatch(rel) for pattern in category["include"]):
            return category
    return None


def exception_for(rel: str, exceptions: list[dict[str, Any]]) -> dict[str, Any] | None:
    for exception in exceptions:
        if exception["path"] == rel:
            return exception
    return None


def self_test() -> None:
    c_cases = {
        "int a; // x\n": (1, 0),
        "// x\n": (0, 1),
        "/* x */\n": (0, 1),
        "/* x\ny */\n": (0, 2),
        "int a; /* x\ny */\n": (1, 1),
        'const char *s = "//";\n': (1, 0),
        "int a; // x\nint b;\n": (2, 0),
        "/* x */ int a;\n": (1, 0),
        'const char *s = "/*";\n': (1, 0),
        "char c = '/'; char d = '*'; // x\n": (1, 0),
        "/* x */\nint a;\n": (1, 1),
    }
    for text, expected in c_cases.items():
        assert _count_c(text) == expected, text
    assert _count_python("# x\n") == (0, 1)
    assert _count_python("x = 1  # x\n") == (1, 0)
    assert _count_python('s = "#"\n') == (1, 0)
    assert _count_python('"""doc\nline"""\nx = 1\n') == (3, 0)
    assert _count_python('"""doc # kein Kommentar"""\n') == (1, 0)
    assert _count_python('# """\n') == (0, 1)
    assert measure_text("README.md", "# Titel\n\nText\n").nonblank == 2
    assert _glob_regex("docs/**/*.md").fullmatch("docs/a.md")
    assert _glob_regex("docs/**/*.md").fullmatch("docs/x/a.md")
    assert not _glob_regex("docs/**/*.md").fullmatch("README.md")
    assert _glob_regex("*.md").fullmatch("README.md")
    assert not _glob_regex("*.md").fullmatch("docs/a.md")
    categories = [
        {"id": "facade", "include": ["**/facade_*.c"]},
        {"id": "core", "include": ["simcore/**"]},
    ]
    assert category_for("simcore/src/facade_x.c", categories)["id"] == "facade"
    assert category_for("simcore/src/a.c", categories)["id"] == "core"
    assert category_for("host/a.c", categories) is None
    assert exception_for("a.c", [{"path": "a.c"}]) == {"path": "a.c"}
    try:
        read_source(Path("."))
    except ValueError:
        pass
    else:
        raise AssertionError("Verzeichnis muss als unlesbar blockieren")
    print("preflight_loc: Selbsttest bestanden")


def _main(argv: list[str]) -> int:
    if "--self-test" in argv:
        self_test()
        return 0
    if len(argv) < 2:
        print("Aufruf: python scripts/preflight_loc.py --self-test | DATEI ...")
        return 2
    for rel in argv[1:]:
        measure = measure_text(rel, Path(rel).read_text(encoding="utf-8"))
        print(f"{measure.code}\t{measure.comments}\t{measure.nonblank}\t{rel}")
    return 0


if __name__ == "__main__":
    raise SystemExit(_main(sys.argv))
