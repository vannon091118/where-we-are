#!/usr/bin/env python3
"""Abnahmetests fuer Patch-Format und Transaktion (Standardbibliothek)."""
from __future__ import annotations

import base64
import hashlib
import json
import re
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

HIER = Path(__file__).resolve().parent
if str(HIER) not in sys.path:
    sys.path.insert(0, str(HIER))

import patch_io
import patch_parse
import patch_paths
import patch_schema
import patch_tx

KOPF = "a" * 40


def sha(daten: bytes) -> str:
    return hashlib.sha256(daten).hexdigest()


def diff_ersetzen(rel: str, alt: str, neu: str) -> str:
    return f"--- a/{rel}\n+++ b/{rel}\n@@ -1 +1 @@\n-{alt}\n+{neu}\n"


def diff_neu(rel: str, zeilen: list[str]) -> str:
    rumpf = "".join(f"+{zeile}\n" for zeile in zeilen)
    return f"--- /dev/null\n+++ b/{rel}\n@@ -0,0 +1,{len(zeilen)} @@\n{rumpf}"


def binaer(rel: str, daten: bytes, op: str = "BINARY_ADD", basis: str | None = None) -> dict:
    return {
        "op": op,
        "path": rel,
        "base_sha256": basis or patch_paths.LEER_HASH,
        "content_base64": base64.b64encode(daten).decode("ascii"),
        "content_sha256": sha(daten),
        "max_bytes": 4096,
    }


class Repo:
    """Wegwerf-Repository mit echter HEAD-Referenz."""

    head = KOPF

    def __init__(self) -> None:
        self._tmp = tempfile.TemporaryDirectory()
        self.root = Path(self._tmp.name)
        (self.root / ".git" / "refs" / "heads").mkdir(parents=True)
        (self.root / ".git" / "HEAD").write_text("ref: refs/heads/main\n", encoding="utf-8")
        (self.root / ".git" / "refs" / "heads" / "main").write_text(
            self.head + "\n", encoding="utf-8"
        )
        (self.root / "simcore").mkdir()
        (self.root / "host").mkdir()
        self.schreibe("simcore/world.c", "int welt = 1;\n")
        self.schreibe("host/ui.c", "void ui(void) {}\n")

    def schreibe(self, rel: str, inhalt: str | bytes) -> Path:
        pfad = self.root / rel
        pfad.parent.mkdir(parents=True, exist_ok=True)
        pfad.write_bytes(inhalt.encode("utf-8") if isinstance(inhalt, str) else inhalt)
        return pfad

    def lies(self, rel: str) -> bytes:
        return (self.root / rel).read_bytes()

    def stand(self) -> dict:
        daten = {}
        for pfad in sorted(self.root.rglob("*")):
            rel = pfad.relative_to(self.root).as_posix()
            if rel == ".git" or rel.startswith(".git/"):
                continue
            if pfad.is_symlink():
                daten[rel] = ("symlink", str(pfad.readlink()))
            elif pfad.is_file():
                daten[rel] = ("datei", sha(pfad.read_bytes()), pfad.stat().st_mode & 0o777)
            else:
                daten[rel] = ("verzeichnis",)
        return daten

    def patch(self, ops: list[dict], **abweichungen) -> dict:
        daten = {
            "format": "where-we-are.patch",
            "schema_version": 1,
            "id": "test-1",
            "task": "Abnahmetest der Patch-Transaktion",
            "base_revision": self.head,
            "created": {"at": "2026-12-03T09:00:00Z", "by": "VANNON091118", "tool": "tests"},
            "contracts": ["docs/00-governance/preflight-contract.md"],
            "checks": ["python3 scripts/patcher/patch_tests.py"],
            "operations": ops,
        }
        daten.update(abweichungen)
        return daten

    def anwenden(self, patch: dict, **kwargs) -> dict:
        return patch_tx.wende_an(self.root, patch, **kwargs)

    def close(self) -> None:
        self._tmp.cleanup()


class Basis(unittest.TestCase):
    def setUp(self) -> None:
        self.repo = Repo()

    def tearDown(self) -> None:
        self.repo.close()

    def abgelehnt(self, patch: dict, code: str | None = None) -> dict:
        vorher = self.repo.stand()
        bericht = self.repo.anwenden(patch)
        self.assertEqual(bericht["status"], "rejected", bericht["errors"])
        self.assertTrue(bericht["errors"])
        if code is not None:
            self.assertIn(code, [eintrag["code"] for eintrag in bericht["errors"]])
        self.assertEqual(self.repo.stand(), vorher)
        self.assertEqual([pfad for pfad in self.repo.root.rglob(".*wpatch*")], [])
        return bericht


class PositivTest(Basis):
    def test_create_modify_delete(self) -> None:
        patch = self.repo.patch(
            [
                {"op": "CREATE", "path": "host/neu.c", "base_sha256": patch_paths.LEER_HASH,
                 "diff": diff_neu("host/neu.c", ["int neu = 1;", "int mehr = 2;"])},
                {"op": "MODIFY", "path": "simcore/world.c", "base_sha256": sha(b"int welt = 1;\n"),
                 "diff": diff_ersetzen("simcore/world.c", "int welt = 1;", "int welt = 2;")},
                {"op": "DELETE", "path": "host/ui.c", "base_sha256": sha(b"void ui(void) {}\n")},
            ]
        )
        bericht = self.repo.anwenden(patch)
        self.assertEqual(bericht["status"], "applied", bericht["errors"])
        self.assertEqual(
            bericht["counts"],
            {"operations": 3, "created": 1, "modified": 1, "deleted": 1, "rolled_back": 0},
        )
        self.assertEqual(self.repo.lies("host/neu.c"), b"int neu = 1;\nint mehr = 2;\n")
        self.assertEqual(self.repo.lies("simcore/world.c"), b"int welt = 2;\n")
        self.assertFalse((self.repo.root / "host/ui.c").exists())
        self.assertEqual([eintrag["status"] for eintrag in bericht["operations"]], ["ok", "ok", "ok"])

    def test_binary_folgen(self) -> None:
        roh = bytes(range(16))
        self.assertEqual(self.repo.anwenden(self.repo.patch([binaer("content/a.bin", roh)]))["status"], "applied")
        self.assertEqual(self.repo.lies("content/a.bin"), roh)
        zweit = binaer("content/a.bin", b"\x00\xffneu", "BINARY_REPLACE", sha(roh))
        self.assertEqual(self.repo.anwenden(self.repo.patch([zweit]))["status"], "applied")
        self.assertEqual(self.repo.lies("content/a.bin"), b"\x00\xffneu")
        loeschen = {"op": "BINARY_DELETE", "path": "content/a.bin", "base_sha256": sha(b"\x00\xffneu")}
        self.assertEqual(self.repo.anwenden(self.repo.patch([loeschen]))["status"], "applied")
        self.assertFalse((self.repo.root / "content/a.bin").exists())

    def test_dry_run_aendert_nichts(self) -> None:
        vorher = self.repo.stand()
        patch = self.repo.patch(
            [{"op": "DELETE", "path": "host/ui.c", "base_sha256": sha(b"void ui(void) {}\n")}]
        )
        bericht = self.repo.anwenden(patch, dry_run=True)
        self.assertEqual(bericht["status"], "validated", bericht["errors"])
        self.assertEqual(self.repo.stand(), vorher)

    def test_report_ist_maschinenlesbar(self) -> None:
        patch = self.repo.patch(
            [{"op": "DELETE", "path": "host/ui.c", "base_sha256": sha(b"void ui(void) {}\n")}]
        )
        bericht = self.repo.anwenden(patch)
        json.dumps(bericht)
        for feld in ("report_version", "patch_id", "status", "counts", "errors", "journal", "touched"):
            self.assertIn(feld, bericht)
        self.assertFalse(bericht["checks"]["executed"])

    def test_checks_werden_nicht_ausgefuehrt(self) -> None:
        marker = self.repo.root / "beweis.txt"
        patch = self.repo.patch(
            [{"op": "DELETE", "path": "host/ui.c", "base_sha256": sha(b"void ui(void) {}\n")}],
            checks=[f"touch {marker}", "python3 scripts/preflight.py"],
        )
        self.assertEqual(self.repo.anwenden(patch)["status"], "applied")
        self.assertFalse(marker.exists())

    def test_keine_shell_im_anwendepfad(self) -> None:
        verboten = re.compile(r"\bsubprocess\b|\bos\.system\b|\bos\.popen\b|\beval\(|\bexec\(")
        for name in ("patch_tx", "patch_stage", "patch_io", "patch_parse", "patch_diff", "patch_paths"):
            quelle = (HIER / f"{name}.py").read_text(encoding="utf-8")
            self.assertIsNone(verboten.search(quelle), name)

    def test_schema_und_cli(self) -> None:
        schema = json.loads(patch_schema.als_text())
        self.assertEqual(schema["properties"]["format"]["const"], "where-we-are.patch")
        self.assertEqual(schema["properties"]["schema_version"]["const"], 1)
        with tempfile.TemporaryDirectory() as tmp:
            datei = Path(tmp) / "p.wpatch.json"
            datei.write_text(
                json.dumps(
                    self.repo.patch(
                        [{"op": "DELETE", "path": "host/ui.c", "base_sha256": sha(b"void ui(void) {}\n")}]
                    )
                ),
                encoding="utf-8",
            )
            befehl = [sys.executable, str(HIER / "patch_cli.py")]
            roh = subprocess.run(befehl + ["--schema"], capture_output=True, text=True)
            self.assertEqual(roh.returncode, 0, roh.stderr)
            self.assertIn("where-we-are.patch", roh.stdout)
            pruefen = subprocess.run(
                befehl + ["validate", "--patch", str(datei)], capture_output=True, text=True
            )
            self.assertEqual(pruefen.returncode, 0, pruefen.stdout)
            self.assertEqual(json.loads(pruefen.stdout)["status"], "valid")
            trocken = subprocess.run(
                befehl + ["apply", "--patch", str(datei), "--root", str(self.repo.root), "--dry-run"],
                capture_output=True, text=True,
            )
            self.assertEqual(trocken.returncode, 0, trocken.stdout)
            self.assertEqual(json.loads(trocken.stdout)["status"], "validated")
            self.assertTrue((self.repo.root / "host/ui.c").exists())


class FormatAblehnungTest(Basis):
    def test_unbekanntes_top_level_feld(self) -> None:
        bericht = self.abgelehnt(self.repo.patch([], extra=1), "unknown_field")
        self.assertIn("$/extra", [eintrag.get("pointer") for eintrag in bericht["errors"]])

    def test_unbekanntes_operationsfeld(self) -> None:
        op = {"op": "DELETE", "path": "host/ui.c", "base_sha256": sha(b"void ui(void) {}\n"), "mode": 420}
        self.abgelehnt(self.repo.patch([op]), "unknown_field")

    def test_ungueltiger_hash(self) -> None:
        op = {"op": "DELETE", "path": "host/ui.c", "base_sha256": "abc"}
        self.abgelehnt(self.repo.patch([op]), "schema_violation")

    def test_falsche_formatkennung(self) -> None:
        self.abgelehnt(self.repo.patch([], format="irgendwas"), "schema_violation")

    def test_leere_operationsliste(self) -> None:
        self.abgelehnt(self.repo.patch([]), "schema_violation")

    def test_nicht_unterstuetzte_operation(self) -> None:
        op = {"op": "RENAME", "path": "host/ui.c", "base_sha256": sha(b"x")}
        self.abgelehnt(self.repo.patch([op]), "unsupported_operation")

    def test_doppeltes_ziel(self) -> None:
        op = {"op": "DELETE", "path": "host/ui.c", "base_sha256": sha(b"void ui(void) {}\n")}
        self.abgelehnt(self.repo.patch([op, dict(op)]), "duplicate_target")

    def test_create_mit_falschem_ausgangshash(self) -> None:
        op = {"op": "CREATE", "path": "host/neu.c", "base_sha256": sha(b"x"),
              "diff": diff_neu("host/neu.c", ["int a;"])}
        self.abgelehnt(self.repo.patch([op]), "base_mismatch")

    def test_kaputtes_json(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            datei = Path(tmp) / "p.wpatch.json"
            datei.write_text("{ kaputt", encoding="utf-8")
            with self.assertRaises(patch_parse.PatchFehler) as Kontext:
                patch_parse.lade(datei)
            self.assertEqual(Kontext.exception.fehler[0]["code"], "json")

    def test_binaer_hash_und_groesse(self) -> None:
        falsch = binaer("content/b.bin", b"inhalt")
        falsch["content_sha256"] = sha(b"anders")
        self.abgelehnt(self.repo.patch([falsch]), "binary_hash_mismatch")
        zu_gross = binaer("content/c.bin", b"x" * 5000)
        self.abgelehnt(self.repo.patch([zu_gross]), "binary_too_large")
        kaputt = binaer("content/d.bin", b"inhalt")
        kaputt["content_base64"] = "!!!keinbase64!!!"
        self.abgelehnt(self.repo.patch([kaputt]), "binary_base64")

    def test_unsicherer_vertragspfad(self) -> None:
        patch = self.repo.patch(
            [{"op": "DELETE", "path": "host/ui.c", "base_sha256": sha(b"void ui(void) {}\n")}],
            contracts=["../ausserhalb.md"],
        )
        self.abgelehnt(patch, "unsafe_path")

    def test_ungueltiger_diff(self) -> None:
        op = {"op": "MODIFY", "path": "simcore/world.c", "base_sha256": sha(b"int welt = 1;\n"),
              "diff": "nur muell"}
        self.abgelehnt(self.repo.patch([op]), "diff_invalid")


if __name__ == "__main__":
    loader = unittest.TestLoader()
    suite = loader.loadTestsFromModule(sys.modules[__name__])
    try:
        import patch_tests_rollback

        suite.addTests(loader.loadTestsFromModule(patch_tests_rollback))
    except ImportError:
        pass
    ergebnis = unittest.TextTestRunner(verbosity=2).run(suite)
    raise SystemExit(0 if ergebnis.wasSuccessful() else 1)
