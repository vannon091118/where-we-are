#!/usr/bin/env python3
"""Selbsttest fuer den Verlauf: Layouts, Blockaden, Digest, Prune.

Hermetisch im Temp-Verzeichnis; der Hauptbaum bleibt unberuehrt.
"""
from __future__ import annotations

import json
import tempfile
from pathlib import Path

from preflight_verlauf import DOKUMENTE, KOPF, TRENNER, VERLAUF, check, sammeln
from verlauf_daten import JOBS, KOMPRESSION, scan


def self_test() -> None:
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        (root / "docs" / "00-governance").mkdir(parents=True)
        (root / VERLAUF).write_text(f"# Verlauf\n\n{KOPF}\n{TRENNER}\n", encoding="utf-8")
        (root / KOMPRESSION).mkdir(parents=True)
        probe = root / KOMPRESSION / "2026-12-03-0817-thema.md"
        probe.write_text("verdichteter Inhalt", encoding="utf-8")

        def job(lauf: str, nr: str, flach: bool, exit_code: int) -> None:
            ordner = root / JOBS / lauf if flach else root / JOBS / lauf / "jobs" / nr
            ordner.mkdir(parents=True)
            (ordner / "meta.json").write_text(
                json.dumps({"rolle": "distill", "id": int(lauf), "exit": exit_code}),
                encoding="utf-8",
            )
            (ordner / "result.md").write_text(f"report {lauf}", encoding="utf-8")

        job("7", "003", False, 0)
        (root / JOBS / "7" / "manifest.json").write_text(
            '{"run": 7, "beendet": "2026-12-03T08:00:00Z"}', encoding="utf-8"
        )
        job("9", "001", True, 96)
        (root / JOBS / "9" / "manifest.json").write_text(
            '{"run": 9, "jobs": [{"nr": "001", "rolle": "distill"}]}', encoding="utf-8"
        )
        archiv = root / JOBS / "jobs" / "6" / "jobs" / "003"
        archiv.mkdir(parents=True)
        (archiv / "meta.json").write_text(
            '{"rolle": "distill", "id": 6, "exit": 0}', encoding="utf-8"
        )
        (archiv / "result.md").write_text("report 6", encoding="utf-8")
        (root / JOBS / "jobs" / "6" / "manifest.json").write_text(
            '{"run": 6, "status": "success", '
            '"jobs": [{"nr": "003", "rolle": "distill", "exit": 0}]}',
            encoding="utf-8",
        )

        gefunden, fehler = scan(root)
        assert fehler == [], fehler
        ids = {eintrag["id"]: eintrag for eintrag in gefunden}
        assert set(ids) == {"K-2026-12-03-0817-thema", "D-7-003", "D-9-001", "D-6-003"}, ids
        assert ids["D-7-003"]["datum"] == "2026-12-03"
        assert ids["D-7-003"]["status"] == "ok"
        assert ids["D-9-001"]["status"] == "exit=96"

        bloecke: list[str] = []
        check(root, bloecke)
        assert len(bloecke) == 4, bloecke
        assert sammeln(root) == 0
        dokument = (root / DOKUMENTE / "K-2026-12-03-0817-thema.md").read_text(encoding="utf-8")
        assert "verdichteter Inhalt" in dokument
        bloecke = []
        check(root, bloecke)
        assert bloecke == [], bloecke
        assert sammeln(root) == 0

        probe.write_text("geaenderter Inhalt", encoding="utf-8")
        bloecke = []
        check(root, bloecke)
        assert any("veraltet" in item for item in bloecke), bloecke

        # Kopfmanipulation im committeten Dokument muss blocken und reparierbar sein.
        probe.write_text("verdichteter Inhalt", encoding="utf-8")
        doc = root / DOKUMENTE / "K-2026-12-03-0817-thema.md"
        doc.write_text(
            doc.read_text(encoding="utf-8").replace("- Datum: 2026-12-03", "- Datum: 1999-01-01"),
            encoding="utf-8",
        )
        bloecke = []
        check(root, bloecke)
        assert any("Kopf Datum" in item for item in bloecke), bloecke
        assert sammeln(root) == 0
        bloecke = []
        check(root, bloecke)
        assert bloecke == [], bloecke

        # Eine manipulierte Tabellenzeile muss blocken und reparierbar sein.
        text = (root / VERLAUF).read_text(encoding="utf-8")
        luege = text.replace("| fertig |", "| erfunden |")
        assert luege != text
        (root / VERLAUF).write_text(luege, encoding="utf-8")
        bloecke = []
        check(root, bloecke)
        assert any("Verlaufszeile" in item and "Status" in item for item in bloecke), bloecke
        assert sammeln(root) == 0
        bloecke = []
        check(root, bloecke)
        assert bloecke == [], bloecke
        text = (root / VERLAUF).read_text(encoding="utf-8")

        doppelt = "| K-1 | x | x | x | x | x |\n"
        (root / VERLAUF).write_text(text + doppelt + doppelt, encoding="utf-8")
        bloecke = []
        check(root, bloecke)
        assert any("doppelt" in item for item in bloecke), bloecke
        (root / VERLAUF).write_text(text + "| K-1 | x | x |\n", encoding="utf-8")
        bloecke = []
        check(root, bloecke)
        assert any("Spalten" in item for item in bloecke), bloecke
        (root / VERLAUF).write_text(text, encoding="utf-8")

        # Laufender Job mit Ergebnis blockt sichtbar, ohne Ergebnis bleibt er still.
        job("12", "001", False, 0)
        (root / JOBS / "12" / "meta.json").write_text(
            '{"rolle": "distill", "id": 12}', encoding="utf-8"
        )
        (root / JOBS / "12" / "manifest.json").write_text(
            '{"run": 12, "status": "running"}', encoding="utf-8"
        )
        gefunden, fehler = scan(root)
        assert "D-12-001" not in {eintrag["id"] for eintrag in gefunden}
        assert any("laeuft noch" in item for item in fehler), fehler
        (root / JOBS / "12" / "jobs" / "001" / "result.md").unlink()
        gefunden, fehler = scan(root)
        assert fehler == [], fehler

        # Ein Job ohne result.md ist bewusst kein Verlaufseintrag, kein Fehler.
        ordner = root / JOBS / "14" / "jobs" / "001"
        ordner.mkdir(parents=True)
        (ordner / "meta.json").write_text(
            '{"rolle": "distill", "id": 14, "exit": 0}', encoding="utf-8"
        )
        (root / JOBS / "14" / "manifest.json").write_text(
            '{"run": 14, "beendet": "2026-12-03T09:00:00Z"}', encoding="utf-8"
        )
        gefunden, fehler = scan(root)
        assert "D-14-001" not in {eintrag["id"] for eintrag in gefunden}
        assert not any("14" in item for item in fehler), fehler

        # Unlesbare Datei ist eine benannte Blockade, kein Absturz.
        (root / KOMPRESSION / "2026-12-03-9999-kaputt.md").write_bytes(b"\xff\xfe")
        bloecke = []
        check(root, bloecke)
        assert any("unlesbar" in item for item in bloecke), bloecke
        assert sammeln(root) == 1
        (root / KOMPRESSION / "2026-12-03-9999-kaputt.md").unlink()

        # Zeile mit anderem Leerraum und falscher Art muss reparabel sein.
        text = (root / VERLAUF).read_text(encoding="utf-8")
        kaputt = text.replace("| Kompression |", "|  Kompression  |").replace(
            "| fertig |", "| erfunden |"
        )
        (root / VERLAUF).write_text(kaputt, encoding="utf-8")
        bloecke = []
        check(root, bloecke)
        assert bloecke, bloecke
        assert sammeln(root) == 0
        bloecke = []
        check(root, bloecke)
        assert bloecke == [], bloecke

        # Verwaiste Zeile ohne Dokument und Artefakt wird entfernt, nicht ignoriert.
        text = (root / VERLAUF).read_text(encoding="utf-8")
        (root / VERLAUF).write_text(
            text + "| K-2026-12-03-9999-weg | 2026-12-03 | Kompression | x | fertig | "
            "[verlauf/K-2026-12-03-9999-weg.md](../../verlauf/K-2026-12-03-9999-weg.md) |\n",
            encoding="utf-8",
        )
        bloecke = []
        check(root, bloecke)
        assert any("K-2026-12-03-9999-weg" in item for item in bloecke), bloecke
        assert sammeln(root) == 0
        assert "K-2026-12-03-9999-weg" not in (root / VERLAUF).read_text(encoding="utf-8")
        bloecke = []
        check(root, bloecke)
        assert bloecke == [], bloecke

        # Falscher Dokumenttitel blockt.
        doc = root / DOKUMENTE / "K-2026-12-03-0817-thema.md"
        doc.write_text(
            doc.read_text(encoding="utf-8").replace(
                "# K-2026-12-03-0817-thema", "# irgendwas", 1
            ),
            encoding="utf-8",
        )
        bloecke = []
        check(root, bloecke)
        assert any("Titel" in item for item in bloecke), bloecke
        assert sammeln(root) == 0
        bloecke = []
        check(root, bloecke)
        assert bloecke == [], bloecke

        # Unlesbares Manifest blockt, statt auf meta.exit zurueckzufallen.
        job("21", "001", False, 0)
        (root / JOBS / "21" / "manifest.json").write_text("kaputt {", encoding="utf-8")
        gefunden, fehler = scan(root)
        assert "D-21-001" not in {eintrag["id"] for eintrag in gefunden}
        assert any("unlesbar" in item for item in fehler), fehler

        # Fehlerhafter Job mit veraltetem exit=0 im Meta darf nicht als ok gelten.
        job("13", "001", False, 0)
        (root / JOBS / "13" / "manifest.json").write_text(
            '{"run": 13, "status": "completed_with_errors", ' +
            '"jobs": [{"nr": "001", "rolle": "distill", "status": "fehler"}]}',
            encoding="utf-8",
        )
        gefunden, fehler = scan(root)
        assert "D-13-001" not in {eintrag["id"] for eintrag in gefunden}
        assert any("fehlerhaft" in item for item in fehler), fehler
    print("preflight_verlauf: Selbsttest bestanden")
