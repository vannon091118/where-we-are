#!/usr/bin/env python3
"""Werkbank-Pruefung: Syntax, JSON, Rollen und Jobvorlagen der Runtime.

Die Runtime liegt in `.agents_factory` und ist aus dem Dateiscan des
Preflights ausgenommen. Diese Stufe schliesst die Luecke: sie prueft die
Runtime mit derselben Haerte wie den Spielcode, ohne ihre Dateien in die
LOC-Budgets zu ziehen.
"""
from __future__ import annotations

import json
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

BASE = ".agents_factory"
AUSGENOMMEN = {"agent_result", "inbox", "keys", "state", "node_modules"}
ROLLEN_CHECK = ".agents_factory/ci/rollen-check.mjs"
WERKBANK_TEST = "tools/werkbank-test.mjs"
BOARD_GATE = ".agents_factory/ci/board-gate.mjs"


def _dateien(root: Path, endung: str) -> list[Path]:
    basis = root / BASE
    if not basis.is_dir():
        return []
    return sorted(
        pfad
        for pfad in basis.rglob(f"*{endung}")
        if pfad.is_file() and not any(teil in AUSGENOMMEN for teil in pfad.parts)
    )


def rollen_registry(root: Path, blocking: list[str]) -> None:
    # Eine Quelle: die Rollenkoepfe in roles/*.txt. Fehlt node oder die Datei,
    # ist das eine Blockade und kein stilles Ueberspringen.
    datei = root / ROLLEN_CHECK
    node = shutil.which("node")
    if not datei.is_file():
        blocking.append(f"Werkbank: {ROLLEN_CHECK} fehlt, Rollenpruefung nicht moeglich")
        return
    if node is None:
        blocking.append("Werkbank: node fehlt, Rollenpruefung nicht moeglich")
        return
    lauf = subprocess.run([node, str(datei)], cwd=root, capture_output=True, text=True)
    if lauf.returncode != 0:
        zeilen = [z for z in (lauf.stdout + lauf.stderr).splitlines() if z.strip()]
        blocking.extend(f"Werkbank-Rollen: {z}" for z in zeilen[:8])


def werkbank_ausgabe(root: Path, blocking: list[str]) -> None:
    # Die Werkbank-Ausgabe ist ein echter Testfall, kein behaupteter Vergleich:
    # fester Zustand, Byte-Vergleich gegen die Golden-Datei, Einstieg zweimal.
    datei = root / WERKBANK_TEST
    node = shutil.which("node")
    if not datei.is_file():
        blocking.append(f"Werkbank: {WERKBANK_TEST} fehlt, Ausgabepruefung nicht moeglich")
        return
    if node is None:
        blocking.append("Werkbank: node fehlt, Ausgabepruefung nicht moeglich")
        return
    lauf = subprocess.run([node, str(datei)], cwd=root, capture_output=True, text=True)
    if lauf.returncode != 0:
        zeilen = [z for z in (lauf.stdout + lauf.stderr).splitlines() if z.strip()]
        blocking.extend(f"Werkbank-Ausgabe: {z}" for z in zeilen[:8])


def board_grenze(root: Path, blocking: list[str]) -> None:
    # Die Grenze "kein Start ohne geclaimte Aufgabe" ist nur echt, wenn sie
    # selbst geprueft wird; der Selbsttest faellt ohne Board-Task und bei QUEUED.
    datei = root / BOARD_GATE
    node = shutil.which("node")
    if not datei.is_file():
        blocking.append(f"Werkbank: {BOARD_GATE} fehlt, Board-Grenze nicht pruefbar")
        return
    if node is None:
        blocking.append("Werkbank: node fehlt, Board-Grenze nicht pruefbar")
        return
    lauf = subprocess.run([node, str(datei), "--self-test"], cwd=root, capture_output=True, text=True)
    if lauf.returncode != 0:
        zeilen = [z for z in (lauf.stdout + lauf.stderr).splitlines() if z.strip()]
        blocking.extend(f"Werkbank-Board: {z}" for z in zeilen[:8])


def rollen_und_jobs(root: Path) -> tuple[set[str], set[str]]:
    rollen = {pfad.stem for pfad in (root / BASE / "roles").glob("*.txt")}
    jobs = {pfad.stem for pfad in (root / BASE / "jobs").glob("*.json")}
    return rollen, jobs


def pruefe_rollen(rollen: set[str], jobs: set[str]) -> list[str]:
    blocks: list[str] = []
    for name in sorted(jobs - rollen):
        blocks.append(f"Jobvorlage ohne Rolle: {BASE}/jobs/{name}.json")
    for name in sorted(rollen - jobs):
        blocks.append(f"Rolle ohne Jobvorlage: {BASE}/roles/{name}.txt")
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
    blocking.extend(pruefe_rollen(rollen, jobs))
    rollen_registry(root, blocking)
    werkbank_ausgabe(root, blocking)
    board_grenze(root, blocking)


def self_test() -> None:
    assert pruefe_rollen({"a"}, {"a"}) == []
    assert any("Jobvorlage ohne Rolle" in item for item in pruefe_rollen({"a"}, {"a", "b"}))
    assert any("Rolle ohne Jobvorlage" in item for item in pruefe_rollen({"a", "b"}, {"a"}))
    with tempfile.TemporaryDirectory() as tmp:
        leer: list[str] = []
        rollen_registry(Path(tmp), leer)
        assert any("fehlt" in item for item in leer), leer
        werkbank_ausgabe(Path(tmp), leer)
        assert any("fehlt" in item for item in leer), leer
        board_grenze(Path(tmp), leer)
        assert any("Board-Grenze" in item for item in leer), leer
    print("preflight_werkbank: Selbsttest bestanden")


if __name__ == "__main__":
    if "--self-test" in sys.argv:
        self_test()
        raise SystemExit(0)
    print("Aufruf: python scripts/preflight_werkbank.py --self-test")
    raise SystemExit(2)
