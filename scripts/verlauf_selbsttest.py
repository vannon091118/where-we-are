#!/usr/bin/env python3
"""Selbsttest fuer den Verlauf: Layouts, Blockaden, Digest, Reparatur.

Ein parametrisierter Job-Builder schreibt Manifest, `meta.json` und optional
`result.md`; jeder Fall ist eine Zeile statt eines eigenen Baums. Hermetisch
im Temp-Verzeichnis.
"""
from __future__ import annotations

import json
import tempfile
from pathlib import Path

from preflight_verlauf import DOKUMENTE, KOPF, TRENNER, VERLAUF, check, sammeln
from verlauf_daten import JOBS, KOMPRESSION, scan


def _job(root: Path, lauf: str, nr: str = "", *, manifest: dict, meta: dict | None = None,
         result: bool = True, archiv: bool = False, flach: bool = False) -> Path:
    lauf_ordner = root / JOBS / ("jobs" if archiv else "") / lauf
    ordner = lauf_ordner if flach else lauf_ordner / "jobs" / nr
    ordner.mkdir(parents=True, exist_ok=True)
    (lauf_ordner / "manifest.json").write_text(json.dumps(manifest), encoding="utf-8")
    (ordner / "meta.json").write_text(
        json.dumps(meta if meta is not None else {"rolle": "distill", "id": int(lauf), "exit": 0}),
        encoding="utf-8",
    )
    if result:
        (ordner / "result.md").write_text(f"report {lauf}", encoding="utf-8")
    return ordner


def _scan(root: Path) -> tuple[dict[str, dict], list[str]]:
    gefunden, fehler = scan(root)
    return {eintrag["id"]: eintrag for eintrag in gefunden}, fehler


def _bloecke(root: Path) -> list[str]:
    out: list[str] = []
    check(root, out)
    return out


def self_test() -> None:
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        (root / "docs" / "00-governance").mkdir(parents=True)
        (root / VERLAUF).write_text(f"# Verlauf\n\n{KOPF}\n{TRENNER}\n", encoding="utf-8")
        (root / KOMPRESSION).mkdir(parents=True)
        probe = root / KOMPRESSION / "2026-12-03-0817-thema.md"
        probe.write_text("verdichteter Inhalt", encoding="utf-8")

        # Drei echte Layouts: verschachtelt, flach, Archiv.
        _job(root, "7", "003", manifest={
            "run": 7, "beendet": "2026-12-03T08:00:00Z",
            "jobs": [{"nr": "003", "rolle": "distill"}],
        })
        _job(root, "9", manifest={"run": 9, "jobs": [{"nr": "001", "rolle": "distill"}]},
             flach=True, meta={"rolle": "distill", "id": 9, "exit": 96})
        _job(root, "6", "003", archiv=True, manifest={
            "run": 6, "status": "success",
            "jobs": [{"nr": "003", "rolle": "distill", "exit": 0}],
        })

        ids, fehler = _scan(root)
        assert fehler == [], fehler
        assert set(ids) == {"K-2026-12-03-0817-thema", "D-7-003", "D-9-001", "D-6-003"}, ids
        assert ids["D-7-003"]["datum"] == "2026-12-03"
        assert ids["D-7-003"]["status"] == "ok"
        assert ids["D-9-001"]["status"] == "exit=96"

        assert len(_bloecke(root)) == 4
        assert sammeln(root) == 0
        assert "verdichteter Inhalt" in (root / DOKUMENTE / "K-2026-12-03-0817-thema.md").read_text(
            encoding="utf-8"
        )
        assert _bloecke(root) == []
        assert sammeln(root) == 0

        # Inhalt, Kopf, Titel und Zeile sind an das Artefakt gebunden.
        probe.write_text("geaenderter Inhalt", encoding="utf-8")
        assert any("veraltet" in item for item in _bloecke(root))
        probe.write_text("verdichteter Inhalt", encoding="utf-8")
        doc = root / DOKUMENTE / "K-2026-12-03-0817-thema.md"
        inhalt = doc.read_text(encoding="utf-8")
        datum = next(
            (z.split(": ", 1)[1] for z in inhalt.splitlines() if z.startswith("- Datum: ")),
            "",
        )
        doc.write_text(inhalt.replace(f"- Datum: {datum}", "- Datum: 1999-01-01"),
                       encoding="utf-8")
        assert any("Kopf Datum" in item for item in _bloecke(root))
        assert sammeln(root) == 0
        assert _bloecke(root) == []
        text = (root / VERLAUF).read_text(encoding="utf-8")
        (root / VERLAUF).write_text(text.replace("| fertig |", "| erfunden |"), encoding="utf-8")
        assert any("Verlaufszeile" in item for item in _bloecke(root))
        assert sammeln(root) == 0
        assert _bloecke(root) == []
        doc.write_text(doc.read_text(encoding="utf-8").replace("# K-2026-12-03-0817-thema", "# irgendwas", 1),
                       encoding="utf-8")
        assert any("Titel" in item for item in _bloecke(root))
        assert sammeln(root) == 0
        assert _bloecke(root) == []

        # Verwaiste Zeile, doppelte ID und falsche Spaltenzahl.
        text = (root / VERLAUF).read_text(encoding="utf-8")
        weg = ("| K-2026-12-03-9999-weg | 2026-12-03 | Kompression | x | fertig | "
               "[verlauf/K-2026-12-03-9999-weg.md](../../verlauf/K-2026-12-03-9999-weg.md) |\n")
        (root / VERLAUF).write_text(text + weg, encoding="utf-8")
        assert any("9999-weg" in item for item in _bloecke(root))
        assert sammeln(root) == 0
        assert "9999-weg" not in (root / VERLAUF).read_text(encoding="utf-8")
        doppelt = "| K-1 | x | x | x | x | x |\n"
        (root / VERLAUF).write_text(text + doppelt + doppelt, encoding="utf-8")
        assert any("doppelt" in item for item in _bloecke(root))
        (root / VERLAUF).write_text(text + "| K-1 | x | x |\n", encoding="utf-8")
        assert any("Spalten" in item for item in _bloecke(root))
        (root / VERLAUF).write_text(text, encoding="utf-8")

        # Zeile mit anderem Leerraum und falscher Art bleibt reparierbar.
        kaputt = text.replace("| Kompression |", "|  Kompression  |").replace("| fertig |", "| erfunden |")
        (root / VERLAUF).write_text(kaputt, encoding="utf-8")
        assert _bloecke(root)
        assert sammeln(root) == 0
        assert _bloecke(root) == []

        # Laufend: mit Ergebnis blockt, ohne Ergebnis still; Job ohne Ergebnis still.
        _job(root, "12", "001", manifest={
            "run": 12, "status": "running", "jobs": [{"nr": "001", "rolle": "distill"}],
        })
        _, fehler = _scan(root)
        assert "D-12-001" not in _scan(root)[0]
        assert any("laeuft noch" in item for item in fehler), fehler
        (root / JOBS / "12" / "jobs" / "001" / "result.md").unlink()
        assert _scan(root)[1] == []
        _job(root, "14", "001", manifest={
            "run": 14, "beendet": "2026-12-03T09:00:00Z",
            "jobs": [{"nr": "001", "rolle": "distill"}],
        }, result=False)
        assert "D-14-001" not in _scan(root)[0]
        assert not any("14" in item for item in _scan(root)[1])

        # Unlesbare Artefakte und Manifeste sind benannte Blockaden, kein Absturz.
        (root / KOMPRESSION / "2026-12-03-9999-kaputt.md").write_bytes(b"\xff\xfe")
        assert any("unlesbar" in item for item in _bloecke(root))
        assert sammeln(root) == 1
        (root / KOMPRESSION / "2026-12-03-9999-kaputt.md").unlink()
        _job(root, "21", "001", manifest={"run": 21, "jobs": [{"nr": "001", "rolle": "distill"}]})
        (root / JOBS / "21" / "manifest.json").write_text("kaputt {", encoding="utf-8")
        assert "D-21-001" not in _scan(root)[0]
        assert any("unlesbar" in item for item in _scan(root)[1])

        # Manifest-Status schlaegt veraltetes meta.exit.
        _job(root, "13", "001", manifest={
            "run": 13, "status": "completed_with_errors",
            "jobs": [{"nr": "001", "rolle": "distill", "status": "fehler"}],
        })
        assert "D-13-001" not in _scan(root)[0]
        assert any("fehlerhaft" in item for item in _scan(root)[1])

        # Mehr-Job-Lauf: Ordner ausserhalb des Manifests ist eine Blockade.
        fremd = _job(root, "31", "004", manifest={
            "run": 31, "jobs": [{"nr": "001", "rolle": "distill"}],
        })
        ids, fehler = _scan(root)
        assert "D-31-004" not in ids
        assert any("Job 004 nicht im Manifest" in item for item in fehler), fehler
        (fremd / "meta.json").unlink()
        (fremd / "result.md").unlink()
        fremd.rmdir()

        _job(root, "32", "002", manifest={
            "run": 32, "jobs": [
                {"nr": "001", "rolle": "distill"}, {"nr": "002", "rolle": "distill"},
            ],
        })
        ids, fehler = _scan(root)
        assert "D-32-002" in ids and not any("32" in item for item in fehler), (ids, fehler)

        # Manifest ohne jobs-Liste blockt; die Ordnerliste ist kein Ersatz (A-38).
        _job(root, "33", manifest={"run": 33, "beendet": "2026-12-03T10:00:00Z"}, flach=True)
        ids, fehler = _scan(root)
        assert "D-33-" not in " ".join(ids)
        assert any("Manifest ohne jobs-Liste" in item for item in fehler), fehler
        _job(root, "36", "001", manifest={"run": 36, "beendet": "2026-12-03T10:30:00Z"})
        _job(root, "36", "002", manifest={"run": 36, "beendet": "2026-12-03T10:30:00Z"})
        ids, fehler = _scan(root)
        assert not any(id_.startswith("D-36-") for id_ in ids), ids
        assert any("Manifest ohne jobs-Liste" in item for item in fehler), fehler

        # A-37: `run: 7` in `007/` ist derselbe Lauf, kein stilles Verwerfen.
        _job(root, "007", "001", manifest={
            "run": 7, "beendet": "2026-12-03T10:40:00Z",
            "jobs": [{"nr": "001", "rolle": "distill"}],
        })
        ids, fehler = _scan(root)
        assert "D-7-001" in ids, ids
        assert not any("007" in item for item in fehler), fehler

        # A-37: widersprechende Nummer im Lauf-Ordner ist eine benannte Blockade.
        _job(root, "038", "001", manifest={
            "run": 39, "beendet": "2026-12-03T10:50:00Z",
            "jobs": [{"nr": "001", "rolle": "distill"}],
        })
        ids, fehler = _scan(root)
        assert "D-39-001" not in ids
        assert any("run 39 passt nicht zum Ordner 038" in item for item in fehler), fehler

        # Flacher Lauf mit mehreren Jobs ist ebenfalls eine Blockade.
        _job(root, "34", manifest={
            "run": 34, "jobs": [{"nr": "001", "rolle": "distill"}, {"nr": "002", "rolle": "distill"}],
        }, flach=True)
        assert any("flacher Lauf mit mehreren Jobs" in item for item in _scan(root)[1])

        # Ein Manifest im Job-Ordner ist kein Lauf und wird nicht doppelt gezaehlt.
        (root / JOBS / "7" / "jobs" / "003" / "manifest.json").write_text(
            '{"nr": "003"}', encoding="utf-8"
        )
        ids, fehler = _scan(root)
        assert "D-7-003" in ids and len(ids) == len(set(ids)), ids
        assert not any("jobs/003" in item for item in fehler), fehler

        bool_pfad = root / JOBS / "true" / "jobs" / "001"
        bool_pfad.mkdir(parents=True)
        (root / JOBS / "true" / "manifest.json").write_text(
            '{"run": true, "jobs": [{"nr": "001", "rolle": "distill"}]}', encoding="utf-8"
        )
        (bool_pfad / "meta.json").write_text(
            '{"rolle": "distill", "id": 1, "exit": 0}', encoding="utf-8"
        )
        (bool_pfad / "result.md").write_text("report", encoding="utf-8")
        ids, fehler = _scan(root)
        assert not any(id_.startswith("D-1-") for id_ in ids), ids
        assert any("run darf kein bool sein" in item for item in fehler), fehler

        # A-43: `run: true` ist kein Lauf 1; meta ohne exit bleibt benannt.
        _job(root, "35", "001", manifest={
            "run": 35, "beendet": "2026-12-03T11:00:00Z",
            "jobs": [{"nr": "001", "rolle": "distill"}],
        }, meta={"rolle": "distill", "id": 35})
        ids, fehler = _scan(root)
        assert "D-35-001" not in ids
        assert any("ohne exit" in item for item in fehler), fehler
    print("preflight_verlauf: Selbsttest bestanden")
