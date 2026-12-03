#!/usr/bin/env python3
"""Abnahmetests der lokalen Patch-Suche (Standardbibliothek, ohne Netz)."""
from __future__ import annotations

import sqlite3
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

HIER = Path(__file__).resolve().parent
if str(HIER) not in sys.path:
    sys.path.insert(0, str(HIER))

import search_config
import search_db
import search_index
import search_query

WURZEL = HIER.parents[1]
PREFLIGHT = WURZEL / "config" / "preflight.json"


class Lager:
    """Wegwerf-Repository mit der echten Preflight-Konfiguration."""

    def __init__(self, fallback: bool = False) -> None:
        self._tmp = tempfile.TemporaryDirectory()
        self.root = Path(self._tmp.name)
        (self.root / ".git").mkdir()
        (self.root / "config").mkdir()
        (self.root / "config" / "preflight.json").write_bytes(PREFLIGHT.read_bytes())
        for name in search_config.INDEX_ROOTS:
            (self.root / name).mkdir(exist_ok=True)
        self.fallback = fallback
        self.db = self.root / ".git" / "patch-search" / "index.sqlite3"
        self._cfg: dict | None = None

    @property
    def cfg(self) -> dict:
        if self._cfg is None:
            self._cfg = search_config.lade_konfiguration(self.root)
        return self._cfg

    def schreibe(self, rel: str, text: str) -> Path:
        pfad = self.root / rel
        pfad.parent.mkdir(parents=True, exist_ok=True)
        pfad.write_text(text, encoding="utf-8")
        return pfad

    def indexiere(self, force_new: bool = False) -> dict:
        conn, mode = search_db.oeffne(self.db, fallback=self.fallback, force_new=force_new)
        try:
            return search_index.aktualisiere(
                conn, mode, search_index.sammle(self.root, self.cfg)
            )
        finally:
            conn.close()

    def suche(self, query: str, context: int = 1) -> tuple[list[dict], str]:
        conn, mode = search_db.oeffne(self.db, fallback=self.fallback)
        try:
            return search_query.suche(conn, mode, query, 20, context), mode
        finally:
            conn.close()

    def abfrage(self, sql: str, *werte) -> list[sqlite3.Row]:
        conn = sqlite3.connect(str(self.db))
        conn.row_factory = sqlite3.Row
        try:
            return conn.execute(sql, werte).fetchall()
        finally:
            conn.close()

    def close(self) -> None:
        self._tmp.cleanup()


def standard_ablage(lager: Lager) -> None:
    lager.schreibe(
        "simcore/src/world.h",
        "#ifndef WORLD_H\n#define WORLD_H\nint welt_tick(void);\n#endif\n",
    )
    lager.schreibe(
        "simcore/src/world.c",
        '#include "world.h"\n\nvoid welt_tick(void) {\n    /* Zaehler */\n}\n',
    )
    lager.schreibe("host/world_view.c", "void draw_world(void) {\n    zeichne_welt();\n}\n")
    lager.schreibe(
        "cpp-core/tests/test_world.c", "#include <stdio.h>\nint main(void) { return 0; }\n"
    )
    lager.schreibe("scripts/werkzeug.py", "import os\n\n\ndef baue_index():\n    return os.getcwd()\n")
    lager.schreibe(
        "preview/app.mjs",
        'import { start } from "./start.mjs";\n\nexport function zeichne() {\n  start();\n}\n',
    )
    lager.schreibe("preview/start.mjs", "export function start() {}\n")
    lager.schreibe("content/rezepte.json", '{"rezept": "brot"}\n')
    lager.schreibe("docs/INDEX.md", "# Index\n\n## Anleitung\n\nGrüße aus Köln – 日本語.\n")


class PatchSucheTest(unittest.TestCase):
    fallback = False

    def setUp(self) -> None:
        self.lager = Lager(fallback=self.fallback)
        standard_ablage(self.lager)
        self.lager.indexiere()

    def tearDown(self) -> None:
        self.lager.close()

    def test_treffer_mit_pfad_zeile_und_kontext(self) -> None:
        treffer, _ = self.lager.suche("zeichne_welt")
        self.assertEqual(len(treffer), 1)
        self.assertEqual(treffer[0]["pfad"], "host/world_view.c")
        self.assertEqual(treffer[0]["zeile"], 2)
        nummern = [nummer for nummer, _ in treffer[0]["kontext"]]
        self.assertEqual(nummern, [1, 2, 3])
        ausgabe = search_query.formatiere(treffer, "fts5")
        self.assertIn("host/world_view.c:2", ausgabe)
        self.assertIn("zeichne_welt", ausgabe)

    def test_mehrfachtreffer(self) -> None:
        for nummer, pfad in enumerate(("simcore/a.c", "host/b.c", "preview/c.js"), 1):
            self.lager.schreibe(pfad, f"// sammelpunkt {nummer}\n")
        bericht = self.lager.indexiere()
        self.assertEqual(bericht["neu"], 3)
        treffer, _ = self.lager.suche("sammelpunkt")
        self.assertEqual(
            [eintrag["pfad"] for eintrag in treffer],
            ["host/b.c", "preview/c.js", "simcore/a.c"],
        )

    def test_unicode(self) -> None:
        for begriff in ("Grüße", "grüße", "Köln", "köln", "日本語"):
            treffer, _ = self.lager.suche(begriff)
            self.assertTrue(treffer, begriff)
            self.assertEqual(treffer[0]["pfad"], "docs/INDEX.md", begriff)
            self.assertEqual(treffer[0]["zeile"], 5, begriff)

    def test_geloeschte_datei(self) -> None:
        self.lager.schreibe("host/temp_nachweis.c", "void temp_nachweis(void) {}\n")
        self.lager.indexiere()
        self.assertTrue(self.lager.suche("temp_nachweis")[0])
        (self.lager.root / "host/world_view.c").unlink()
        (self.lager.root / "host/temp_nachweis.c").unlink()
        bericht = self.lager.indexiere()
        self.assertEqual(bericht["geloescht"], 2)
        self.assertEqual(self.lager.suche("zeichne_welt")[0], [])
        self.assertEqual(
            self.lager.abfrage(
                "SELECT COUNT(*) FROM files WHERE path = ?", "host/world_view.c"
            )[0][0],
            0,
        )
        self.assertEqual(
            self.lager.abfrage(
                "SELECT COUNT(*) FROM relations WHERE file_id NOT IN (SELECT id FROM files)"
            )[0][0],
            0,
        )

    def test_neuindexierung(self) -> None:
        alt = self.lager.abfrage(
            "SELECT content_hash FROM files WHERE path = ?", "simcore/src/world.c"
        )[0][0]
        self.lager.schreibe(
            "simcore/src/world.c",
            '#include "world.h"\n\nint neue_funktion(void) {\n    return 1;\n}\n',
        )
        bericht = self.lager.indexiere()
        self.assertEqual(bericht["geaendert"], 1)
        neu = self.lager.abfrage(
            "SELECT content_hash FROM files WHERE path = ?", "simcore/src/world.c"
        )[0][0]
        self.assertNotEqual(alt, neu)
        self.assertEqual(
            [eintrag["pfad"] for eintrag in self.lager.suche("neue_funktion")[0]],
            ["simcore/src/world.c"],
        )
        self.assertNotIn(
            "simcore/src/world.c",
            [eintrag["pfad"] for eintrag in self.lager.suche("welt_tick")[0]],
        )

    def test_fts_tabelle_fehlt_wird_neu_aufgebaut(self) -> None:
        conn, modus = search_db.oeffne(self.lager.db, fallback=self.lager.fallback)
        conn.close()
        if modus != "fts5":
            self.skipTest("FTS5 nicht verfuegbar")
        conn = sqlite3.connect(str(self.lager.db))
        conn.execute("DROP TABLE lines_fts")
        conn.commit()
        conn.close()
        bericht = self.lager.indexiere()
        self.assertEqual(bericht["neu"], bericht["dateien"])
        self.assertTrue(self.lager.suche("zeichne_welt")[0])

    def test_zweiter_lauf_schreibt_nicht(self) -> None:
        revision = self.lager.abfrage("SELECT value FROM meta WHERE key = 'revision'")[0][0]
        stempel = self.lager.abfrage(
            "SELECT indexed_at FROM files WHERE path = ?", "simcore/src/world.c"
        )[0][0]
        vorher = self.lager.db.stat().st_mtime_ns
        bericht = self.lager.indexiere()
        self.assertEqual(bericht["status"], "unveraendert")
        self.assertEqual(bericht["neu"], 0)
        self.assertEqual(bericht["revision"], revision)
        self.assertEqual(
            self.lager.abfrage(
                "SELECT indexed_at FROM files WHERE path = ?", "simcore/src/world.c"
            )[0][0],
            stempel,
        )
        self.assertEqual(self.lager.db.stat().st_mtime_ns, vorher)

    def test_ausschluesse(self) -> None:
        self.lager.schreibe("host/build/ausschluss.c", "void NICHTINDEX(void) {}\n")
        self.lager.schreibe(".venv/lib/fremd.py", "NICHTINDEX = 1\n")
        self.lager.schreibe("legacy/alt.c", "void NICHTINDEX(void) {}\n")
        (self.lager.root / "host" / "bild.png").write_bytes(b"\x89PNG\r\n\x1a\n")
        (self.lager.root / "host" / "kaputt.bin").write_bytes(b"abc\x00def")
        self.lager.indexiere()
        self.assertEqual(self.lager.suche("NICHTINDEX")[0], [])
        pfade = {row[0] for row in self.lager.abfrage("SELECT path FROM files")}
        for aus in (
            "host/build/ausschluss.c",
            ".venv/lib/fremd.py",
            "legacy/alt.c",
            "host/bild.png",
            "host/kaputt.bin",
        ):
            self.assertNotIn(aus, pfade)

    def test_symbole_und_beziehungen(self) -> None:
        namen = {
            (row["name"], row["kind"])
            for row in self.lager.abfrage(
                "SELECT s.name, s.kind FROM symbols s JOIN files f ON f.id = s.file_id "
                "WHERE f.path = ?",
                "simcore/src/world.c",
            )
        }
        self.assertIn(("welt_tick", "funktion"), namen)
        include = self.lager.abfrage(
            "SELECT resolved, confidence FROM relations WHERE kind = 'include' AND target = ?",
            "world.h",
        )
        self.assertEqual(len(include), 1)
        self.assertEqual(include[0]["resolved"], "simcore/src/world.h")
        self.assertEqual(include[0]["confidence"], "hinweis")
        js = self.lager.abfrage(
            "SELECT resolved FROM relations WHERE kind = 'import' AND target = ?", "./start.mjs"
        )
        self.assertEqual([row["resolved"] for row in js], ["preview/start.mjs"])
        py = self.lager.abfrage(
            "SELECT resolved FROM relations WHERE kind = 'import' AND target = ?", "os"
        )
        self.assertEqual([row["resolved"] for row in py], [None])
        tests = self.lager.abfrage(
            "SELECT r.resolved FROM relations r JOIN files f ON f.id = r.file_id "
            "WHERE r.kind = 'test' AND f.path = ?",
            "simcore/src/world.c",
        )
        self.assertIn("cpp-core/tests/test_world.c", [row["resolved"] for row in tests])

    def test_kommandozeile(self) -> None:
        befehl = [sys.executable, str(HIER / "search_cli.py"), "--root", str(self.lager.root)]
        treffer = subprocess.run(
            befehl + ["--query", "zeichne_welt"], capture_output=True, text=True
        )
        self.assertEqual(treffer.returncode, 0, treffer.stderr)
        self.assertIn("host/world_view.c:2", treffer.stdout)
        leer = subprocess.run(
            befehl + ["--query", "gibtesnicht"], capture_output=True, text=True
        )
        self.assertEqual(leer.returncode, 1, leer.stderr)
        (self.lager.root / "preview/start.mjs").unlink()
        erst = subprocess.run(befehl + ["--index"], capture_output=True, text=True)
        self.assertEqual(erst.returncode, 0, erst.stderr)
        self.assertIn("1 geloescht", erst.stdout)
        zweit = subprocess.run(befehl + ["--index"], capture_output=True, text=True)
        self.assertIn("Index unveraendert", zweit.stdout)


if __name__ == "__main__":
    loader = unittest.TestLoader()
    suite = loader.loadTestsFromModule(sys.modules[__name__])
    try:
        import search_tests_fallback

        suite.addTests(loader.loadTestsFromModule(search_tests_fallback))
    except ImportError:
        pass
    ergebnis = unittest.TextTestRunner(verbosity=2).run(suite)
    raise SystemExit(0 if ergebnis.wasSuccessful() else 1)
