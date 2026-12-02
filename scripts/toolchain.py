#!/usr/bin/env python3
"""Gemeinsame Build-Toolchain-Erkennung für Preflight und Golden.

Reihenfolge nach R6: AGENT_BUILD_TOOLCHAIN, dann <repo>/tools/w64devkit/bin,
dann PATH. Ein gesetzter, aber ungueltiger Env-Wert blockt; er faellt nicht
still auf eine andere Toolchain zurueck.
"""
from __future__ import annotations

import os
import shutil
import subprocess
import tempfile
from pathlib import Path

MAKE_NAMEN = ("make", "make.exe")


def _ist_make(pfad: Path) -> bool:
    if not pfad.is_file():
        return False
    if os.name == "nt":
        return True
    return os.access(pfad, os.X_OK)


def finde_make(root: Path) -> tuple[str | None, str, list[str], str]:
    """Liefert (Pfad, Quelle, durchsuchte Orte, Fehler).

    Fehler ist "env", wenn AGENT_BUILD_TOOLCHAIN gesetzt ist, aber keinen
    brauchbaren make enthaelt. Dann bleiben Repo und PATH bewusst unversucht.
    """
    gesucht: list[str] = []
    env = os.environ.get("AGENT_BUILD_TOOLCHAIN", "").strip()
    if env:
        gesucht.append(f"AGENT_BUILD_TOOLCHAIN={env}")
        kandidat = Path(env)
        if _ist_make(kandidat):
            return str(kandidat), "AGENT_BUILD_TOOLCHAIN", gesucht, ""
        for name in MAKE_NAMEN:
            treffer = kandidat / name
            if _ist_make(treffer):
                return str(treffer), "AGENT_BUILD_TOOLCHAIN", gesucht, ""
        return None, "AGENT_BUILD_TOOLCHAIN", gesucht, "env"
    lokal = root / "tools" / "w64devkit" / "bin"
    gesucht.append(str(lokal))
    for name in MAKE_NAMEN:
        treffer = lokal / name
        if _ist_make(treffer):
            return str(treffer), "repo (tools/w64devkit/bin)", gesucht, ""
    gesucht.append("PATH")
    im_path = shutil.which("make")
    if im_path:
        return im_path, "PATH", gesucht, ""
    return None, "", gesucht, ""


def make_env(make_pfad: str) -> dict[str, str]:
    """Umgebung mit dem make-Verzeichnis vorne im PATH."""
    umgebung = dict(os.environ)
    umgebung["PATH"] = str(Path(make_pfad).parent) + os.pathsep + umgebung.get("PATH", "")
    return umgebung


def make_version(make_pfad: str) -> str:
    """Erste Zeile von make --version, oder warum sie fehlt."""
    try:
        lauf = subprocess.run([make_pfad, "--version"], capture_output=True, text=True)
    except OSError as exc:
        return f"nicht ermittelbar ({exc})"
    zeilen = (lauf.stdout or lauf.stderr).strip().splitlines()
    return zeilen[0].strip() if zeilen else "keine Versionszeile"


def self_test() -> None:
    """Prueft Vorrang, Env-Fehler und fehlende Toolchain ohne echten Build."""
    alt = os.environ.get("AGENT_BUILD_TOOLCHAIN")
    try:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            bin_dir = root / "tools" / "w64devkit" / "bin"
            bin_dir.mkdir(parents=True)
            fake = bin_dir / ("make.exe" if os.name == "nt" else "make")
            fake.write_text("", encoding="utf-8")
            if os.name != "nt":
                fake.chmod(0o755)
            os.environ.pop("AGENT_BUILD_TOOLCHAIN", None)
            pfad, quelle, _, fehler = finde_make(root)
            assert pfad == str(fake) and quelle.startswith("repo") and not fehler
            os.environ["AGENT_BUILD_TOOLCHAIN"] = str(root / "gibt-es-nicht")
            assert finde_make(root) == (
                None, "AGENT_BUILD_TOOLCHAIN", [f"AGENT_BUILD_TOOLCHAIN={root / 'gibt-es-nicht'}"], "env",
            )
            os.environ["AGENT_BUILD_TOOLCHAIN"] = str(bin_dir)
            assert finde_make(root)[1] == "AGENT_BUILD_TOOLCHAIN"
    finally:
        if alt is None:
            os.environ.pop("AGENT_BUILD_TOOLCHAIN", None)
        else:
            os.environ["AGENT_BUILD_TOOLCHAIN"] = alt
    print("toolchain: Selbsttest bestanden")


if __name__ == "__main__":
    self_test()
