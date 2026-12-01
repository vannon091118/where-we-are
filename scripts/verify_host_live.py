#!/usr/bin/env python3
"""Wächter für den interaktiven Host: läuft er länger als der Testrahmen, und
entsteht dabei keine Belegdatei? Acht Sekunden Fenster: der 50-Frame-Deckel
endet nach unter einer Sekunde, ein langsamer Start verfälscht das Ergebnis
nicht. Verglichen wird das ganze Verzeichnis docs/09-planning/bilder/, damit
der Lauf auf frischem Baum ohne vorab erzeugten Beleg funktioniert.
"""
from __future__ import annotations

import hashlib
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
HOST = ROOT / "host" / "build" / "where-we-are-host.exe"
BILDER = ROOT / "docs" / "09-planning" / "bilder"
SEKUNDEN = 8


def digest(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def stand() -> dict[str, str]:
    return {p.name: digest(p) for p in sorted(BILDER.iterdir()) if p.is_file()}


def main() -> int:
    if not HOST.exists():
        print(f"BLOCK: Host fehlt: {HOST} (make -C host)")
        return 2
    vorher = stand()
    prozess = subprocess.Popen([str(HOST), "--world-live"], cwd=ROOT,
                               stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    try:
        rc = prozess.wait(timeout=SEKUNDEN)
    except subprocess.TimeoutExpired:
        rc = None
    finally:
        if prozess.poll() is None:
            prozess.kill()
            prozess.wait(timeout=10)
    nachher = stand()
    fehler = []
    if rc is not None:
        fehler.append(f"--world-live endete vorzeitig mit Exit {rc}")
    neu = sorted(set(nachher) - set(vorher))
    anders = sorted(n for n in set(nachher) & set(vorher) if nachher[n] != vorher[n])
    if neu:
        fehler.append("neue Belege: " + ", ".join(neu))
    if anders:
        fehler.append("geaenderte Belege: " + ", ".join(anders))
    for text in fehler:
        print(f"BLOCK: {text}")
    if fehler:
        print("HOST-LIVE FAIL")
        return 1
    print(f"HOST-LIVE PASS ({SEKUNDEN} s ohne Abbruch, kein Beleg geschrieben)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
