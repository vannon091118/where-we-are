#!/usr/bin/env python3
from __future__ import annotations

import subprocess
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

HIER = Path(__file__).resolve().parent
sys.path.insert(0, str(HIER))

import patch_validators as v


class ValidatorTest(unittest.TestCase):
    def setUp(self) -> None:
        self._tmp = tempfile.TemporaryDirectory()
        self.root = Path(self._tmp.name)
        (self.root / "docs").mkdir()
        (self.root / "docs" / "ziel.md").write_text("# Ziel\n", encoding="utf-8")
        (self.root / "pkg").mkdir()
        (self.root / "pkg" / "__init__.py").write_text("", encoding="utf-8")
        self.hier = v.vorhandene_dateien(self.root)

    def tearDown(self) -> None:
        self._tmp.cleanup()

    def test_json(self) -> None:
        self.assertEqual(v.pruefe("a.json", b'{"a": 1}', self.root, self.hier)["status"], v.PASS)
        self.assertEqual(v.pruefe("a.json", b"{", self.root, self.hier)["status"], v.BLOCK)

    def test_python_syntax_und_import(self) -> None:
        ok = b"import pkg\nimport json\n"
        self.assertEqual(v.pruefe("scripts/a.py", ok, self.root, self.hier)["status"], v.PASS)
        self.assertEqual(v.pruefe("scripts/a.py", b"def x(:\n", self.root, self.hier)["status"], v.BLOCK)
        fehlt = v.pruefe("scripts/a.py", b"import pkg.fehlt\n", self.root, self.hier)
        self.assertEqual(fehlt["status"], v.BLOCK)
        self.assertIn("pkg.fehlt", fehlt["findings"][0]["message"])

    def test_markdown(self) -> None:
        gut = b"# Titel\n\n[Ziel](ziel.md)\n"
        self.assertEqual(v.pruefe("docs/a.md", gut, self.root, self.hier)["status"], v.PASS)
        kaputt = v.pruefe("docs/a.md", b"# T\n\n[Weg](fehlt.md)\n", self.root, self.hier)
        self.assertEqual(kaputt["status"], v.BLOCK)
        self.assertIn("fehlt.md", kaputt["findings"][0]["message"])
        self.assertEqual(v.pruefe("docs/a.md", b"kein Kopf\n", self.root, self.hier)["status"], v.BLOCK)

    def test_markdown_anker(self) -> None:
        gut = "# Titel\n\n[weiter](#titel)\n".encode()
        self.assertEqual(v.pruefe("docs/a.md", gut, self.root, self.hier)["status"], v.PASS)
        kaputt = v.pruefe("docs/a.md", b"# Titel\n\n[weg](#fehlt)\n", self.root, self.hier)
        self.assertEqual(kaputt["status"], v.BLOCK)
        self.assertEqual(kaputt["findings"][0]["code"], "markdown_anchor")
        fremd = v.pruefe("docs/a.md", b"# Titel\n\n[z](ziel.md#egal)\n", self.root, self.hier)
        self.assertEqual(fremd["status"], v.PASS)
        self.assertEqual(fremd["findings"][0]["code"], "anchor_unchecked")

    def test_bash(self) -> None:
        gut = v.pruefe("scripts/probe.sh", b"set -e\necho ok\n", self.root, self.hier)
        self.assertEqual(gut["status"], v.PASS)
        kaputt = v.pruefe("scripts/probe.sh", b"if [ -f x ]; then\n", self.root, self.hier)
        self.assertEqual(kaputt["status"], v.BLOCK)
        self.assertEqual(kaputt["findings"][0]["code"], "bash_syntax")

    def test_makefile(self) -> None:
        gut = v.pruefe("Makefile", b"all:\n\t@true\n", self.root, self.hier)
        self.assertEqual(gut["status"], v.PASS)
        kaputt = v.pruefe("Makefile", b"all\n\t@true\n", self.root, self.hier)
        self.assertEqual(kaputt["status"], v.BLOCK)
        ifdef = v.pruefe("Makefile", b"ifdef X\nall:\n\t@true\n", self.root, self.hier)
        self.assertEqual(ifdef["status"], v.BLOCK)

    def test_echte_makefiles(self) -> None:
        repo = Path(__file__).resolve().parents[2]
        for rel in ("Makefile", "cpp-core/Makefile", "host/Makefile"):
            befund = v.pruefe(rel, (repo / rel).read_bytes(), repo, set())
            self.assertEqual(befund["status"], v.PASS, f"{rel}: {befund['findings']}")

    def test_html(self) -> None:
        self.assertEqual(v.pruefe("a.html", b"<p>x</p>", self.root, self.hier)["status"], v.PASS)
        self.assertEqual(v.pruefe("a.html", b"<p><b>x</p>", self.root, self.hier)["status"], v.BLOCK)

    def test_javascript(self) -> None:
        ergebnis = v.pruefe("a.js", b"const x = 1;\n", self.root, self.hier)
        self.assertIn(ergebnis["status"], (v.PASS, v.TOOL))
        if ergebnis["status"] == v.PASS:
            self.assertEqual(v.pruefe("a.js", b"const = ;\n", self.root, self.hier)["status"], v.BLOCK)

    def test_c_und_werkzeuge(self) -> None:
        self.assertEqual(v.pruefe("simcore/x.c", b"int x;", self.root, self.hier)["status"], v.NATIVE)
        self.assertEqual(v.pruefe("simcore/x.c", b"int x;", self.root, self.hier, True)["status"], v.PASS)
        self.assertEqual(v.pruefe("a.yml", b"a: 1\n", self.root, self.hier)["status"], v.TOOL)
        self.assertEqual(v.pruefe("a.ps1", b"", self.root, self.hier)["status"], v.TOOL)
        self.assertEqual(v.pruefe("Makefile", b"all:\n", self.root, self.hier)["status"], v.PASS)
        self.assertEqual(v.pruefe("a.xyz", b"", self.root, self.hier)["status"], v.UNSUP)

    def test_pfad_ausbruch(self) -> None:
        for pfad in ("../evil.c", "/etc/passwd", "C:/x.py", "docs/../../evil.md"):
            ergebnis = v.pruefe(pfad, b"x", self.root, self.hier)
            self.assertEqual(ergebnis["status"], v.BLOCK, pfad)
            self.assertEqual(ergebnis["findings"][0]["code"], "path_escape", pfad)
        self.assertFalse((self.root.parent / "evil.c").exists())

    def test_binaerdaten(self) -> None:
        nul = v.pruefe("a.json", b'{"a":\x00}', self.root, self.hier)
        self.assertEqual(nul["status"], v.BLOCK)
        self.assertEqual(nul["findings"][0]["code"], "binary_content")
        utf = v.pruefe("a.json", b'{"a": "\xff"}', self.root, self.hier)
        self.assertEqual(utf["status"], v.BLOCK)
        self.assertEqual(utf["findings"][0]["code"], "encoding")
        self.assertEqual(v.pruefe("a.json", b'{"a":1}', self.root, self.hier)["status"], v.PASS)

    def test_zu_gross(self) -> None:
        grenze = v.MAX_BYTES
        self.assertEqual(v.pruefe("a.json", b" " * (grenze + 1), self.root, self.hier)["status"], v.BLOCK)
        self.assertEqual(v.pruefe("a.json", b" " * (grenze + 1), self.root, self.hier)["findings"][0]["code"],
                         "zu_gross")

    def test_werkzeug_fehlt(self) -> None:
        with mock.patch("patch_validators.shutil.which", return_value=None):
            self.assertEqual(v.pruefe("a.sh", b"echo ok\n", self.root, self.hier)["status"], v.TOOL)
            self.assertEqual(v.pruefe("Makefile", b"all:\n", self.root, self.hier)["status"], v.TOOL)
            self.assertEqual(v.pruefe("a.js", b"const x = 1;\n", self.root, self.hier)["status"], v.TOOL)

    def test_timeout(self) -> None:
        abbruch = subprocess.TimeoutExpired(cmd="x", timeout=v.FRIST)
        for pfad, daten in (("a.sh", b"echo ok\n"), ("Makefile", b"all:\n\t@true\n")):
            with mock.patch("patch_validators.subprocess.run", side_effect=abbruch):
                ergebnis = v.pruefe(pfad, daten, self.root, self.hier)
            self.assertEqual(ergebnis["status"], v.BLOCK, pfad)
            self.assertEqual(ergebnis["findings"][0]["code"], "timeout", pfad)

    def test_eintraege_und_delete(self) -> None:
        eintraege = [
            {"op": "DELETE", "path": "a.json", "daten": None},
            {"op": "CREATE", "path": "b.json", "daten": b"{}"},
        ]
        ergebnisse = v.pruefe_eintraege(eintraege, self.root, self.hier)
        self.assertEqual(ergebnisse[0]["status"], v.PASS)
        self.assertEqual(v.gesamtzustand(ergebnisse), v.PASS)


if __name__ == "__main__":
    unittest.main(verbosity=2)
