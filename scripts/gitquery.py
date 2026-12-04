#!/usr/bin/env python3
"""Ein Git-Zugriff fuer alle Preflight-Stufen.

Die Identitaet der Hooks, der Rueckwaerts-Lauf der Pipeline und der
Beleg-Stempel fragen alle dasselbe: Exit-Code und Ausgabe eines
Git-Kommandos. Diese Datei ist der einzige Ort dafuer.
"""
from __future__ import annotations

import os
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


def sauber() -> dict[str, str]:
    """Umgebung ohne GIT_*-Steuerung; ein Selbsttest darf nicht im Hauptbaum landen."""
    return {key: value for key, value in os.environ.items() if not key.startswith("GIT_")}


def pfade_gegen(root: Path, basis: str, ziel: str | None = "HEAD",
                env: dict[str, str] | None = None) -> set[str] | None:
    """Pfade, die sich von einem Commit unterscheiden; None bei Git-Fehler.

    `ziel=None` vergleicht gegen den Arbeitsbaum, wie es die Belegpflicht im
    laufenden Merge braucht; ein Commit-Ziel vergleicht zwei Staende, wie es
    die Commit-Kette braucht.
    """
    if not gitquery_ref(root, basis, env=env):
        return None
    argumente = ["diff", "--name-only", "-z", basis]
    if ziel is not None:
        argumente.append(ziel)
    code, ausgabe = lauf(root, *argumente, env=env)
    if code != 0:
        return None
    return {teil for teil in ausgabe.split("\0") if teil}


def gitquery_ref(root: Path, ref: str, env: dict[str, str] | None = None) -> bool:
    """Wahr, wenn die Referenz im Repository aufloesbar ist."""
    code, _ = lauf(root, "rev-parse", "--verify", "-q", ref, env=env)
    return code == 0


def commit_pfade(root: Path, sha: str, env: dict[str, str] | None = None) -> list[str] | None:
    """Dateien eines Commits gegen den ersten Elternteil; None bei Git-Fehler.

    Ein Merge zaehlt mit dem ganzen zusammengefuehrten Stand. Elternlose
    Commits (Wurzel, Shallow) laufen ueber `git show` mit eigener Zerlegung.
    """
    code, ausgabe = lauf(root, "rev-list", "--parents", "-n", "1", sha, env=env)
    if code != 0:
        return None
    eltern = ausgabe.split()[1:]
    if eltern:
        treffer = pfade_gegen(root, eltern[0], sha, env=env)
        return sorted(treffer) if treffer is not None else None
    roh = bytes_out(root, "show", "--name-only", "-z", "--format=", sha)
    if roh is None:
        return None
    return [teil.decode("utf-8", "replace") for teil in roh.split(b"\0") if teil]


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
    assert code in (0, 127, 128), code
    if code == 0:
        assert ausgabe.strip().endswith(hier.name)
    assert text(hier, "show", "definitely-not-a-ref") is None
    assert pfade_gegen(hier, "definitely-not-a-ref") is None
    if code == 0:
        assert pfade_gegen(hier, "HEAD", "HEAD") == set()
    print("gitquery: Selbsttest bestanden")


if __name__ == "__main__":
    import sys

    if "--self-test" in sys.argv:
        self_test()
        raise SystemExit(0)
    print("Aufruf: python scripts/gitquery.py --self-test")
    raise SystemExit(2)
