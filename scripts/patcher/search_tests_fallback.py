#!/usr/bin/env python3
"""Fallback-Abnahme: derselbe Ablauf ohne FTS5, mit klarer Kennzeichnung."""
from __future__ import annotations

import sys
import unittest
from pathlib import Path

HIER = str(Path(__file__).resolve().parent)
if HIER not in sys.path:
    sys.path.insert(0, HIER)

import search_query
import search_tests


class FallbackTest(search_tests.PatchSucheTest):
    """Alle Fälle aus search_tests laufen zusätzlich ohne FTS5."""

    fallback = True


class FallbackKennzeichnungTest(unittest.TestCase):
    def test_fallback_wird_genannt(self) -> None:
        lager = search_tests.Lager(fallback=True)
        try:
            search_tests.standard_ablage(lager)
            bericht = lager.indexiere()
            self.assertEqual(bericht["mode"], "fallback")
            self.assertEqual(
                lager.abfrage("SELECT name FROM sqlite_master WHERE name = 'lines_fts'"), []
            )
            self.assertEqual(
                lager.abfrage("SELECT value FROM meta WHERE key = 'mode'")[0][0], "fallback"
            )
            treffer, mode = lager.suche("Grüße")
            self.assertEqual(mode, "fallback")
            self.assertTrue(treffer)
            self.assertIn("FALLBACK ohne FTS5", search_query.formatiere(treffer, mode))
            mehrfach, _ = lager.suche("sammelpunkt")
            self.assertEqual(mehrfach, [])
        finally:
            lager.close()

    def test_fallback_erzwingt_neuaufbau(self) -> None:
        lager = search_tests.Lager()
        try:
            search_tests.standard_ablage(lager)
            self.assertIn(lager.indexiere()["mode"], {"fts5", "fallback"})
            lager.fallback = True
            bericht = lager.indexiere(force_new=True)
            self.assertEqual(bericht["mode"], "fallback")
            self.assertEqual(bericht["dateien"], bericht["neu"])
            self.assertTrue(lager.suche("zeichne_welt")[0])
        finally:
            lager.close()


if __name__ == "__main__":
    unittest.main(verbosity=2)
