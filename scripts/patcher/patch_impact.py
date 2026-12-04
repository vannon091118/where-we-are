#!/usr/bin/env python3
"""Impact Mapping: welche Pruefungen ein geaenderter Pfad ausloest."""
from __future__ import annotations

import json
import re
import sys
from pathlib import Path

HIER = str(Path(__file__).resolve().parent)
if HIER not in sys.path:
    sys.path.insert(0, HIER)

import patch_io

KONFIG = "config/patch-contracts.json"


def _regex(muster: str) -> re.Pattern[str]:
    i = 0
    aus = ""
    while i < len(muster):
        if muster.startswith("**/", i):
            aus += "(?:.*/)?"
            i += 3
        elif muster.startswith("**", i):
            aus += ".*"
            i += 2
        elif muster[i] == "*":
            aus += "[^/]*"
            i += 1
        elif muster[i] == "?":
            aus += "[^/]"
            i += 1
        else:
            aus += re.escape(muster[i])
            i += 1
    return re.compile("^" + aus + "$")


def lade(root: Path) -> dict:
    pfad = Path(root) / KONFIG
    if not pfad.is_file():
        raise SystemExit(f"BLOCK: {KONFIG} fehlt")
    daten = json.loads(pfad.read_text(encoding="utf-8"))
    if daten.get("schemaVersion") != 1:
        raise SystemExit("BLOCK: patch-contracts.json hat unbekannte Schema-Version")
    return daten


def _regeln(root: Path) -> list[dict]:
    daten = lade(root)
    ergebnis = []
    for regel in daten.get("regeln", []):
        ergebnis.append({**regel, "regex": [_regex(m) for m in regel["muster"]]})
    return ergebnis


def bewerte(root: Path, pfade: list[str]) -> dict:
    vertraege: set[str] = set()
    pruefungen: set[str] = set()
    unbekannt: list[str] = []
    regeln = _regeln(root)
    for pfad in sorted(set(pfade)):
        treffer = [r for r in regeln if any(x.match(pfad) for x in r["regex"])]
        if not treffer:
            unbekannt.append(pfad)
            continue
        for regel in treffer:
            vertraege.update(regel.get("vertraege", []))
            pruefungen.update(regel.get("pruefungen", []))
    if unbekannt:
        vertraege.add("unbekannt")
        pruefungen.add("impact_unbekannt")
    return {
        "contracts": sorted(vertraege),
        "required": sorted(pruefungen),
        "unmatched": unbekannt,
    }


def report(root: Path, pfade: list[str]) -> dict:
    ergebnis = bewerte(root, pfade)
    ergebnis["config"] = KONFIG
    if ergebnis["unmatched"]:
        ergebnis["errors"] = [
            patch_io.fehler("impact_unknown", f"kein Impact-Muster fuer: {pfad}", pfad)
            for pfad in ergebnis["unmatched"]
        ]
    else:
        ergebnis["errors"] = []
    return ergebnis


def main(argv: list[str] | None = None) -> int:
    argv = sys.argv[1:] if argv is None else argv
    pfade = argv[0].split(",") if argv else []
    root = Path(argv[1] if len(argv) > 1 else ".").resolve()
    ergebnis = report(root, [p for p in pfade if p])
    print(json.dumps(ergebnis, ensure_ascii=False, indent=2))
    return 1 if ergebnis["errors"] else 0


def self_test() -> None:
    assert _regex("scripts/**").match("scripts/a/b.py")
    assert _regex("simcore/**/*.c").match("simcore/src/x.c")
    assert not _regex("docs/**").match("simcore/x.c")


if __name__ == "__main__":
    self_test()
    sys.exit(main())
