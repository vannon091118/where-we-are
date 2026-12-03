#!/usr/bin/env python3
"""Tests fuer den Paritaets-Sweep: Logik ohne gebautes Binary pruefbar."""
from __future__ import annotations

import json
import os
import sys
import tempfile
import unittest
from pathlib import Path

HIER = Path(__file__).resolve().parent
if str(HIER) not in sys.path:
    sys.path.insert(0, str(HIER))

import determinism_sweep as sweep  # noqa: E402

GLEICH = {"status": [0, 0, 0], "hash": "a" * 64, "sha": "b" * 64,
          "views": [{"id": 1, "action": 0}]}


class SweepTest(unittest.TestCase):
    def test_gleiche_laeufe_ohne_befund(self) -> None:
        abweichungen, befunde = sweep.vergleiche(1, dict(GLEICH), dict(GLEICH))
        self.assertEqual(abweichungen, [])
        self.assertEqual(befunde, [])

    def test_hash_abweichung_ist_fehler(self) -> None:
        rechts = dict(GLEICH, hash="c" * 64)
        abweichungen, befunde = sweep.vergleiche(2, dict(GLEICH), rechts)
        self.assertEqual([eintrag["feld"] for eintrag in abweichungen], ["hash"])
        self.assertEqual(befunde, [])

    def test_views_abweichung_ist_fehler(self) -> None:
        rechts = dict(GLEICH, views=[{"id": 9, "action": 3}])
        abweichungen, _ = sweep.vergleiche(3, dict(GLEICH), rechts)
        self.assertEqual([eintrag["feld"] for eintrag in abweichungen], ["views"])

    def test_save_sha_ist_befund(self) -> None:
        rechts = dict(GLEICH, sha="d" * 64)
        abweichungen, befunde = sweep.vergleiche(4, dict(GLEICH), rechts)
        self.assertEqual(abweichungen, [])
        self.assertEqual([eintrag["feld"] for eintrag in befunde], ["sha"])

    def test_fehlendes_binary_ist_toolchain(self) -> None:
        alt = sweep.CLI
        sweep.CLI = Path(tempfile.gettempdir()) / "gibt-es-nicht-simcore_cli"
        try:
            self.assertEqual(sweep.main(["--seeds", "1-1", "--schritte", "1"]), 2)
        finally:
            sweep.CLI = alt

    def test_seed_angabe_kaputt(self) -> None:
        self.assertEqual(sweep.main(["--seeds", "abc", "--schritte", "1"]), 2)
        self.assertEqual(sweep.main(["--seeds", "5-3", "--schritte", "1"]), 2)

    def test_json_wird_geschrieben_und_ist_lesbar(self) -> None:
        alt_nativ, alt_adapter, alt_cli = sweep.nativ, sweep.adapter, sweep.CLI
        sweep.CLI = Path(__file__)  # existiert; der Lauf selbst ist gestubbt
        sweep.nativ = lambda seed, steps: dict(GLEICH)
        sweep.adapter = lambda seed, steps: dict(GLEICH)
        try:
            with tempfile.TemporaryDirectory() as tmp:
                ziel = Path(tmp) / "sweep.json"
                self.assertEqual(sweep.main(["--seeds", "1-2", "--schritte", "2",
                                             "--json", str(ziel)]), 0)
                daten = json.loads(ziel.read_text(encoding="utf-8"))
                self.assertEqual(daten["status"], "PASS")
                self.assertEqual(daten["geprueft"], 2)
                self.assertEqual(daten["abweichungen"], [])
        finally:
            sweep.nativ, sweep.adapter, sweep.CLI = alt_nativ, alt_adapter, alt_cli

    def test_sequenz_ist_seed_fest(self) -> None:
        self.assertEqual(sweep.sequenz(7, 6), sweep.sequenz(7, 6))
        self.assertNotEqual(sweep.sequenz(7, 6), sweep.sequenz(8, 6))

    def test_cli_zeilen_decken_alle_ops(self) -> None:
        steps = sweep.sequenz(3, 5)
        zeilen = sweep.cli_zeilen(steps)
        self.assertEqual(len(zeilen), len(steps))
        self.assertEqual(zeilen[0].split()[0], "create")


if __name__ == "__main__":
    os.environ.setdefault("WWA_ROOT", str(HIER.parent))
    unittest.main()
