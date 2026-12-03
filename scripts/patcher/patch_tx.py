#!/usr/bin/env python3
"""Transaktionskern: Basispruefung, Commit, Journal, Rollback, Report.

Kein Schritt ruft eine Shell oder ein externes Programm auf. Die im Patch
deklarierten Pruefungen (`checks`) werden nur gemeldet, niemals ausgefuehrt.
Ein Abbruch jeder Art rollt zurueck; ein Report entsteht auch dann.
"""
from __future__ import annotations

import hashlib
import json
import os
import shutil
import sys
import tempfile
import time
from pathlib import Path

HIER = str(Path(__file__).resolve().parent)
if HIER not in sys.path:
    sys.path.insert(0, HIER)

import patch_io
import patch_parse
import patch_paths
import patch_schema
import patch_stage
import search_config
from patch_io import Journal, atomar_schreiben, eltern_anlegen, wiederherstellen


def _bericht(root: Path, patch: dict, dry_run: bool) -> dict:
    return {
        "report_version": 1,
        "format": patch.get("format") if isinstance(patch, dict) else None,
        "schema_version": patch.get("schema_version") if isinstance(patch, dict) else None,
        "patch_id": patch.get("id") if isinstance(patch, dict) else None,
        "status": "rejected",
        "dry_run": dry_run,
        "root": str(root),
        "base_revision": {
            "expected": patch.get("base_revision") if isinstance(patch, dict) else None,
            "actual": None,
            "checked": False,
        },
        "operations": [],
        "counts": {},
        "touched": [],
        "planned_paths": [],
        "errors": [],
        "notes": [],
        "journal": [],
        "checks": {
            "declared": list(patch.get("checks") or []) if isinstance(patch, dict) else [],
            "executed": False,
        },
    }


def _uebernehmen(report: dict, patch: dict) -> None:
    report["format"] = patch.get("format")
    report["schema_version"] = patch.get("schema_version")
    report["patch_id"] = patch.get("id")
    report["base_revision"]["expected"] = patch.get("base_revision")
    report["checks"]["declared"] = list(patch.get("checks") or [])


def _journal_standard(root: Path, patch: dict) -> Path:
    verzeichnis = search_config.git_verzeichnis(root)
    basis = (
        verzeichnis / "patch-search" / "journal"
        if verzeichnis is not None
        else root / ".wpatch-journal"
    )
    roh = str(patch.get("id") or "patch")
    kennung = "".join(z if (z.isalnum() or z in "-._") else "_" for z in roh)[:64]
    return basis / f"{kennung}-{time.strftime('%Y%m%dT%H%M%S')}-{os.getpid()}.jsonl"


def _basis(root: Path, patch: dict, report: dict) -> None:
    erwartet = patch.get("base_revision")
    ist = patch_paths.kopf_revision(root)
    report["base_revision"]["actual"] = ist
    report["base_revision"]["checked"] = ist is not None
    if ist is None:
        report["notes"].append("Keine Git-Basis gefunden; base_revision nicht geprueft.")
        return
    if ist != erwartet:
        report["errors"].append(
            patch_io.fehler(
                "base_revision_mismatch",
                f"Basis {str(erwartet)[:12]} ist nicht HEAD {ist[:12]}; der Patch gilt nur gegen seine Basis (evtl. bereits enthalten).",
            )
        )


def _pruefe_vor_wirkung(eintrag: dict) -> None:
    ziel = eintrag["ziel"]
    if eintrag["op"] in ("CREATE", "BINARY_ADD"):
        if ziel.exists() or ziel.is_symlink():
            raise OSError(f"Ziel inzwischen vorhanden: {eintrag['path']}")
        return
    if not ziel.is_file():
        raise OSError(f"Ziel inzwischen verschwunden: {eintrag['path']}")
    ist = hashlib.sha256(ziel.read_bytes()).hexdigest()
    if ist != eintrag["before_sha256"]:
        raise OSError(f"Ausgangshash vor dem Schreiben geaendert: {eintrag['path']}")


def _committen(root: Path, eintraege: list[dict], journal: Journal, zustand: dict) -> None:
    for eintrag in eintraege:
        _pruefe_vor_wirkung(eintrag)
        ziel = eintrag["ziel"]
        eintrag["angefasst"] = True
        if eintrag["op"] in ("DELETE", "BINARY_DELETE"):
            journal.schreibe(
                "delete",
                index=eintrag["index"],
                path=eintrag["path"],
                vorher=eintrag["before_sha256"],
            )
            os.unlink(ziel)
        else:
            zustand["verzeichnisse"].extend(eltern_anlegen(root, ziel))
            journal.schreibe(
                "write",
                index=eintrag["index"],
                path=eintrag["path"],
                sha256=eintrag["after_sha256"],
            )
            atomar_schreiben(ziel, eintrag["daten"], eintrag["mode"] or 0o644)
            ist = hashlib.sha256(ziel.read_bytes()).hexdigest()
            if ist != eintrag["after_sha256"]:
                raise OSError(f"Nachpruefung fehlgeschlagen fuer {eintrag['path']}")
        eintrag["oeffentlich"]["status"] = "ok"


def _zurueck(eintraege: list[dict], journal: Journal, report: dict, zustand: dict) -> None:
    probleme: list[dict] = []
    for eintrag in reversed(eintraege):
        if not eintrag.get("angefasst"):
            continue
        ziel = eintrag["ziel"]
        try:
            if eintrag["had_file"]:
                sicherung = eintrag.get("backup")
                if sicherung is None or not Path(sicherung).is_file():
                    raise OSError("Sicherung fehlt")
                wiederherstellen(ziel, Path(sicherung).read_bytes(), eintrag["mode"])
                ist = hashlib.sha256(ziel.read_bytes()).hexdigest()
                if ist != eintrag["before_sha256"]:
                    raise OSError("Wiederherstellung nicht byte-identisch")
            elif ziel.exists() or ziel.is_symlink():
                ziel.unlink()
            journal.schreibe("rollback", index=eintrag["index"], path=eintrag["path"])
            eintrag["oeffentlich"]["status"] = "rolled_back"
        except OSError as exc:
            probleme.append(
                patch_io.fehler(
                    "rollback_failed", f"{eintrag['path']}: {exc}", eintrag["path"]
                )
            )
            eintrag["oeffentlich"]["status"] = "rollback_failed"
    for verzeichnis in reversed(zustand["verzeichnisse"]):
        try:
            if verzeichnis.is_dir() and not any(verzeichnis.iterdir()):
                verzeichnis.rmdir()
        except OSError as exc:
            probleme.append(
                patch_io.fehler("rollback_failed", f"Verzeichnis {verzeichnis}: {exc}")
            )
    report["errors"].extend(probleme)
    report["status"] = "rollback_incomplete" if probleme else "rolled_back"


def _abschluss(report: dict, journal: Journal, report_pfad: Path | str | None) -> dict:
    report["journal"] = journal.eintraege
    angewandt = [eintrag for eintrag in report["operations"] if eintrag["status"] == "ok"]
    geplant = [eintrag for eintrag in report["operations"] if eintrag["status"] in ("ok", "staged")]
    grundlage = geplant if report.get("dry_run") else angewandt
    zaehlung = {
        "operations": len(grundlage),
        "created": 0,
        "modified": 0,
        "deleted": 0,
        "rolled_back": sum(
            1 for eintrag in report["operations"] if eintrag["status"] == "rolled_back"
        ),
    }
    for eintrag in grundlage:
        if eintrag["op"] in ("CREATE", "BINARY_ADD"):
            zaehlung["created"] += 1
        elif eintrag["op"] in ("DELETE", "BINARY_DELETE"):
            zaehlung["deleted"] += 1
        else:
            zaehlung["modified"] += 1
    report["counts"] = zaehlung
    report["touched"] = [eintrag["path"] for eintrag in angewandt]
    report["planned_paths"] = [eintrag["path"] for eintrag in report["operations"]]
    if report_pfad is not None:
        ziel = Path(report_pfad)
        ziel.parent.mkdir(parents=True, exist_ok=True)
        ziel.write_text(
            json.dumps(report, ensure_ascii=False, indent=2) + "\n", encoding="utf-8"
        )
        report["report_path"] = str(ziel)
    return report


def wende_an(
    root: Path,
    patch: dict | Path | str,
    *,
    dry_run: bool = False,
    journal_pfad: Path | str | None = None,
    report_pfad: Path | str | None = None,
    max_binary: int = patch_schema.MAX_BINARY,
) -> dict:
    root = Path(root).resolve()
    journal = Journal(journal_pfad)
    report = _bericht(root, patch if isinstance(patch, dict) else {}, dry_run)
    zustand: dict = {"verzeichnisse": []}
    staging = Path(tempfile.mkdtemp(prefix="wpatch-"))
    eintraege: list[dict] = []
    try:
        if isinstance(patch, (Path, str)):
            patch = patch_parse.lade(Path(patch))
        _uebernehmen(report, patch)
        if journal.pfad is None:
            journal.pfad = _journal_standard(root, patch)
        ops = patch_parse.plane(patch, max_binary)
        _basis(root, patch, report)
        if not report["errors"]:
            eintraege = patch_stage.plane(root, ops, staging, report)
        if report["errors"]:
            report["status"] = "rejected"
        elif dry_run:
            report["status"] = "validated"
        else:
            patch_stage.sichern(eintraege, staging, journal)
            try:
                _committen(root, eintraege, journal, zustand)
                report["status"] = "applied"
            except BaseException as exc:
                report["errors"].append(
                    patch_io.fehler("commit_failed", f"{type(exc).__name__}: {exc}")
                )
                try:
                    _zurueck(eintraege, journal, report, zustand)
                except Exception as rollback_exc:
                    report["errors"].append(
                        patch_io.fehler(
                            "rollback_failed", f"{type(rollback_exc).__name__}: {rollback_exc}"
                        )
                    )
                    report["status"] = "rollback_incomplete"
                if isinstance(exc, (KeyboardInterrupt, SystemExit)):
                    raise
    except patch_parse.PatchFehler as exc:
        report["errors"].extend(exc.fehler)
        report["status"] = "rejected"
    except patch_paths.PfadFehler as exc:
        report["errors"].append(exc.als_fehler())
        report["status"] = "rejected"
    except OSError as exc:
        report["errors"].append(patch_io.fehler("io", f"{type(exc).__name__}: {exc}"))
        report["status"] = "rejected"
    finally:
        shutil.rmtree(staging, ignore_errors=True)
    return _abschluss(report, journal, report_pfad)


def self_test() -> None:
    assert _bericht(Path("."), {"id": "x"}, True)["status"] == "rejected"
    leer = _abschluss(_bericht(Path("."), {}, False), Journal(), None)
    assert leer["counts"]["operations"] == 0 and leer["checks"]["executed"] is False
    assert leer["planned_paths"] == [] and leer["touched"] == []
    print("patch_tx: Selbsttest bestanden")


if __name__ == "__main__":
    self_test()
