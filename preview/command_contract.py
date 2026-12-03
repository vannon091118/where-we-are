"""Befehlsvertrag: Argumentzahl und Grenzen aus config/command-arity.json.

Der Vertrag ist die einzige Quelle. Client und Server lesen dieselbe Datei; der
JS-Kettentest vergleicht beide Umsetzungen gegen sie.
"""
from __future__ import annotations

import json
from pathlib import Path

VERTRAG = Path(__file__).resolve().parent.parent / "config" / "command-arity.json"


def load() -> dict:
    with VERTRAG.open(encoding="utf-8") as handle:
        return json.load(handle)


DATEN = load()
OPS: dict[str, list[int]] = {str(op): [int(gr[0]), int(gr[1])] for op, gr in DATEN["ops"].items()}
MAX_COMMANDS = int(DATEN["maxCommands"])
MAX_TICK = int(DATEN["maxTick"])


def command_ok(text) -> bool:
    if not isinstance(text, str) or not text or text != text.strip():
        return False
    teile = text.split()
    if not teile or teile[0] not in OPS:
        return False
    op, args = teile[0], teile[1:]
    minimum, maximum = OPS[op]
    if not minimum <= len(args) <= maximum:
        return False
    if not all(arg.isascii() and arg.isdigit() for arg in args):
        return False
    if op == "tick" and not 1 <= int(args[0]) <= MAX_TICK:
        return False
    return True
