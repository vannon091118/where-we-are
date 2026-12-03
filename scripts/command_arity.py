"""Erzeugt preview/lib/command-arity.js aus config/command-arity.json."""
from __future__ import annotations

import json
import sys
from pathlib import Path

QUELLE = Path("config") / "command-arity.json"
ZIEL = Path("preview") / "lib" / "command-arity.js"
ROOT = Path(__file__).resolve().parent.parent


def erzeuge(root: Path) -> str:
    daten = json.loads((root / QUELLE).read_text(encoding="utf-8"))
    ops = {str(name): [int(gr[0]), int(gr[1])] for name, gr in daten["ops"].items()}
    return (
        "/* Erzeugt aus config/command-arity.json; nicht von Hand aendern. */\n"
        f"export const ARITY = {json.dumps(ops, ensure_ascii=False)};\n"
        f"export const MAX_TICK = {int(daten['maxTick'])};\n"
        f"export const MAX_COMMANDS = {int(daten['maxCommands'])};\n"
    )


def pruefe(root: Path) -> list[str]:
    try:
        ist = (root / ZIEL).read_text(encoding="utf-8")
    except OSError:
        return ["Client-Vertrag fehlt: preview/lib/command-arity.js"]
    return [] if ist == erzeuge(root) else ["Client-Vertrag veraltet: python3 scripts/command_arity.py"]


def selbsttest() -> None:
    import tempfile

    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        (root / "config").mkdir()
        (root / "config" / "command-arity.json").write_text(
            '{"maxCommands": 3, "maxTick": 9, "ops": {"tick": [1, 1]}}', encoding="utf-8")
        (root / ZIEL).parent.mkdir(parents=True)
        (root / ZIEL).write_text(erzeuge(root), encoding="utf-8")
        assert not pruefe(root)
        (root / ZIEL).write_text(erzeuge(root) + "\n// drift\n", encoding="utf-8")
        assert pruefe(root)


def main() -> int:
    (ROOT / ZIEL).write_text(erzeuge(ROOT), encoding="utf-8")
    print("CLIENT-VERTRAG geschrieben")
    return 0


if __name__ == "__main__":
    sys.exit(main())
