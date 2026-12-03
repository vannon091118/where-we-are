#!/usr/bin/env python3
from __future__ import annotations

import hashlib
import json
import os
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

HIER = Path(__file__).resolve().parent
sys.path.insert(0, str(HIER))

import patch_check
import patch_validators as v

EINTRAG = {
    "format": "where-we-are.patch", "schema_version": 1, "id": "test-patch",
    "task": "Testlauf der Patch-Pruefung", "base_revision": "", "created": {"at": "2026-12-03T00:00:00Z",
    "by": "test", "tool": "test"}, "contracts": [], "checks": [], "operations": [],
}


def sha(daten: bytes) -> str:
    return hashlib.sha256(daten).hexdigest()


def diff(rel: str, alt: bytes, neu: bytes) -> str:
    import difflib
    return "".join(difflib.unified_diff(alt.decode().splitlines(True), neu.decode().splitlines(True),
                                        fromfile=f"a/{rel}", tofile=f"b/{rel}", n=3))


class CheckTest(unittest.TestCase):
    def setUp(self) -> None:
        self._tmp = tempfile.TemporaryDirectory()
        self.root = Path(self._tmp.name)
        (self.root / "config").mkdir()
        (self.root / "config" / "patch-contracts.json").write_text(json.dumps({
            "schemaVersion": 1,
            "regeln": [{"id": "scripts", "muster": ["scripts/**"], "vertraege": ["tooling"],
                        "pruefungen": ["validators"]},
                       {"id": "daten", "muster": ["daten/**"], "vertraege": ["daten"],
                        "pruefungen": ["validators"]}],
        }), encoding="utf-8")
        (self.root / "daten").mkdir()
        (self.root / "scripts").mkdir()
        self.alt = b'{"a": 1}\n'
        self.neu = b'{"a": 2}\n'
        (self.root / "daten" / "x.json").write_bytes(self.alt)
        subprocess.run(["git", "init", "-q"], cwd=self.root, check=True)
        subprocess.run(["git", "add", "-A"], cwd=self.root, check=True)
        subprocess.run(["git", "-c", "user.name=T", "-c", "user.email=t@example.com",
                        "commit", "-qm", "basis"], cwd=self.root, check=True)
        self.head = subprocess.run(["git", "rev-parse", "HEAD"], cwd=self.root,
                                   capture_output=True, text=True, check=True).stdout.strip()

    def tearDown(self) -> None:
        self._tmp.cleanup()

    def _patch(self, op: str = "MODIFY", pfad: str = "daten/x.json", neu: bytes | None = None) -> Path:
        neu = self.neu if neu is None else neu
        daten = dict(EINTRAG)
        daten["base_revision"] = self.head
        daten["operations"] = [{"op": op, "path": pfad, "base_sha256": sha(self.alt),
                                "diff": diff(pfad, self.alt, neu)}]
        ziel = self.root / "patch.json"
        ziel.write_text(json.dumps(daten), encoding="utf-8")
        return ziel

    def _stand(self) -> dict:
        return {p.relative_to(self.root).as_posix(): hashlib.sha256(p.read_bytes()).hexdigest()
                for p in self.root.rglob("*")
                if p.is_file() and ".git" not in p.parts and p.name != "patch.json"}

    def test_gueltiger_patch(self) -> None:
        vorher = self._stand()
        bericht = patch_check.run("static", self.root, self._patch())
        self.assertEqual(bericht["status"], patch_check.PASS, bericht["errors"])
        self.assertTrue(bericht["apply_allowed"])
        self.assertEqual(self._stand(), vorher)

    def test_diff_passt_nicht(self) -> None:
        daten = json.loads(self._patch().read_text(encoding="utf-8"))
        daten["operations"][0]["diff"] = daten["operations"][0]["diff"].replace('-{"a": 1}', '-{"a": 9}')
        self.root.joinpath("patch.json").write_text(json.dumps(daten), encoding="utf-8")
        bericht = patch_check.run("static", self.root, self.root / "patch.json")
        self.assertEqual(bericht["status"], patch_check.BLOCK)
        self.assertEqual(bericht["errors"][0]["code"], "diff_mismatch")

    def test_basis_falsch(self) -> None:
        daten = json.loads(self._patch().read_text(encoding="utf-8"))
        daten["base_revision"] = "0" * 40
        self.root.joinpath("patch.json").write_text(json.dumps(daten), encoding="utf-8")
        bericht = patch_check.run("static", self.root, self.root / "patch.json")
        self.assertEqual(bericht["status"], patch_check.BLOCK)
        self.assertEqual(bericht["errors"][0]["code"], "base_revision_mismatch")

    def test_pfadausbruch(self) -> None:
        daten = json.loads(self._patch().read_text(encoding="utf-8"))
        daten["operations"][0]["path"] = "../ausbruch.json"
        self.root.joinpath("patch.json").write_text(json.dumps(daten), encoding="utf-8")
        bericht = patch_check.run("static", self.root, self.root / "patch.json")
        self.assertEqual(bericht["status"], patch_check.BLOCK)
        self.assertEqual(bericht["errors"][0]["code"], "unsafe_path")

    def test_c_ohne_nativ(self) -> None:
        (self.root / "scripts" / "a.c").write_text("int a;\n", encoding="utf-8")
        daten = dict(EINTRAG)
        daten["base_revision"] = self.head
        daten["operations"] = [{"op": "CREATE", "path": "scripts/b.c", "base_sha256": sha(b""),
                                "diff": diff("scripts/b.c", b"", b"int b;\n")}]
        self.root.joinpath("patch.json").write_text(json.dumps(daten), encoding="utf-8")
        bericht = patch_check.run("static", self.root, self.root / "patch.json")
        self.assertEqual(bericht["status"], patch_check.NATIVE)
        self.assertFalse(bericht["apply_allowed"])
        self.assertEqual(bericht["validators"][0]["status"], v.NATIVE)

    def test_unc_pfad(self) -> None:
        daten = json.loads(self._patch().read_text(encoding="utf-8"))
        daten["operations"][0]["path"] = r"\\server\share\x.json"
        self.root.joinpath("patch.json").write_text(json.dumps(daten), encoding="utf-8")
        bericht = patch_check.run("static", self.root, self.root / "patch.json")
        self.assertEqual(bericht["status"], patch_check.BLOCK)
        self.assertEqual(bericht["errors"][0]["code"], "unsafe_path")

    def test_symlink_ziel(self) -> None:
        os.symlink(self.root / "daten" / "x.json", self.root / "daten" / "link.json")
        daten = dict(EINTRAG)
        daten["base_revision"] = self.head
        daten["operations"] = [{"op": "MODIFY", "path": "daten/link.json",
                                "base_sha256": sha(self.alt),
                                "diff": diff("daten/link.json", self.alt, self.neu)}]
        self.root.joinpath("patch.json").write_text(json.dumps(daten), encoding="utf-8")
        bericht = patch_check.run("static", self.root, self.root / "patch.json")
        self.assertEqual(bericht["status"], patch_check.BLOCK)
        self.assertEqual(bericht["errors"][0]["code"], "symlink")

    def test_nativ_ohne_werkzeug(self) -> None:
        with mock.patch.object(patch_check.shutil, "which", return_value=None):
            ergebnis = patch_check._nativ(self.root, {"operations": []})
        self.assertEqual(ergebnis["status"], patch_check.TOOL)

    def test_nativ_sandkasten_apply_scheitert(self) -> None:
        def werkzeug(name: str) -> str:
            return "/usr/bin/make" if name == "make" else "/usr/bin/cc"
        with mock.patch.object(patch_check.shutil, "which", side_effect=werkzeug):
            with mock.patch.object(patch_check.patch_tx, "wende_an",
                                   return_value={"status": "rejected", "errors": [{"code": "base_mismatch"}]}):
                ergebnis = patch_check._nativ(self.root, {"operations": []})
        self.assertEqual(ergebnis["status"], patch_check.BLOCK)
        self.assertEqual(ergebnis["findings"][0]["code"], "sandbox_apply")

    def test_c_syntax_einzeln(self) -> None:
        cc = shutil.which("cc") or shutil.which("gcc")
        if not cc:
            self.skipTest("kein C-Compiler")
        (self.root / "daten" / "gut.c").write_text("int gut;\n", encoding="utf-8")
        (self.root / "daten" / "kaputt.c").write_text("int = ;\n", encoding="utf-8")
        self.assertEqual(patch_check._c_syntax(self.root, cc, ["daten/gut.c"])["status"], patch_check.PASS)
        self.assertEqual(patch_check._c_syntax(self.root, cc, ["daten/kaputt.c"])["status"], patch_check.BLOCK)

    def test_unbekannte_endung(self) -> None:
        (self.root / "daten" / "x.bin").write_bytes(b"\x00\x01")
        daten = dict(EINTRAG)
        daten["base_revision"] = self.head
        daten["operations"] = [{"op": "CREATE", "path": "daten/y.bin", "base_sha256": sha(b""),
                                "diff": diff("daten/y.bin", b"", b"abc")}]
        self.root.joinpath("patch.json").write_text(json.dumps(daten), encoding="utf-8")
        bericht = patch_check.run("static", self.root, self.root / "patch.json")
        self.assertEqual(bericht["status"], patch_check.UNSUP)
        self.assertEqual(patch_check.exit_code(bericht), 4)


if __name__ == "__main__":
    unittest.main(verbosity=2)
