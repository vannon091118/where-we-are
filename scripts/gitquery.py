#!/usr/bin/env python3
"""Ein Git-Zugriff fuer alle Preflight-Stufen.

Die Identitaet der Hooks, der Rueckwaerts-Lauf der Pipeline und der
Beleg-Stempel fragen alle dasselbe: Exit-Code und Ausgabe eines
Git-Kommandos. Diese Datei ist der einzige Ort dafuer.
"""
from __future__ import annotations

import subprocess
from pathlib import Path


def lauf(
    root: Path, *args: str, env: dict[str, str] | None = None
) -> tuple[int, str]:
    try:
        ergebnis = subprocess.run(
            ["git", *args], cwd=root, capture_output=True, text=True, env=env
        )
    except OSError as exc:
        return 127, str(exc)
    return ergebnis.returncode, ergebnis.stdout


def text(root: Path, *args: str, env: dict[str, str] | None = None) -> str | None:
    code, ausgabe = lauf(root, *args, env=env)
    return ausgabe if code == 0 else None


def bytes_out(root: Path, *args: str) -> bytes | None:
    """Rohbytes eines Git-Objekts, etwa `git show HEAD:datei` oder `:pfad`."""
    try:
        ergebnis = subprocess.run(["git", *args], cwd=root, capture_output=True)
    except OSError:
        return None
    return ergebnis.stdout if ergebnis.returncode == 0 else None


def self_test() -> None:
    hier = Path(__file__).resolve().parent.parent
    code, ausgabe = lauf(hier, "rev-parse", "--show-toplevel")
    assert code in (0, 127), code
    if code == 0:
        assert ausgabe.strip().endswith(hier.name)
    assert text(hier, "show", "definitely-not-a-ref") is None
    print("gitquery: Selbsttest bestanden")


if __name__ == "__main__":
    import sys

    if "--self-test" in sys.argv:
        self_test()
        raise SystemExit(0)
    print("Aufruf: python scripts/gitquery.py --self-test")
    raise SystemExit(2)
