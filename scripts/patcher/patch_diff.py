#!/usr/bin/env python3
"""Unified Diff: strikter Parser und Anwender mit Kontextvergleich."""
from __future__ import annotations

import re
from dataclasses import dataclass

KOPF = re.compile(r"^@@ -(\d+)(?:,(\d+))? \+(\d+)(?:,(\d+))? @@")
IGNORIERT = (
    "diff --git ",
    "index ",
    "new file mode ",
    "deleted file mode ",
    "old mode ",
    "new mode ",
    "similarity index ",
    "rename from ",
    "rename to ",
)


class DiffFehler(Exception):
    pass


@dataclass(frozen=True)
class Hunk:
    alt_start: int
    alt_count: int
    neu_start: int
    neu_count: int
    zeilen: tuple[tuple[str, str], ...]
    ohne_ende: bool = False


def _zerlege(text: str) -> tuple[list[str], bool]:
    if text == "":
        return [], False
    if text.endswith("\n"):
        return text.split("\n")[:-1], True
    return text.split("\n"), False


def _hunk(zeilen: list[str], start: int, kopf: re.Match[str]) -> tuple[Hunk, int]:
    alt = int(kopf.group(2) or 1)
    neu = int(kopf.group(4) or 1)
    i = start + 1
    inhalt: list[tuple[str, str]] = []
    rest_alt, rest_neu = alt, neu
    letzte_art = ""
    ohne_ende = False
    while rest_alt > 0 or rest_neu > 0:
        if i >= len(zeilen):
            raise DiffFehler("Hunk endet zu frueh")
        zeile = zeilen[i]
        if zeile.startswith("\\"):
            if letzte_art in ("+", " "):
                ohne_ende = True
            i += 1
            continue
        if zeile.startswith(" "):
            rest_alt -= 1
            rest_neu -= 1
            letzte_art = " "
        elif zeile.startswith("-"):
            rest_alt -= 1
            letzte_art = "-"
        elif zeile.startswith("+"):
            rest_neu -= 1
            letzte_art = "+"
        else:
            raise DiffFehler(f"ungueltige Hunk-Zeile: {zeile[:40]!r}")
        inhalt.append((letzte_art, zeile[1:]))
        if rest_alt < 0 or rest_neu < 0:
            raise DiffFehler("Hunk-Zaehler passen nicht zum Inhalt")
        i += 1
    while i < len(zeilen) and zeilen[i].startswith("\\"):
        if letzte_art in ("+", " "):
            ohne_ende = True
        i += 1
    return Hunk(int(kopf.group(1)), alt, int(kopf.group(3)), neu, tuple(inhalt), ohne_ende), i


def parse(text: str) -> list[Hunk]:
    if not isinstance(text, str) or not text.strip():
        raise DiffFehler("Diff ist leer")
    zeilen, _ = _zerlege(text)
    hunks: list[Hunk] = []
    i = 0
    while i < len(zeilen):
        zeile = zeilen[i]
        if zeile.startswith("--- ") or zeile.startswith("+++ "):
            i += 1
            continue
        if zeile.startswith(IGNORIERT):
            i += 1
            continue
        kopf = KOPF.match(zeile)
        if kopf is None:
            raise DiffFehler(f"ungueltige Zeile ausserhalb eines Hunks: {zeile[:60]!r}")
        hunk, i = _hunk(zeilen, i, kopf)
        hunks.append(hunk)
    if not hunks:
        raise DiffFehler("Diff enthaelt keinen Hunk")
    return hunks


def anwenden(basis: str, hunks: list[Hunk], rel: str = "?") -> str:
    basis_zeilen, basis_ende = _zerlege(basis)
    ergebnis: list[str] = []
    position = 0
    ohne_ende = False
    for hunk in hunks:
        start = hunk.alt_start if hunk.alt_count == 0 else hunk.alt_start - 1
        if start < position:
            raise DiffFehler(f"{rel}: Hunk ueberlappt bei Zeile {hunk.alt_start}")
        if start > len(basis_zeilen):
            raise DiffFehler(f"{rel}: Hunk beginnt hinter dem Dateiende")
        ergebnis.extend(basis_zeilen[position:start])
        cursor = start
        for art, text in hunk.zeilen:
            if art == " ":
                if cursor >= len(basis_zeilen) or basis_zeilen[cursor] != text:
                    raise DiffFehler(f"{rel}: Kontext passt nicht bei Zeile {cursor + 1}")
                ergebnis.append(text)
                cursor += 1
            elif art == "-":
                if cursor >= len(basis_zeilen) or basis_zeilen[cursor] != text:
                    raise DiffFehler(f"{rel}: Entfernung passt nicht bei Zeile {cursor + 1}")
                cursor += 1
            else:
                ergebnis.append(text)
        position = cursor
        ohne_ende = hunk.ohne_ende
    ergebnis.extend(basis_zeilen[position:])
    am_ende = position >= len(basis_zeilen)
    ende = (not ohne_ende) if am_ende else basis_ende
    return "\n".join(ergebnis) + ("\n" if ende and ergebnis else "")


def self_test() -> None:
    text = (
        "--- a/x.c\n+++ b/x.c\n@@ -1 +1 @@\n-int a = 1;\n+int a = 2;\n"
    )
    assert anwenden("int a = 1;\n", parse(text)) == "int a = 2;\n"
    neu = "--- /dev/null\n+++ b/y.c\n@@ -0,0 +1,2 @@\n+int a;\n+int b;\n"
    assert anwenden("", parse(neu)) == "int a;\nint b;\n"
    mitten = "--- a/z.c\n+++ b/z.c\n@@ -1 +1 @@\n-erst\n+zweit\n"
    assert anwenden("erst\nrest", parse(mitten)) == "zweit\nrest"
    ohne = "--- a/z.c\n+++ b/z.c\n@@ -1 +1 @@\n-erst\n\\ No newline at end of file\n+zweit\n\\ No newline at end of file\n"
    assert anwenden("erst", parse(ohne)) == "zweit"
    try:
        anwenden("int a = 1;\n", parse(text.replace("-int a = 1;", "-int a = 9;")))
    except DiffFehler:
        pass
    else:
        raise AssertionError("falscher Kontext wurde akzeptiert")
    print("patch_diff: Selbsttest bestanden")


if __name__ == "__main__":
    self_test()
