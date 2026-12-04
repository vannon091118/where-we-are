#!/usr/bin/env python3
"""Gemeinsames Fundament der Patch-Tests: temporaeres Repo, Patchdateien, git.

Eigene Datei, damit Testmodule es teilen koennen, ohne sich gegenseitig zu
importieren; patch_bundle_tests.py steht an der Zeilenobergrenze.
"""
from __future__ import annotations

import json
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

HIER = Path(__file__).resolve().parent


def _schreibe(pfad: Path, daten: dict | list | str) -> None:
    pfad.parent.mkdir(parents=True, exist_ok=True)
    if isinstance(daten, str):
        pfad.write_text(daten, encoding="utf-8")
    else:
        pfad.write_text(json.dumps(daten, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")


def _nur_verfolgte_berichte(root: Path) -> None:
    """Die Kopie ist HEAD plus Vorlage, nicht der unfertige Arbeitsbaum.

    Ein Bericht, der noch nicht committet ist, gehoert nicht in die Kopie; sonst
    prueft die Buendelprobe einen Stand, den es in HEAD nicht gibt.
    """
    lauf = subprocess.run(["git", "-C", str(root), "ls-files", "-z", "--", "audit/"],
                          capture_output=True, text=True)
    if lauf.returncode != 0:
        return
    verfolgt = {z for z in lauf.stdout.split("\0") if z}
    ordner = root / "audit"
    if not ordner.is_dir():
        return
    for datei in sorted(ordner.rglob("*")):
        if datei.is_file() and datei.relative_to(root).as_posix() not in verfolgt:
            datei.unlink()


class Fixture(unittest.TestCase):
    basis = "a" * 40

    def setUp(self) -> None:
        self._tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self._tmp.cleanup)
        self.root_local = Path(self._tmp.name)
        self.git("init", "-q")
        self.git("config", "user.name", "Test")
        self.git("config", "user.email", "test@example.org")
        self.vertrag(self.basis)
        _schreibe(self.root_local / "config/evidence-map.json", {"bundle": {"basis": self.basis}})
        _schreibe(self.root_local / "docs/08-validation/patch-mirror.json", {"sourceRevision": self.basis})

    def git(self, *args: str) -> str:
        lauf = subprocess.run(["git", "-C", str(self.root_local), *args], capture_output=True, text=True)
        self.assertEqual(lauf.returncode, 0, lauf.stderr)
        return lauf.stdout

    def vertrag(self, basis: str, patches: list[str] | None = None) -> None:
        block: dict = {"basis": basis}
        if patches is not None:
            block["patches"] = patches
        _schreibe(self.root_local / "config/patch-contracts.json", {"bundle": block})

    def commit(self, text: str) -> None:
        self.git("add", "-A")
        self.git("commit", "-q", "-m", text)

    @classmethod
    def setUpClass(cls) -> None:
        cls.vorlage = Path(tempfile.mkdtemp(prefix="vorlage-"))
        subprocess.run(f"tar -cf - --exclude=.git --exclude=.wpatch-journal --exclude=__pycache__ --exclude=*.pyc . | tar -xf - -C {cls.vorlage}",
                       shell=True, cwd=HIER.parent.parent, check=True)

    @classmethod
    def tearDownClass(cls) -> None:
        shutil.rmtree(cls.vorlage, True)

    def kopie(self) -> Path:
        tmp = Path(tempfile.mkdtemp(prefix="kopie-"))
        self.addCleanup(shutil.rmtree, tmp, True)
        self.addCleanup(subprocess.run, ["git", "-C", str(HIER.parent.parent), "worktree", "remove", "--force", str(tmp / "w")])
        subprocess.run(["git", "-C", str(HIER.parent.parent), "worktree", "add", "-q", "--detach", str(tmp / "w"), "HEAD"], check=True)
        shutil.copytree(self.vorlage, tmp / "w", dirs_exist_ok=True)
        _nur_verfolgte_berichte(tmp / "w")
        return tmp / "w"

    def paket(self, name: str = "01-kern.wpatch.json", basis: str | None = None) -> Path:
        pfad = self.root_local / "config/patches" / name
        _schreibe(pfad, {"base_revision": basis or self.basis})
        return pfad
