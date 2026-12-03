#!/usr/bin/env python3
from __future__ import annotations

import json
import sys
import tempfile
import unittest
from pathlib import Path

HIER = Path(__file__).resolve().parent
sys.path.insert(0, str(HIER))

import patch_impact as i


class ImpactTest(unittest.TestCase):
    def setUp(self) -> None:
        self._tmp = tempfile.TemporaryDirectory()
        self.root = Path(self._tmp.name)
        (self.root / "config").mkdir()
        (self.root / "config" / "patch-contracts.json").write_text(json.dumps({
            "schemaVersion": 1,
            "regeln": [
                {"id": "kern", "muster": ["simcore/**"], "vertraege": ["C11", "ABI"],
                 "pruefungen": ["native", "parity"]},
                {"id": "docs", "muster": ["docs/**"], "vertraege": ["governance"],
                 "pruefungen": ["validators"]},
            ],
        }), encoding="utf-8")

    def tearDown(self) -> None:
        self._tmp.cleanup()

    def test_treffer(self) -> None:
        ergebnis = i.bewerte(self.root, ["simcore/src/a.c", "docs/a.md"])
        self.assertEqual(ergebnis["contracts"], ["ABI", "C11", "governance"])
        self.assertEqual(ergebnis["required"], ["native", "parity", "validators"])
        self.assertEqual(ergebnis["unmatched"], [])

    def test_unbekannt(self) -> None:
        ergebnis = i.report(self.root, ["unbekannt/x.bin"])
        self.assertEqual(ergebnis["unmatched"], ["unbekannt/x.bin"])
        self.assertIn("unbekannt", ergebnis["contracts"])
        self.assertEqual(ergebnis["errors"][0]["code"], "impact_unknown")

    def test_glob(self) -> None:
        self.assertTrue(i._regex("simcore/**/*.c").match("simcore/src/deep/a.c"))
        self.assertFalse(i._regex("docs/**").match("scripts/a.py"))


if __name__ == "__main__":
    unittest.main(verbosity=2)
