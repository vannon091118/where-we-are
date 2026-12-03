#!/usr/bin/env python3
from __future__ import annotations

import json
import sys
import tempfile
import unittest
from pathlib import Path

HIER = Path(__file__).resolve().parent
sys.path.insert(0, str(HIER))

import patch_mirror as m


class MirrorTest(unittest.TestCase):
    def setUp(self) -> None:
        self._tmp = tempfile.TemporaryDirectory()
        self.root = Path(self._tmp.name)
        (self.root / "content").mkdir()
        (self.root / "content" / "a.json").write_text('{"a": 1}\n', encoding="utf-8")
        (self.root / "content" / "parity.json").write_text("{}\n", encoding="utf-8")
        (self.root / "simcore" / "src").mkdir(parents=True)
        (self.root / "simcore" / "src" / "a.c").write_text("int a;\n", encoding="utf-8")
        (self.root / "simcore" / "src" / "world_save_internal.h").write_text(
            "#define SAVE_VERSION UINT32_C(15)\n", encoding="utf-8")
        self.ziel = self.root / m.ZIEL
        self.ziel.parent.mkdir(parents=True)
        self.views = [{"id": 5, "action": 0, "col": 1, "row": 2, "moving": 0}]
        self.payload = {
            "schemaVersion": 1, "kind": "where-we-are.native-mirror",
            "coreHash": "a" * 64, "save": {"size": 10, "sha256": "b" * 64},
            "snapshot": {"tick": 144, "day": 1},
            "views": self.views,
            "viewsHash": m.sha(json.dumps(self.views, sort_keys=True).encode("utf-8")),
            "viewsSequence": list(m.VIEWS_SEQUENCE),
            "quellen": m.quellen(self.root),
        }
        self.payload["referenzHash"] = m.referenz_hash(self.payload)
        self.ziel.write_text(json.dumps(self.payload), encoding="utf-8")

    def tearDown(self) -> None:
        self._tmp.cleanup()

    def test_pass(self) -> None:
        self.assertEqual(m.pruefe(self.root)["status"], m.PASS)

    def test_referenzhash_verfaelscht(self) -> None:
        daten = json.loads(self.ziel.read_text(encoding="utf-8"))
        daten["coreHash"] = "c" * 64
        self.ziel.write_text(json.dumps(daten), encoding="utf-8")
        ergebnis = m.pruefe(self.root)
        self.assertEqual(ergebnis["status"], m.INVALID)
        self.assertEqual(ergebnis["findings"][0]["code"], "referenzHash")

    def test_quelle_geaendert(self) -> None:
        (self.root / "simcore" / "src" / "a.c").write_text("int b;\n", encoding="utf-8")
        ergebnis = m.pruefe(self.root)
        self.assertEqual(ergebnis["status"], m.STALE)
        self.assertIn("simcore/src/a.c", ergebnis["findings"][0]["paths"])

    def test_adapter_abweichung(self) -> None:
        ergebnis = m.pruefe(self.root, {"save": {"size": 11}})
        self.assertEqual(ergebnis["status"], m.INVALID)
        self.assertEqual(ergebnis["findings"][0]["code"], "adapter_mismatch")

    def test_fehlende_referenz(self) -> None:
        self.ziel.unlink()
        self.assertEqual(m.pruefe(self.root)["status"], m.NATIVE)

    def test_views_deterministisch(self) -> None:
        erster = m.sha(json.dumps(self.views, sort_keys=True).encode("utf-8"))
        zweiter = m.sha(json.dumps(self.views, sort_keys=True).encode("utf-8"))
        self.assertEqual(erster, zweiter)
        self.assertEqual(erster, self.payload["viewsHash"])

    def test_viewshash_verfaelscht(self) -> None:
        daten = json.loads(self.ziel.read_text(encoding="utf-8"))
        daten["viewsHash"] = "d" * 64
        daten["referenzHash"] = m.referenz_hash(daten)
        self.ziel.write_text(json.dumps(daten), encoding="utf-8")
        ergebnis = m.pruefe(self.root)
        self.assertEqual(ergebnis["status"], m.INVALID)
        self.assertEqual(ergebnis["findings"][0]["code"], "viewsHash")

    def test_views_fehlen(self) -> None:
        daten = json.loads(self.ziel.read_text(encoding="utf-8"))
        del daten["views"]
        daten["referenzHash"] = m.referenz_hash(daten)
        self.ziel.write_text(json.dumps(daten), encoding="utf-8")
        ergebnis = m.pruefe(self.root)
        self.assertEqual(ergebnis["status"], m.INVALID)
        self.assertEqual(ergebnis["findings"][0]["code"], "views_missing")

    def test_adapter_views_abweichung(self) -> None:
        ergebnis = m.pruefe(self.root, {"views": [{"id": 5, "col": 99}]})
        self.assertEqual(ergebnis["status"], m.INVALID)
        self.assertEqual(ergebnis["findings"][0]["code"], "adapter_mismatch")

    def test_digest_und_abi(self) -> None:
        self.assertEqual(m.save_version(self.root), 15)
        inhalt = (self.root / "content" / "a.json").read_bytes()
        self.assertEqual(m.content_digest(self.root),
                         m.sha(f"{m.sha(inhalt)}  content/a.json\n".encode()))


if __name__ == "__main__":
    unittest.main(verbosity=2)
