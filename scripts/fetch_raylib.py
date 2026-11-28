#!/usr/bin/env python3
"""Raylib-Quelle anhand des Pins laden und nach build/vendor entpacken.

Der SHA-256 wird vor dem Entpacken geprüft. Ein abweichender Tarball ist ein
Buildfehler, kein stiller Download. Die Quelle ist Build-Material und bleibt
deshalb außerhalb von Git.
"""
from __future__ import annotations

import hashlib
import json
import shutil
import sys
import tarfile
import urllib.request
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
PIN = ROOT / "scripts" / "raylib-pin.json"


def main() -> int:
    pin = json.loads(PIN.read_text(encoding="utf-8"))
    target = ROOT / pin["directory"]
    archive = ROOT / "build" / f"raylib-{pin['version']}.tar.gz"
    archive.parent.mkdir(parents=True, exist_ok=True)

    if not archive.exists():
        print(f"Lade {pin['url']}")
        with urllib.request.urlopen(pin["url"], timeout=120) as response:
            archive.write_bytes(response.read())

    digest = hashlib.sha256(archive.read_bytes()).hexdigest()
    if digest != pin["sha256"]:
        print(f"BLOCK: SHA-256 weicht ab: {digest} != {pin['sha256']}")
        return 1

    if target.exists():
        shutil.rmtree(target)
    with tarfile.open(archive, "r:gz") as tar:
        tar.extractall(target.parent, filter="data")

    extracted = target.parent / f"raylib-{pin['version']}"
    if extracted != target:
        if target.exists():
            shutil.rmtree(target)
        extracted.rename(target)
    print(f"Raylib {pin['version']} bereit: {target}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
