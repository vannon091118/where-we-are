#!/usr/bin/env python3
"""Pfade, Ausschluesse und Datenbankort der lokalen Patch-Suche.

Die Dateiauswahl kommt ausschliesslich aus dem vorhandenen Preflight
(`scripts/preflight_files.py` plus `config/preflight.json`). Hier steht
bewusst keine zweite Ausschlussliste.
"""
from __future__ import annotations

import json
import sys
from pathlib import Path
from typing import Any

SCRIPTS = Path(__file__).resolve().parents[1]
if str(SCRIPTS) not in sys.path:
    sys.path.insert(0, str(SCRIPTS))

import preflight_files

INDEX_ROOTS = (
    "simcore",
    "cpp-core",
    "host",
    "preview",
    "scripts",
    "content",
    "config",
    "docs",
)
PRAEFIXE = tuple(f"{name}/" for name in INDEX_ROOTS)
DB_RELATIVE = Path("patch-search") / "index.sqlite3"


class SuchFehler(Exception):
    """Abbruch mit klarer Meldung statt stiller Falschantwort."""


def lade_konfiguration(root: Path) -> dict[str, Any]:
    pfad = root / "config" / "preflight.json"
    try:
        return json.loads(pfad.read_text(encoding="utf-8"))
    except (OSError, UnicodeDecodeError, json.JSONDecodeError) as exc:
        raise SuchFehler(f"Preflight-Konfiguration unlesbar: {pfad} ({exc})") from exc


def git_verzeichnis(root: Path) -> Path | None:
    marker = root / ".git"
    if marker.is_dir():
        return marker
    if marker.is_file():
        try:
            inhalt = marker.read_text(encoding="utf-8", errors="replace")
        except OSError:
            return None
        for zeile in inhalt.splitlines():
            if zeile.startswith("gitdir:"):
                ziel = Path(zeile.split(":", 1)[1].strip())
                return ziel if ziel.is_absolute() else (root / ziel).resolve()
    return None


def datenbank_pfad(root: Path) -> Path:
    verzeichnis = git_verzeichnis(root)
    if verzeichnis is None:
        raise SuchFehler(
            "Kein Git-Verzeichnis gefunden; der Index gehoert nach .git/patch-search/."
        )
    return verzeichnis / DB_RELATIVE


def ist_im_bereich(rel: str) -> bool:
    return rel.startswith(PRAEFIXE)


def sammle_pfade(root: Path, konfiguration: dict[str, Any]) -> list[tuple[str, Path]]:
    dateien = preflight_files.collect_files(root, konfiguration)
    return [(rel, pfad) for rel, pfad in dateien if ist_im_bereich(rel)]


def self_test() -> None:
    assert ist_im_bereich("simcore/src/world.c")
    assert ist_im_bereich("docs/INDEX.md")
    assert not ist_im_bereich("legacy/alt.c")
    assert not ist_im_bereich("Makefile")
    assert not ist_im_bereich("simcorex/a.c")
    print("search_config: Selbsttest bestanden")


if __name__ == "__main__":
    self_test()
