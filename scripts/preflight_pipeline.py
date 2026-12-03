#!/usr/bin/env python3
"""Pipeline-Signal: `Last run` ist eine Zahl, faellt nie zurueck, luegt nicht.

Die Laufdaten sind lokal und gitignored; in einem frischen Klon gibt es kein
Archiv. Deshalb prueft diese Stufe nur, was ohne Laufdaten entscheidbar ist:
die Zeile in `AGENTS.md`, ihr Rueckwaerts-Lauf gegen HEAD und die Ordnung im
vorhandenen Archiv. Fehlende Laufdaten sind kein Fehler, ein Widerspruch ist
einer.
"""
from __future__ import annotations

import re
import subprocess
import sys
from pathlib import Path

LAST_RUN = re.compile(r"^Last run:\s*(\d+)\s*$", re.M)
ARCHIV = ".agents_factory/agent_result/jobs"


def _git(root: Path, *args: str) -> str | None:
    try:
        lauf = subprocess.run(["git", *args], cwd=root, capture_output=True, text=True)
    except OSError:
        return None
    return lauf.stdout if lauf.returncode == 0 else None


def last_run(text: str | None) -> int | None:
    treffer = LAST_RUN.search(text or "")
    return int(treffer.group(1)) if treffer else None


def archiv_ids(root: Path) -> list[int]:
    basis = root / ARCHIV
    if not basis.is_dir():
        return []
    return sorted(
        int(pfad.name) for pfad in basis.iterdir() if pfad.is_dir() and pfad.name.isdigit()
    )


def pruefe(neu: int | None, alt: int | None, archiv: list[int], offen: bool) -> list[str]:
    blocks: list[str] = []
    if neu is None:
        return ["AGENTS.md ohne gueltige 'Last run: <n>'-Zeile"]
    if alt is not None and neu < alt:
        blocks.append(f"Last run rueckwaerts: {alt} -> {neu}")
    if offen and alt is not None and neu != alt:
        blocks.append("Last run geaendert bei offenem Checkpoint (Status.1)")
    if archiv and neu < max(archiv):
        blocks.append(f"Last run {neu} aelter als archivierter Run {max(archiv)}")
    return blocks


def run(root: Path, contents: dict[str, str], blocking: list[str], changes: dict[str, str]) -> None:
    text = contents.get("AGENTS.md")
    if text is None:
        blocking.append("AGENTS.md fehlt: Last run nicht pruefbar")
        return
    neu = last_run(text)
    alt = None
    if (root / ".git").exists():
        kopf = _git(root, "show", "HEAD:AGENTS.md")
        alt = last_run(kopf) if kopf else None
    blocking.extend(pruefe(neu, alt, archiv_ids(root), (root / "Status.1").exists()))


def self_test() -> None:
    assert last_run("Last run: 78\n") == 78
    assert last_run("Last run: keine Zahl\n") is None
    assert last_run(None) is None
    assert pruefe(78, 77, [], False) == []
    assert any("rueckwaerts" in item for item in pruefe(70, 78, [], False))
    assert any("offenem Checkpoint" in item for item in pruefe(79, 78, [], True))
    assert any("aelter als archivierter" in item for item in pruefe(70, None, [78], False))
    assert pruefe(78, None, [78], False) == []
    assert pruefe(None, 78, [], False)
    print("preflight_pipeline: Selbsttest bestanden")


if __name__ == "__main__":
    if "--self-test" in sys.argv:
        self_test()
        raise SystemExit(0)
    print("Aufruf: python scripts/preflight_pipeline.py --self-test")
    raise SystemExit(2)
