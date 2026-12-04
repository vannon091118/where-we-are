#!/usr/bin/env python3
"""Regression: Einzelpfad-Allowlist, Quellen, Anker, Liste, Grund-Durchreichung."""
from __future__ import annotations

import json
import shutil
import subprocess
import sys
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

HIER = Path(__file__).resolve().parent
sys.path.insert(0, str(HIER))

import bundle_bauen
import bundle_quellen as quellen
import bundle_reste
import patch_bundle
import patch_io


def _schreibe(pfad: Path, daten: dict | list | str) -> None:
    pfad.parent.mkdir(parents=True, exist_ok=True)
    if isinstance(daten, str):
        pfad.write_text(daten, encoding="utf-8")
    else:
        pfad.write_text(json.dumps(daten, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")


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
        subprocess.run(f"tar -cf - --exclude=.git --exclude=.wpatch-journal . | tar -xf - -C {cls.vorlage}",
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
        return tmp / "w"

    def paket(self, name: str = "01-kern.wpatch.json", basis: str | None = None) -> Path:
        pfad = self.root_local / "config/patches" / name
        _schreibe(pfad, {"base_revision": basis or self.basis})
        return pfad


class Quellen(Fixture):
    def test_einigkeit(self) -> None:
        q = quellen.ermittle(self.root_local)
        self.assertEqual(q.basis, self.basis)
        self.assertFalse(any("widersprechen" in z for z in q.fehler))

    def test_widerspruch_nennt_beide(self) -> None:
        _schreibe(self.root_local / "config/evidence-map.json", {"bundle": {"basis": "b" * 40}})
        q = quellen.ermittle(self.root_local)
        self.assertTrue(any("Quellen widersprechen sich" in z and "b" * 40 in z for z in q.fehler))

    def test_spiegel_pflicht(self) -> None:
        (self.root_local / "docs/08-validation/patch-mirror.json").unlink()
        q = quellen.ermittle(self.root_local)
        self.assertTrue(any("dritte Basisquelle ist Pflicht" in z for z in q.fehler))

    def test_fehlende_basis(self) -> None:
        _schreibe(self.root_local / "config/patch-contracts.json", {"bundle": {"patches": []}})
        q = quellen.ermittle(self.root_local)
        self.assertTrue(any("bundle.basis fehlt" in z for z in q.fehler))


class Anker(Fixture):
    def test_anker_bleibt_beim_ersten_commit(self) -> None:
        self.commit("basis")
        erster = self.git("rev-parse", "HEAD").strip()
        self.vertrag("b" * 40)
        _schreibe(self.root_local / "config/evidence-map.json", {"bundle": {"basis": "b" * 40}})
        _schreibe(self.root_local / "docs/08-validation/patch-mirror.json", {"sourceRevision": "b" * 40})
        self.commit("umgeschrieben")
        q = quellen.ermittle(self.root_local)
        self.assertEqual((q.anker_commit, q.anker.get("basis")), (erster, self.basis))

    def test_fehlender_anker_blockt(self) -> None:
        q = quellen.ermittle(self.root_local)
        self.assertTrue(any("Anker fehlt" in z or "nicht prüfbar" in z for z in q.fehler))

    def test_liste_kommt_aus_dem_anker(self) -> None:
        self.vertrag(self.basis, ["01-kern.wpatch.json"])
        self.commit("liste")
        q = quellen.ermittle(self.root_local)
        self.assertEqual(q.liste_soll, ["01-kern.wpatch.json"])
        self.assertIsNotNone(q.liste_commit)


class PruefeSchmuggel(Fixture):
    """Schmuggel durch die echte Funktion, nicht nur durch baumvergleich."""

    def basislauf(self, liste: str) -> str:
        for rel in ("config/patch-contracts.json", "config/evidence-map.json",
                    "docs/08-validation/patch-mirror.json"):
            (self.root_local / rel).unlink(missing_ok=True)
        _schreibe(self.root_local / "config/bundle-reste.txt", liste)
        ziel = self.root_local / "scripts"
        shutil.copytree(HIER.parent, ziel, dirs_exist_ok=True,
                        ignore=shutil.ignore_patterns("__pycache__"))
        self.commit("liste")
        basis = self.git("rev-parse", "HEAD").strip()
        _schreibe(self.root_local / "simcore/notiz.txt", "x\n")
        self.vertrag(basis, ["01-kern.wpatch.json"])
        _schreibe(self.root_local / "config/evidence-map.json", {"bundle": {"basis": basis}})
        _schreibe(self.root_local / "docs/08-validation/patch-mirror.json", {"sourceRevision": basis})
        vorlage = json.loads((HIER.parent.parent / "config/patches/01-kern.wpatch.json").read_text(encoding="utf-8"))
        _schreibe(self.root_local / "config/patches/01-kern.wpatch.json", {
            **{k: vorlage[k] for k in ("format", "schema_version", "id", "task", "created", "contracts", "checks")},
            "base_revision": basis,
            "operations": [{
                "op": "CREATE", "path": "simcore/notiz.txt",
                "base_sha256": "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855",
                "diff": "--- a/simcore/notiz.txt\n+++ b/simcore/notiz.txt\n@@ -0,0 +1 @@\n+x\n",
            }],
        })
        self.commit("bundle")
        return basis

    def test_legitim_passt(self) -> None:
        self.basislauf(".git\nconfig/patch-contracts.json\nconfig/evidence-map.json\n"
                       "docs/08-validation/patch-mirror.json\nconfig/bundle-reste.txt\n")
        lauf = patch_bundle.pruefe(self.root_local)
        self.assertEqual((lauf.status, lauf.fehler), (quellen.PASS, []))

    def test_laufzeit_schmuggel_scheitert_mit_pfad(self) -> None:
        self.basislauf(".git\n")
        _schreibe(self.root_local / ".agents_factory/ci/boese.sh", "boese")
        lauf = patch_bundle.pruefe(self.root_local)
        self.assertEqual(lauf.status, quellen.FAIL)
        treffer = [z for z in lauf.fehler if z.endswith(".agents_factory/ci/boese.sh")]
        self.assertEqual(len(treffer), 1, lauf.fehler)
        self.assertTrue(treffer[0].startswith(("nicht aus Basis+Bundle und nicht erwartet: ", "Liste veraltet: + ")))

    def test_build_schmuggel_scheitert_mit_pfad(self) -> None:
        self.basislauf(".git\n")
        _schreibe(self.root_local / "cpp-core/build/boese.o", "boese")
        lauf = patch_bundle.pruefe(self.root_local)
        self.assertTrue(any(z.endswith("cpp-core/build/boese.o") for z in lauf.fehler), lauf.fehler)

    def test_veraltete_liste_meldet_diff(self) -> None:
        self.basislauf(".git\n")
        _schreibe(self.root_local / "cpp-core/build/bench_npc", "neu")
        lauf = patch_bundle.pruefe(self.root_local)
        self.assertEqual(lauf.status, quellen.FAIL)
        self.assertIn("Liste veraltet: + cpp-core/build/bench_npc", lauf.fehler)


class Generator(Fixture):

    def setUp(self) -> None:
        super().setUp()
        _schreibe(self.root_local / "artifacts/preflight-report.md", "x")
        self.liste = self.root_local / "config/bundle-reste.txt"
        _schreibe(self.liste, "\n".join(sorted(bundle_reste.soll(self.root_local))) + "\n")

    def hash_liste(self) -> bytes: return self.liste.read_bytes()

    def test_fremde_datei_blockt_und_laesst_liste_unveraendert(self) -> None:
        vorher = self.hash_liste()
        _schreibe(self.root_local / ".agents_factory/ci/boese.sh", "boese")
        self.assertEqual(bundle_reste.main(["--root", str(self.root_local), "--schreiben"]), 1)
        self.assertEqual(self.hash_liste(), vorher)
        self.assertNotIn(b".agents_factory/ci/boese.sh", self.hash_liste())

    def test_uebernahme_nur_mit_neu(self) -> None:
        _schreibe(self.root_local / ".agents_factory/ci/boese.sh", "boese")
        self.assertEqual(bundle_reste.main(["--root", str(self.root_local), "--schreiben"]), 1)
        self.assertNotIn(b".agents_factory/ci/boese.sh", self.hash_liste())
        self.assertEqual(bundle_reste.main(["--root", str(self.root_local), "--schreiben",
                                           "--neu", ".agents_factory/ci/boese.sh"]), 0)
        self.assertIn(b".agents_factory/ci/boese.sh", self.hash_liste())
        self.assertEqual(bundle_reste.main(["--root", str(self.root_local), "--check"]), 0)

    def test_fremder_bytecode_ist_veraltet(self) -> None:
        _schreibe(self.root_local / "scripts/__pycache__/boese.cpython-313.pyc", "x")
        self.assertEqual(bundle_reste.main(["--root", str(self.root_local), "--check"]), 1)
        selbst, fehler = bundle_reste.lade(self.root_local)
        self.assertEqual(fehler, [])
        self.assertNotIn("scripts/__pycache__/boese.cpython-313.pyc", selbst)

    def test_ziel_liest_basis_statt_arbeitsbaum(self) -> None:
        basis = Path(tempfile.mkdtemp(prefix="ziel-"))
        self.addCleanup(lambda: __import__("shutil").rmtree(basis, ignore_errors=True))
        _schreibe(basis / "config/bundle-reste.txt", "boese.txt\n")
        erwartet, fehler = bundle_reste.lade(basis)
        self.assertEqual((erwartet, fehler), ({"boese.txt"}, []))


class Bauen(Fixture):
    def test_bauen_ergibt_pass(self) -> None:
        kopie = self.kopie(); self.assertEqual(bundle_bauen.baue(kopie)[0], 0)
        self.assertEqual(patch_bundle.pruefe(kopie).status, quellen.PASS)
        self.assertEqual(list(bundle_bauen._gruppen([{"path": "README.md"}])), ["07-root"])


class Baumvergleich(Fixture):
    def setUp(self) -> None:
        super().setUp()
        self.ziel = Path(tempfile.mkdtemp(prefix="rekon-"))
        self.addCleanup(lambda: __import__("shutil").rmtree(self.ziel, ignore_errors=True))
        _schreibe(self.root_local / "simcore/src/a.c", {"x": 1})
        self.kopiere()

    def kopiere(self) -> None:
        for datei in self.root_local.rglob("*"):
            if datei.is_file() and ".git" not in datei.parts:
                ziel = self.ziel / datei.relative_to(self.root_local)
                ziel.parent.mkdir(parents=True, exist_ok=True)
                ziel.write_bytes(datei.read_bytes())

    def fehler(self, erwartet: set[str]) -> list[str]:
        return patch_bundle.baumvergleich(self.root_local, self.ziel, erwartet)

    def test_einzelpfad_ist_erwartet(self) -> None:
        _schreibe(self.root_local / "artifacts/preflight-report.md", "x")
        self.kopiere()
        self.assertEqual(self.fehler({"artifacts/preflight-report.md"}), [])

    def _schmuggle(self, pfad: str) -> None:
        _schreibe(self.root_local / pfad, "boese")
        treffer = [z for z in self.fehler(set()) if z.endswith(pfad)]
        self.assertEqual(len(treffer), 1, pfad)
        self.assertTrue(treffer[0].startswith(("nicht aus Basis+Bundle und nicht erwartet: ", "Liste veraltet: + ")), treffer[0])

    def test_artefakt_einzeln(self) -> None:
        self._schmuggle("artifacts/schmuggel.sh")

    def test_symlink_verzeichnis_wird_gemeldet(self) -> None:
        (self.ziel / "artifacts").mkdir(exist_ok=True)
        (self.root_local / "artifacts").mkdir(exist_ok=True)
        (self.root_local / "artifacts/ordner").symlink_to(self.ziel / "artifacts")
        self.assertTrue(any("Symlink nicht erlaubt: artifacts/ordner" in z for z in self.fehler(set())))

    def test_symlink_auf_erwartete_datei_wird_gemeldet(self) -> None:
        _schreibe(self.root_local / "artifacts/preflight-report.md", "x")
        (self.root_local / "artifacts/preflight-report.md").unlink()
        (self.root_local / "artifacts/preflight-report.md").symlink_to(self.ziel / "simcore/src/a.c")
        fehler = self.fehler({"artifacts/preflight-report.md"})
        self.assertTrue(any("Symlink nicht erlaubt: artifacts/preflight-report.md" in z for z in fehler))

    def test_fehlende_und_abweichende_datei(self) -> None:
        (self.root_local / "simcore/src/a.c").unlink()
        self.assertIn("nur in der Rekonstruktion: simcore/src/a.c", self.fehler(set()))


class Resteliste(Fixture):
    def test_muster_werden_abgelehnt(self) -> None:
        _schreibe(self.root_local / "config/bundle-reste.txt", "cpp-core/build/*.o\n")
        _, fehler = bundle_reste.lade(self.root_local)
        self.assertTrue(any("Muster statt Einzelpfade" in z for z in fehler))

    def test_pfadangriffe_in_der_liste_werden_abgelehnt(self) -> None:
        _schreibe(self.root_local / "config/bundle-reste.txt", "../aussen.txt\n/etc/passwd\n./artifacts/x.md\n")
        _, fehler = bundle_reste.lade(self.root_local)
        self.assertTrue(any("ungueltige Pfade" in z for z in fehler))

    def setUp(self) -> None:
        super().setUp()
        self.vertrag(self.basis, ["01-kern.wpatch.json"])
        self.paket()
        _schreibe(self.root_local / "config/bundle-reste.txt", ".git\n")
        self.commit("bundle")

    def test_ankerwechsel_wird_abgelehnt(self) -> None:
        for datei in ("config/evidence-map.json", "docs/08-validation/patch-mirror.json"):
            _schreibe(self.root_local / datei, {"bundle": {"basis": "c" * 40}, "sourceRevision": "c" * 40})
        self.vertrag("c" * 40, ["01-kern.wpatch.json"])
        self.paket(basis="c" * 40)
        lauf = patch_bundle.pruefe(self.root_local)
        self.assertEqual(lauf.status, quellen.FAIL)
        self.assertTrue(any("Anker-Commit" in z for z in lauf.fehler))

    def test_unlesbarer_anker_blockt(self) -> None:
        leer = quellen.Quellen(fehler=["git log nicht lesbar; ohne Historie ist basis nicht prüfbar"])
        with mock.patch.object(quellen, "ermittle", return_value=leer):
            lauf = patch_bundle.pruefe(self.root_local)
        self.assertEqual(lauf.status, quellen.FAIL)
        self.assertIn("nicht lesbar", lauf.fehler[0])

    def test_auspackfehler_blockt(self) -> None:
        with mock.patch.object(patch_bundle, "auspacken", return_value="Basis nicht lesbar"):
            lauf = patch_bundle.pruefe(self.root_local)
        self.assertEqual(lauf.status, quellen.FAIL)
        self.assertIn("nicht lesbar", lauf.fehler[0])


class Ebenen(Fixture):
    """Trennt Bundle-rc und Gate-rc in einer echten Kopie, nicht per make -n."""

    def test_bundle_rc1_und_gate_rc2_im_selben_baum(self) -> None:
        kopie = self.kopie()
        _schreibe(kopie / "cpp-core/build/boese.o", "x")
        bundle = subprocess.run([sys.executable, "scripts/patcher/patch_bundle.py"], cwd=kopie,
                                capture_output=True, text=True)
        self.assertEqual(bundle.returncode, 1)
        self.assertIn("Liste veraltet: + cpp-core/build/boese.o", bundle.stdout)
        gate = subprocess.run(["make", "-s", "gate"], cwd=kopie, capture_output=True, text=True)
        self.assertEqual(gate.returncode, 2)
        self.assertIn("BUNDLE: BUNDLE_FAIL", gate.stdout)  # erste Ebene: das Buendel
        self.assertIn("Liste veraltet: + cpp-core/build/boese.o", gate.stdout)
        self.assertNotIn("Ergebnis:", gate.stdout)  # Preflight kam nach dem Abbruch nicht mehr dran


class Grund(unittest.TestCase):
    def test_unsafe_path_wird_durchgereicht(self) -> None:
        lauf = mock.Mock(stdout=json.dumps({"status": "rejected", "errors": [
            {"code": "unsafe_path", "detail": "uebergeordnetes Segment ist nicht erlaubt"}]}), stderr="")
        self.assertIn("unsafe_path", patch_io.fehlertext(lauf))


if __name__ == "__main__":
    unittest.main(verbosity=2)
