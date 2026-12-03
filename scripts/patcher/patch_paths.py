#!/usr/bin/env python3
"""Pfadpruefung und Basisrevision ohne Shell und ohne Fremdpaket.

Blockiert absolute Pfade, Laufwerks- und UNC-Schreibweisen, Backslashes,
`..`-Segmente, leere Pfade und jedes Symlink-Segment unterhalb der Wurzel.
"""
from __future__ import annotations

import hashlib
import re
import sys
from pathlib import Path

HIER = str(Path(__file__).resolve().parent)
if HIER not in sys.path:
    sys.path.insert(0, HIER)

import search_config

LAUFWERK = re.compile(r"^[A-Za-z]:")
LEER_HASH = hashlib.sha256(b"").hexdigest()


class PfadFehler(Exception):
    def __init__(self, code: str, pfad: str, meldung: str) -> None:
        super().__init__(meldung)
        self.code = code
        self.pfad = pfad
        self.meldung = meldung

    def als_fehler(self) -> dict:
        return {"code": self.code, "path": self.pfad, "message": self.meldung}


def pruefe_relativ(rel: object) -> str:
    if not isinstance(rel, str) or not rel:
        raise PfadFehler("unsafe_path", str(rel), "Pfad fehlt oder ist kein Text")
    if "\x00" in rel:
        raise PfadFehler("unsafe_path", rel, "Pfad enthaelt ein Nullbyte")
    if "\\" in rel:
        raise PfadFehler("unsafe_path", rel, "Backslash im Pfad ist nicht erlaubt")
    if LAUFWERK.match(rel):
        raise PfadFehler("unsafe_path", rel, "Laufwerkspfad ist nicht erlaubt")
    if rel.startswith("/") or rel.startswith("~"):
        raise PfadFehler("unsafe_path", rel, "Absoluter Pfad ist nicht erlaubt")
    if ":" in rel:
        raise PfadFehler("unsafe_path", rel, "Doppelpunkt im Pfad ist nicht erlaubt")
    if rel.endswith("/"):
        raise PfadFehler("unsafe_path", rel, "Pfad muss eine Datei benennen")
    teile = [teil for teil in rel.split("/") if teil not in ("", ".")]
    if not teile:
        raise PfadFehler("unsafe_path", rel, "Pfad ist leer")
    if any(teil == ".." for teil in teile):
        raise PfadFehler("unsafe_path", rel, "uebergeordnetes Segment ist nicht erlaubt")
    return "/".join(teile)


def zielpfad(root: Path, rel: str) -> Path:
    basis = Path(root).resolve()
    teile = pruefe_relativ(rel).split("/")
    aktuell = basis
    for nummer, teil in enumerate(teile):
        aktuell = aktuell / teil
        if aktuell.is_symlink():
            raise PfadFehler("symlink", rel, f"Symlink im Pfad: {aktuell}")
        if nummer < len(teile) - 1 and aktuell.exists() and not aktuell.is_dir():
            raise PfadFehler("unsafe_path", rel, f"kein Verzeichnis: {aktuell}")
    if not str(aktuell.resolve()).startswith(str(basis)):
        raise PfadFehler("unsafe_path", rel, "Pfad verlaesst die Wurzel")
    return aktuell


def _gemeinsam(verzeichnis: Path) -> Path:
    hinweis = verzeichnis / "commondir"
    if not hinweis.is_file():
        return verzeichnis
    try:
        return (verzeichnis / hinweis.read_text(encoding="utf-8").strip()).resolve()
    except OSError:
        return verzeichnis


def kopf_revision(root: Path) -> str | None:
    verzeichnis = search_config.git_verzeichnis(Path(root))
    if verzeichnis is None:
        return None
    try:
        kopf = (verzeichnis / "HEAD").read_text(encoding="utf-8", errors="replace").strip()
    except OSError:
        return None
    if kopf.startswith("ref:"):
        ref = kopf.split(":", 1)[1].strip()
        for basis in (verzeichnis, _gemeinsam(verzeichnis)):
            locker = basis / ref
            if locker.is_file():
                return locker.read_text(encoding="utf-8", errors="replace").strip() or None
            gepackt = basis / "packed-refs"
            if gepackt.is_file():
                for zeile in gepackt.read_text(encoding="utf-8", errors="replace").splitlines():
                    if not zeile or zeile.startswith(("#", "^")):
                        continue
                    teile = zeile.split(" ", 1)
                    if len(teile) == 2 and teile[1].strip() == ref:
                        return teile[0].strip()
        return None
    return kopf if re.fullmatch(r"[0-9a-f]{40}", kopf) else None


def self_test() -> None:
    assert pruefe_relativ("a/b.c") == "a/b.c"
    assert pruefe_relativ("./a//b.c") == "a/b.c"
    for schlecht in ("/etc/passwd", "../x", "C:/x", "a\\b", "a/../b", "~/x", "", "a/"):
        try:
            pruefe_relativ(schlecht)
        except PfadFehler:
            continue
        raise AssertionError(f"nicht blockiert: {schlecht!r}")
    assert LEER_HASH == hashlib.sha256(b"").hexdigest()
    print("patch_paths: Selbsttest bestanden")


if __name__ == "__main__":
    self_test()
