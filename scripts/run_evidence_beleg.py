#!/usr/bin/env python3
"""Setzt die Belegzahlen in config/run-evidence.json aus der Messung ein."""
from __future__ import annotations

import re
import subprocess
import sys
from datetime import date
from pathlib import Path

import preflight_loc

PATCHER = "scripts/patcher"
LISTE = "config/bundle-reste.txt"


def _codezeilen(pfad: Path) -> int:
    return preflight_loc.measure_text(pfad.name, pfad.read_text(encoding="utf-8")).code


def messe(root: Path, changes: dict[str, str]) -> dict[str, int | str] | None:
    paket = root / PATCHER
    try:
        quellen, bundle, generator = (_codezeilen(paket / name) for name in
                                      ("bundle_quellen.py", "patch_bundle.py", "bundle_reste.py"))
        lauf = subprocess.run([sys.executable, "scripts/patcher/patch_bundle_tests.py"], cwd=root,
                              capture_output=True, text=True)
        treffer = re.search(r"Ran (\d+) tests", lauf.stderr + lauf.stdout)
        if lauf.returncode != 0 or not treffer:
            zeilen = [z for z in lauf.stderr.splitlines() if z.strip()][-1:]
            print(f"BLOCK: Testsuite Exit {lauf.returncode}, keine Testzahl: {zeilen}")
            return None
        tests = int(treffer.group(1))
        eintraege = [zeile.strip() for zeile in (root / LISTE).read_text(encoding="utf-8").splitlines() if zeile.strip()]
    except OSError as exc:
        print(f"BLOCK: Messung nicht lesbar: {exc}")
        return None
    kopf = subprocess.run(["git", "-C", str(root), "rev-parse", "--short", "HEAD"],
                          capture_output=True, text=True)
    return {
        "tests": tests, "quellen": quellen, "bundle": bundle, "generator": generator,
        "summe": quellen + bundle, "liste": len(eintraege),
        "head": kopf.stdout.strip() or "unbekannt", "pfade": len(changes),
        "agents": sum(1 for wert in eintraege if wert.startswith(".agents_factory/")),
        "build": sum(1 for wert in eintraege if wert.startswith("cpp-core/build/")),
        "assets": sum(1 for wert in eintraege if wert.startswith("build/assets/")),
        "artefakte": sum(1 for wert in eintraege if wert.startswith("artifacts/")),
        "skripte": sum(1 for wert in eintraege if wert.startswith("scripts/")),
    }


def einsetzen(text: str, f: dict[str, int | str]) -> tuple[str, list[str]]:
    fehler: list[str] = []
    muster = (
        (r"Regression patch_bundle_tests \d+/\d+", f"Regression patch_bundle_tests {f['tests']}/{f['tests']}"),
        (r"bundle_quellen\.py: \d+ Code-Zeilen", f"bundle_quellen.py: {f['quellen']} Code-Zeilen"),
        (r"patch_bundle\.py: \d+ Code-Zeilen", f"patch_bundle.py: {f['bundle']} Code-Zeilen"),
        (r"zusammen \d+(?: \(\d+ \+ \d+\))?, also deutlich unter 260",
         f"zusammen {f['summe']} ({f['quellen']} + {f['bundle']}), also deutlich unter 260"),
        (r"und \d+ Skriptpfade unter scripts/", f"und {f['skripte']} Skriptpfade unter scripts/"),
        (r"der Generator \S+ hat \d+ Code-Zeilen und zaehlt nicht zur Prueflogik",
         f"der Generator {PATCHER}/bundle_reste.py hat {f['generator']} Code-Zeilen und zaehlt nicht zur Prueflogik"),
        (r"\(\d+ Pfade, erzeugt aus dem realen Baum(?:: [^)]*)?\), und \d+ Skriptpfade unter scripts/",
         f"({f['liste']} Pfade, erzeugt aus dem realen Baum: {f['agents']} in .agents_factory/, "
         f"{f['build']} in cpp-core/build/, {f['assets']} in build/assets/, {f['artefakte']} in artifacts/), "
         f"und {f['skripte']} Skriptpfade unter scripts/"),
        (r"(?:Gemessen auf dem Arbeitsstand ueber HEAD|Messstand \S+ mit \d+ gestagten Pfaden, gemessen am [0-9-]+ auf dem Arbeitsstand ueber HEAD) [0-9a-f]{7,40}",
         f"Messstand {f['head']} mit {f['pfade']} gestagten Pfaden, gemessen am {date.today().isoformat()} "
         f"auf dem Arbeitsstand ueber HEAD {f['head']}"),
    )
    for suche, ersatz in muster:
        text, treffer = re.subn(suche, ersatz, text)
        if treffer != 1:
            fehler.append(f"Belegmuster {'fehlt' if not treffer else 'mehrdeutig'}: {suche}")
    einmal = text
    for suche, ersatz in muster:
        einmal = re.sub(suche, ersatz, einmal)
    if einmal != text:
        fehler.append("Belegmuster nicht idempotent: zweiter Lauf aendert den Text")
    return text, fehler
