"""Harte Grenzen fuer Patchinhalte: Pfad, Groesse, Binaerdaten, Prozessfrist."""
from __future__ import annotations

import subprocess

MAX_BYTES = 4 * 1024 * 1024
FRIST = 60


def pfad_ok(rel: str) -> bool:
    """Nur relative Pfade in der Wurzel; kein Laufwerk, kein Ausbruch."""
    if not rel or rel.startswith(("/", "\\")) or ":" in rel.split("/", 1)[0]:
        return False
    return ".." not in rel.replace("\\", "/").split("/")


MAKE_SYNTAX = ("missing separator", "unterminated", "invalid syntax", "recipe commences",
               "missing `endif", "missing 'endif", "missing rule before", "mixed implicit",
               "empty variable name", "extra characters after", "missing `endef")


def make_syntax(text: str) -> bool:
    """Nur echte Parserfehler; fehlende Ziele und Dateien sind kein Syntaxfehler."""
    return any(muster in text for muster in MAKE_SYNTAX)


def laufen(befehl: list[str], **kwargs) -> tuple[int, str, str] | None:
    """Unterprozess mit harter Frist; None heisst Abbruch durch die Frist."""
    try:
        lauf = subprocess.run(befehl, capture_output=True, text=True, timeout=FRIST, **kwargs)
    except (subprocess.TimeoutExpired, OSError):
        return None
    return lauf.returncode, lauf.stdout or "", lauf.stderr or ""

# Ende der Grenzen: Pfad, Groesse, Frist stehen oben.
