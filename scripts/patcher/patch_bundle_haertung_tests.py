#!/usr/bin/env python3
"""Regression zu den zwei Fehlern, die bundle_bauen.py behoben hat.

Eigene Datei, weil patch_bundle_tests.py an der Zeilenobergrenze der
Kategorie Skripte steht. Die Klasse wird dort importiert und damit von
unittest.main() mitgesammelt.
"""
from __future__ import annotations

import json
import unittest

import bundle_bauen
import patch_diff
from patch_fixture import Fixture, _schreibe


class Haertung(Fixture):
    """Regression zu den zwei Fehlern, die bundle_bauen.py behoben hat."""

    def basis_setzen(self, sha: str) -> None:
        self.vertrag(sha)
        _schreibe(self.root_local / "config/evidence-map.json", {"bundle": {"basis": sha}})
        _schreibe(self.root_local / "docs/08-validation/patch-mirror.json", {"sourceRevision": sha})

    def ops(self) -> list[dict]:
        """Alle Operationen des gebauten Buendels, gruppenuebergreifend."""
        sammlung: list[dict] = []
        for datei in sorted((self.root_local / "config/patches").glob("*.wpatch.json")):
            sammlung.extend(json.loads(datei.read_text(encoding="utf-8"))["operations"])
        return sammlung

    def test_pfad_ohne_basis_erzeugt_keine_loeschoperation(self) -> None:
        # Der Fall aus dem Baum: Datei nach der Basis committet, im Arbeitsbaum
        # geloescht. alt ist None, der Pfad steht aber als D im Status. Frueher
        # entstand daraus ein DELETE mit dem Hash der leeren Datei, das beim
        # Anwenden als file_missing scheiterte.
        _schreibe(self.root_local / "a.txt", "a")
        self.commit("basis")
        self.basis_setzen(self.git("rev-parse", "HEAD").strip())
        _schreibe(self.root_local / "b.txt", "b")
        self.commit("nachtrag")
        (self.root_local / "b.txt").unlink()
        self.assertEqual(bundle_bauen.baue(self.root_local)[0], 0)
        ops = self.ops()
        self.assertNotIn("b.txt", [op["path"] for op in ops])
        leer = __import__("hashlib").sha256(b"").hexdigest()
        self.assertEqual([op["path"] for op in ops if op.get("base_sha256") == leer], [])

    def test_zeile_ohne_zeilenende_bleibt_anwendbar(self) -> None:
        # Frueher verklebte der Diff die letzte Zeile ohne Umbruch zur Zeile
        # '-a+a', die kein Anwender als Entfernung findet.
        for alt, neu in ((b"a", b"a\nb"), (b"l1\nl2", b"l1\nl2\nl3"), (b"l1\nl2\nl3", b"l1\nl2")):
            diff = bundle_bauen._diff(alt, neu, "x.txt")
            self.assertNotIn("-l1+l1", diff)
            self.assertNotIn("-a+a", diff)
            self.assertIn("\\ No newline at end of file", diff)
            self.assertTrue(diff.endswith("\n"), diff)
            self.assertEqual(patch_diff.anwenden(alt.decode(), patch_diff.parse(diff), "x.txt"), neu.decode())

    def test_geaenderte_datei_ohne_umbruch_ergibt_anwendbaren_hunk(self) -> None:
        _schreibe(self.root_local / "c.txt", "c")
        self.commit("basis")
        self.basis_setzen(self.git("rev-parse", "HEAD").strip())
        _schreibe(self.root_local / "c.txt", "c\nd")
        self.assertEqual(bundle_bauen.baue(self.root_local)[0], 0)
        op = next(o for o in self.ops() if o["path"] == "c.txt")
        self.assertEqual(op["op"], "MODIFY")
        self.assertEqual(patch_diff.anwenden("c", patch_diff.parse(op["diff"]), "c.txt"), "c\nd")
