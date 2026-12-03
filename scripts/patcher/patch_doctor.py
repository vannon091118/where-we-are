#!/usr/bin/env python3
"""Werkzeug- und Referenzzustand fuer den lokalen Patch-Workflow."""
from __future__ import annotations

import json
import shutil
import sys
from pathlib import Path

HIER = str(Path(__file__).resolve().parent)
SCRIPTS = str(Path(HIER).parent)
for eintrag in (HIER, SCRIPTS):
    if eintrag not in sys.path:
        sys.path.insert(0, eintrag)

import patch_impact
import patch_mirror
import patch_paths


def _werkzeuge() -> dict:
    return {
        "python": sys.version.split()[0],
        "make": shutil.which("make"),
        "cc": shutil.which("cc") or shutil.which("gcc"),
        "node": shutil.which("node"),
        "pwsh": shutil.which("pwsh") or shutil.which("powershell"),
        "pyyaml": _kann("yaml"),
    }


def _kann(modul: str) -> bool:
    try:
        __import__(modul)
        return True
    except ImportError:
        return False


def main(argv: list[str] | None = None) -> int:
    root = Path(argv[0] if argv else ".").resolve()
    werkzeuge = _werkzeuge()
    vertraege = Path(root) / patch_impact.KONFIG
    try:
        impact = "vorhanden" if vertraege.is_file() else "fehlt"
    except OSError:
        impact = "unlesbar"
    mirror = patch_mirror.pruefe(root)
    daten = {
        "root": str(root),
        "head": patch_paths.kopf_revision(root),
        "werkzeuge": werkzeuge,
        "impact": impact,
        "mirror": {"status": mirror["status"], "findings": mirror.get("findings", [])},
        "native_moeglich": bool(werkzeuge["make"] and werkzeuge["cc"]),
    }
    print(json.dumps(daten, ensure_ascii=False, indent=2))
    return 0 if impact == "vorhanden" and mirror["status"] != patch_mirror.INVALID else 1


if __name__ == "__main__":
    sys.exit(main())
