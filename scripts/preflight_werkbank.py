#!/usr/bin/env python3
"""Werkbank-Pruefung: Syntax, JSON, Rollen und Jobvorlagen der Runtime.

Die Runtime liegt in `.agents_factory` und ist aus dem Dateiscan des
Preflights ausgenommen. Diese Stufe schliesst die Luecke: sie prueft die
Runtime mit derselben Haerte wie den Spielcode, ohne ihre Dateien in die
LOC-Budgets zu ziehen.
"""
from __future__ import annotations

import json
import re
import shutil
import subprocess
import sys
from pathlib import Path

BASE = ".agents_factory"
AUSGENOMMEN = {"agent_result", "inbox", "keys", "state", "node_modules"}
ROLLEN_BLOCK = re.compile(r"const ROLLEN = new Set\(\[(.*?)\]\)", re.S)
ROLLEN_WORT = re.compile(r"'([a-z0-9-]+)'")


def _dateien(root: Path, endung: str) -> list[Path]:
    basis = root / BASE
    if not basis.is_dir():
        return []
    return sorted(
        pfad
        for pfad in basis.rglob(f"*{endung}")
        if pfad.is_file() and not any(teil in AUSGENOMMEN for teil in pfad.parts)
    )


def rollen_aus_pipeline(text: str) -> set[str]:
    treffer = ROLLEN_BLOCK.search(text)
    return set(ROLLEN_WORT.findall(treffer.group(1))) if treffer else set()


def rollen_und_jobs(root: Path) -> tuple[set[str], set[str]]:
    rollen = {pfad.stem for pfad in (root / BASE / "roles").glob("*.txt")}
    jobs = {pfad.stem for pfad in (root / BASE / "jobs").glob("*.json")}
    return rollen, jobs


def pruefe_rollen(rollen: set[str], jobs: set[str], pipeline: set[str]) -> list[str]:
    blocks: list[str] = []
    for name in sorted(jobs - rollen):
        blocks.append(f"Jobvorlage ohne Rolle: {BASE}/jobs/{name}.json")
    for name in sorted(rollen - jobs):
        blocks.append(f"Rolle ohne Jobvorlage: {BASE}/roles/{name}.txt")
    if pipeline:
        for name in sorted(pipeline - rollen):
            blocks.append(f"Pipeline nennt unbekannte Rolle: {name}")
        for name in sorted(rollen - pipeline):
            blocks.append(f"Rolle fehlt in der Pipeline-Rollenliste: {name}")
    return blocks


def pruefe_json(root: Path, blocking: list[str]) -> None:
    for pfad in _dateien(root, ".json"):
        rel = pfad.relative_to(root).as_posix()
        try:
            json.loads(pfad.read_text(encoding="utf-8"))
        except (OSError, UnicodeDecodeError, json.JSONDecodeError) as exc:
            blocking.append(f"Werkbank-JSON unlesbar: {rel}: {exc}")


def pruefe_syntax(root: Path, blocking: list[str]) -> None:
    dateien = _dateien(root, ".mjs")
    if not dateien:
        return
    node = shutil.which("node")
    if node is None:
        blocking.append("Werkbank: node fehlt, Syntaxpruefung der Runtime nicht moeglich")
        return
    for pfad in dateien:
        rel = pfad.relative_to(root).as_posix()
        lauf = subprocess.run([node, "--check", str(pfad)], capture_output=True, text=True)
        if lauf.returncode != 0:
            blocking.append(f"Werkbank-Syntax: {rel}: {lauf.stderr.strip()}")


def run(root: Path, blocking: list[str]) -> None:
    if not (root / BASE).is_dir():
        return
    pruefe_json(root, blocking)
    pruefe_syntax(root, blocking)
    rollen, jobs = rollen_und_jobs(root)
    pipeline_datei = root / BASE / "ci" / "pipeline.mjs"
    pipeline: set[str] = set()
    if pipeline_datei.is_file():
        pipeline = rollen_aus_pipeline(pipeline_datei.read_text(encoding="utf-8"))
    else:
        blocking.append(f"Werkbank: {BASE}/ci/pipeline.mjs fehlt")
    blocking.extend(pruefe_rollen(rollen, jobs, pipeline))


def self_test() -> None:
    assert rollen_aus_pipeline("const ROLLEN = new Set(['a', 'b-c'])\n") == {"a", "b-c"}
    assert rollen_aus_pipeline("kein Block") == set()
    assert pruefe_rollen({"a"}, {"a"}, {"a"}) == []
    assert any("Jobvorlage ohne Rolle" in item for item in pruefe_rollen({"a"}, {"a", "b"}, {"a"}))
    assert any("Rolle ohne Jobvorlage" in item for item in pruefe_rollen({"a", "b"}, {"a"}, {"a"}))
    assert any("unbekannte Rolle" in item for item in pruefe_rollen({"a"}, {"a"}, {"a", "c"}))
    assert any("fehlt in der Pipeline" in item for item in pruefe_rollen({"a", "b"}, {"a", "b"}, {"a"}))
    print("preflight_werkbank: Selbsttest bestanden")


if __name__ == "__main__":
    if "--self-test" in sys.argv:
        self_test()
        raise SystemExit(0)
    print("Aufruf: python scripts/preflight_werkbank.py --self-test")
    raise SystemExit(2)
