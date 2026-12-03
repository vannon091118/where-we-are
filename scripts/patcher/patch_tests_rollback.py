#!/usr/bin/env python3
"""Negativ- und Rollback-Abnahme: Pfade, Symlinks, Basis, Abbruch."""
from __future__ import annotations

import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

HIER = str(Path(__file__).resolve().parent)
if HIER not in sys.path:
    sys.path.insert(0, HIER)

import patch_paths
import patch_tests
import patch_tx

sha = patch_tests.sha
diff_ersetzen = patch_tests.diff_ersetzen
diff_neu = patch_tests.diff_neu


class PfadTest(patch_tests.Basis):
    def _create(self, pfad: str) -> dict:
        return {
            "op": "CREATE",
            "path": pfad,
            "base_sha256": patch_paths.LEER_HASH,
            "diff": diff_neu("x/neu.c", ["int a;"]),
        }

    def test_absolute_pfade(self) -> None:
        for pfad in ("/etc/passwd", "~/x.c", "//server/share/x.c"):
            self.abgelehnt(self.repo.patch([self._create(pfad)]), "unsafe_path")

    def test_traversal_und_laufwerk(self) -> None:
        for pfad in ("../aussen.c", "a/../../b.c", "C:/temp/x.c", "c:x.c"):
            self.abgelehnt(self.repo.patch([self._create(pfad)]), "unsafe_path")

    def test_unc_und_backslash(self) -> None:
        for pfad in ("\\\\server\\share\\x.c", "host\\x.c", "host\\..\\x.c"):
            self.abgelehnt(self.repo.patch([self._create(pfad)]), "unsafe_path")

    def test_leerer_und_verzeichnispfad(self) -> None:
        self.abgelehnt(self.repo.patch([self._create("")]), "schema_violation")
        for pfad in ("host/", "."):
            self.abgelehnt(self.repo.patch([self._create(pfad)]), "unsafe_path")

    def test_symlink_ausbruch(self) -> None:
        with tempfile.TemporaryDirectory() as aussen:
            (self.repo.root / "host" / "link").symlink_to(Path(aussen), target_is_directory=True)
            for pfad in ("host/link/neu.c", "host/link"):
                bericht = self.abgelehnt(self.repo.patch([self._create(pfad)]))
                self.assertIn("symlink", [eintrag["code"] for eintrag in bericht["errors"]])
            self.assertEqual(list(Path(aussen).iterdir()), [])


class BasisTest(patch_tests.Basis):
    def test_falsche_basisrevision(self) -> None:
        patch = self.repo.patch(
            [{"op": "DELETE", "path": "host/ui.c", "base_sha256": sha(b"void ui(void) {}\n")}],
            base_revision="b" * 40,
        )
        bericht = self.abgelehnt(patch, "base_revision_mismatch")
        self.assertTrue(bericht["base_revision"]["checked"])
        self.assertEqual(bericht["base_revision"]["actual"], patch_tests.KOPF)

    def test_falscher_dateihash(self) -> None:
        op = {
            "op": "MODIFY",
            "path": "simcore/world.c",
            "base_sha256": sha(b"int welt = 9;\n"),
            "diff": diff_ersetzen("simcore/world.c", "int welt = 1;", "int welt = 2;"),
        }
        self.abgelehnt(self.repo.patch([op]), "base_mismatch")

    def test_modify_auf_fehlender_datei(self) -> None:
        op = {
            "op": "MODIFY",
            "path": "simcore/fehlt.c",
            "base_sha256": sha(b"x"),
            "diff": diff_ersetzen("simcore/fehlt.c", "x", "y"),
        }
        self.abgelehnt(self.repo.patch([op]), "file_missing")

    def test_create_auf_existierender_datei(self) -> None:
        op = {
            "op": "CREATE",
            "path": "simcore/world.c",
            "base_sha256": patch_paths.LEER_HASH,
            "diff": diff_neu("simcore/world.c", ["int a;"]),
        }
        self.abgelehnt(self.repo.patch([op]), "file_exists")

    def test_diff_kontext_falsch(self) -> None:
        op = {
            "op": "MODIFY",
            "path": "simcore/world.c",
            "base_sha256": sha(b"int welt = 1;\n"),
            "diff": diff_ersetzen("simcore/world.c", "int welt = 7;", "int welt = 2;"),
        }
        self.abgelehnt(self.repo.patch([op]), "diff_mismatch")

    def test_mehrere_fehler_blockieren_ganz(self) -> None:
        ops = [
            {"op": "DELETE", "path": "host/ui.c", "base_sha256": sha(b"void ui(void) {}\n")},
            {
                "op": "MODIFY",
                "path": "simcore/world.c",
                "base_sha256": sha(b"falsch\n"),
                "diff": diff_ersetzen("simcore/world.c", "int welt = 1;", "int welt = 2;"),
            },
        ]
        self.abgelehnt(self.repo.patch(ops), "base_mismatch")
        self.assertTrue((self.repo.root / "host/ui.c").exists())

    def test_report_zaehlt_nur_wirkliche_aenderungen(self) -> None:
        ops = [
            {"op": "DELETE", "path": "host/ui.c", "base_sha256": sha(b"void ui(void) {}\n")},
            {
                "op": "MODIFY",
                "path": "simcore/world.c",
                "base_sha256": sha(b"falsch\n"),
                "diff": diff_ersetzen("simcore/world.c", "int welt = 1;", "int welt = 2;"),
            },
        ]
        bericht = self.repo.anwenden(self.repo.patch(ops))
        self.assertEqual(bericht["status"], "rejected")
        self.assertEqual(bericht["touched"], [])
        self.assertEqual(bericht["counts"]["operations"], 0)
        self.assertEqual(bericht["planned_paths"], ["host/ui.c"])

    def test_ohne_git_wird_basis_nicht_geprueft(self) -> None:
        (self.repo.root / ".git" / "HEAD").unlink()
        op = {"op": "DELETE", "path": "host/ui.c", "base_sha256": sha(b"void ui(void) {}\n")}
        bericht = self.repo.anwenden(self.repo.patch([op]))
        self.assertEqual(bericht["status"], "applied", bericht["errors"])
        self.assertFalse(bericht["base_revision"]["checked"])
        self.assertTrue(bericht["notes"])

    def test_modus_bleibt_erhalten(self) -> None:
        pfad = self.repo.root / "simcore/world.c"
        pfad.chmod(0o600)
        op = {
            "op": "MODIFY",
            "path": "simcore/world.c",
            "base_sha256": sha(b"int welt = 1;\n"),
            "diff": diff_ersetzen("simcore/world.c", "int welt = 1;", "int welt = 2;"),
        }
        self.assertEqual(self.repo.anwenden(self.repo.patch([op]))["status"], "applied")
        self.assertEqual(pfad.stat().st_mode & 0o777, 0o600)


class RollbackTest(patch_tests.Basis):
    def _patch(self) -> dict:
        return self.repo.patch(
            [
                {"op": "DELETE", "path": "host/ui.c", "base_sha256": sha(b"void ui(void) {}\n")},
                {
                    "op": "CREATE",
                    "path": "host/neu/neu.c",
                    "base_sha256": patch_paths.LEER_HASH,
                    "diff": diff_neu("host/neu/neu.c", ["int neu;"]),
                },
                {
                    "op": "MODIFY",
                    "path": "simcore/world.c",
                    "base_sha256": sha(b"int welt = 1;\n"),
                    "diff": diff_ersetzen("simcore/world.c", "int welt = 1;", "int welt = 2;"),
                },
            ]
        )

    def test_abbruch_in_der_mitte_rollt_alles_zurueck(self) -> None:
        vorher = self.repo.stand()
        original = patch_tx.atomar_schreiben
        zaehler = {"n": 0}

        def kaputt(ziel, daten, mode=None):
            zaehler["n"] += 1
            if zaehler["n"] == 2:
                raise OSError("simulierter Abbruch")
            return original(ziel, daten, mode)

        with mock.patch.object(patch_tx, "atomar_schreiben", kaputt):
            bericht = self.repo.anwenden(self._patch())
        self.assertEqual(bericht["status"], "rolled_back", bericht["errors"])
        self.assertEqual(self.repo.stand(), vorher)
        self.assertTrue((self.repo.root / "host/ui.c").exists())
        self.assertFalse((self.repo.root / "host/neu").exists())
        self.assertEqual([pfad for pfad in self.repo.root.rglob(".*wpatch*")], [])
        self.assertTrue(any(eintrag["aktion"] == "rollback" for eintrag in bericht["journal"]))
        self.assertIn("commit_failed", [eintrag["code"] for eintrag in bericht["errors"]])

    def test_abbruch_beim_ersten_schreiben(self) -> None:
        vorher = self.repo.stand()

        def kaputt(*_args, **_kwargs):
            raise OSError("Schreiben verweigert")

        with mock.patch.object(patch_tx, "atomar_schreiben", kaputt):
            bericht = self.repo.anwenden(self._patch())
        self.assertEqual(bericht["status"], "rolled_back", bericht["errors"])
        self.assertEqual(self.repo.stand(), vorher)

    def test_fremde_exception_rollt_zurueck(self) -> None:
        vorher = self.repo.stand()
        original = patch_tx.atomar_schreiben
        zaehler = {"n": 0}

        def kaputt(ziel, daten, mode=None):
            zaehler["n"] += 1
            if zaehler["n"] == 2:
                raise RuntimeError("kein OSError")
            return original(ziel, daten, mode)

        with mock.patch.object(patch_tx, "atomar_schreiben", kaputt):
            bericht = self.repo.anwenden(self._patch())
        self.assertEqual(bericht["status"], "rolled_back", bericht["errors"])
        self.assertEqual(self.repo.stand(), vorher)

    def test_fehlende_patchdatei_liefert_report(self) -> None:
        bericht = patch_tx.wende_an(self.repo.root, Path("/tmp/gibtsnicht.wpatch.json"))
        self.assertEqual(bericht["status"], "rejected")
        self.assertIn("io", [eintrag["code"] for eintrag in bericht["errors"]])

    def test_rollback_wird_verifiziert(self) -> None:
        original = patch_tx.atomar_schreiben
        zaehler = {"n": 0}

        def kaputt(ziel, daten, mode=None):
            zaehler["n"] += 1
            if zaehler["n"] == 2:
                raise OSError("Abbruch")
            return original(ziel, daten, mode)

        def falsch(ziel, daten, mode=None):
            Path(ziel).write_bytes(b"verfaelscht")

        with mock.patch.object(patch_tx, "atomar_schreiben", kaputt), mock.patch.object(
            patch_tx, "wiederherstellen", falsch
        ):
            bericht = self.repo.anwenden(self._patch())
        self.assertEqual(bericht["status"], "rollback_incomplete", bericht["errors"])
        self.assertIn("rollback_failed", [eintrag["code"] for eintrag in bericht["errors"]])

    def test_hash_wird_vor_dem_schreiben_geprueft(self) -> None:
        vorher = self.repo.stand()
        original = patch_tx.patch_stage.sichern

        def sichern_dann_fremdaendern(eintraege, staging, journal):
            original(eintraege, staging, journal)
            (self.repo.root / "simcore/world.c").write_bytes(b"fremd\n")

        with mock.patch.object(patch_tx.patch_stage, "sichern", sichern_dann_fremdaendern):
            bericht = self.repo.anwenden(self._patch())
        self.assertEqual(bericht["status"], "rolled_back", bericht["errors"])
        self.assertIn("commit_failed", [eintrag["code"] for eintrag in bericht["errors"]])
        self.assertTrue((self.repo.root / "host/ui.c").exists())
        self.assertFalse((self.repo.root / "host" / "neu").exists())
        self.assertEqual((self.repo.root / "simcore" / "world.c").read_bytes(), b"fremd\n")
        self.assertNotEqual(self.repo.stand(), vorher)
        self.assertEqual([pfad for pfad in self.repo.root.rglob(".*wpatch*")], [])

    def test_journal_landet_im_git_verzeichnis(self) -> None:
        bericht = self.repo.anwenden(self._patch())
        self.assertEqual(bericht["status"], "applied", bericht["errors"])
        ordner = self.repo.root / ".git" / "patch-search" / "journal"
        dateien = sorted(ordner.glob("*.jsonl"))
        self.assertEqual(len(dateien), 1)
        self.assertIn("test-1", dateien[0].name)

    def test_journal_schreibt_vor_der_wirkung(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            journal = Path(tmp) / "journal.jsonl"
            bericht = self.repo.anwenden(self._patch(), journal_pfad=journal)
            self.assertEqual(bericht["status"], "applied", bericht["errors"])
            zeilen = journal.read_text(encoding="utf-8").splitlines()
            self.assertEqual(len(zeilen), 5)
            self.assertEqual(
                [json_like(zeile)["aktion"] for zeile in zeilen],
                ["backup", "backup", "delete", "write", "write"],
            )


def json_like(zeile: str) -> dict:
    import json

    return json.loads(zeile)


if __name__ == "__main__":
    unittest.main(verbosity=2)
