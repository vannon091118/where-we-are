#!/usr/bin/env python3
"""Staging: Basis pruefen, Diffs anwenden, Ergebnisse isoliert ablegen."""
from __future__ import annotations

import hashlib
import sys
from pathlib import Path

HIER = str(Path(__file__).resolve().parent)
if HIER not in sys.path:
    sys.path.insert(0, HIER)

import patch_diff
import patch_io
import patch_parse
import patch_paths


def oeffentlich(eintrag: dict) -> dict:
    return {
        "index": eintrag["index"],
        "op": eintrag["op"],
        "path": eintrag["path"],
        "before_sha256": eintrag["before_sha256"],
        "after_sha256": eintrag["after_sha256"],
        "bytes_before": eintrag["bytes_before"],
        "bytes_after": eintrag["bytes_after"],
        "status": "staged",
    }


def plane(root: Path, ops: list[patch_parse.Operation], staging: Path, report: dict) -> list[dict]:
    eintraege: list[dict] = []
    for op in ops:
        try:
            ziel = patch_paths.zielpfad(root, op.pfad)
        except patch_paths.PfadFehler as exc:
            report["errors"].append(exc.als_fehler())
            continue
        vorhanden = ziel.exists() or ziel.is_symlink()
        ist_datei = ziel.is_file() if vorhanden else False
        if op.op in patch_parse.ANLEGEN:
            if vorhanden:
                report["errors"].append(
                    patch_io.fehler("file_exists", f"Datei existiert bereits: {op.pfad}", op.pfad)
                )
                continue
            basis_daten = b""
        else:
            if not vorhanden:
                report["errors"].append(
                    patch_io.fehler("file_missing", f"Datei fehlt: {op.pfad}", op.pfad)
                )
                continue
            if not ist_datei:
                report["errors"].append(
                    patch_io.fehler("not_a_file", f"keine regulaere Datei: {op.pfad}", op.pfad)
                )
                continue
            try:
                basis_daten = ziel.read_bytes()
            except OSError as exc:
                report["errors"].append(
                    patch_io.fehler("io", f"nicht lesbar: {exc}", op.pfad)
                )
                continue
        vorher = hashlib.sha256(basis_daten).hexdigest()
        if vorher != op.base_sha256:
            report["errors"].append(
                patch_io.fehler(
                    "base_mismatch",
                    f"Ausgangshash passt nicht: erwartet {op.base_sha256[:12]}, "
                    f"gefunden {vorher[:12]}",
                    op.pfad,
                )
            )
            continue
        daten: bytes | None = None
        if op.text:
            try:
                basis_text = basis_daten.decode("utf-8")
            except UnicodeDecodeError:
                report["errors"].append(
                    patch_io.fehler("not_utf8", "Textoperation auf Nicht-UTF-8-Datei", op.pfad)
                )
                continue
            try:
                neu = patch_diff.anwenden(
                    basis_text, patch_diff.parse(op.diff or ""), op.pfad
                )
            except patch_diff.DiffFehler as exc:
                report["errors"].append(
                    patch_io.fehler("diff_mismatch", str(exc), op.pfad)
                )
                continue
            daten = neu.encode("utf-8")
        elif op.op in ("BINARY_ADD", "BINARY_REPLACE"):
            daten = op.payload
        nachher = hashlib.sha256(daten).hexdigest() if daten is not None else None
        staged = staging / "staged" / str(op.index)
        if daten is not None:
            staged.parent.mkdir(parents=True, exist_ok=True)
            staged.write_bytes(daten)
        eintrag = {
            "index": op.index,
            "op": op.op,
            "path": op.pfad,
            "ziel": ziel,
            "daten": daten,
            "staged": staged,
            "mode": (ziel.stat().st_mode & 0o777) if ist_datei else None,
            "before_sha256": vorher,
            "after_sha256": nachher,
            "bytes_before": len(basis_daten),
            "bytes_after": len(daten) if daten is not None else None,
            "had_file": ist_datei,
            "angefasst": False,
        }
        eintrag["oeffentlich"] = oeffentlich(eintrag)
        eintraege.append(eintrag)
        report["operations"].append(eintrag["oeffentlich"])
    return eintraege


def sichern(eintraege: list[dict], staging: Path, journal) -> None:
    for eintrag in eintraege:
        if not eintrag["had_file"]:
            continue
        daten = eintrag["ziel"].read_bytes()
        ziel = staging / "backup" / str(eintrag["index"])
        ziel.parent.mkdir(parents=True, exist_ok=True)
        ziel.write_bytes(daten)
        eintrag["backup"] = ziel
        journal.schreibe(
            "backup",
            index=eintrag["index"],
            path=eintrag["path"],
            sha256=hashlib.sha256(daten).hexdigest(),
        )


def self_test() -> None:
    arten = {"CREATE", "MODIFY", "DELETE", "BINARY_ADD", "BINARY_REPLACE", "BINARY_DELETE"}
    assert len(arten) == 6
    eintrag = {
        "index": 0,
        "op": "CREATE",
        "path": "a.c",
        "before_sha256": "x",
        "after_sha256": "y",
        "bytes_before": 0,
        "bytes_after": 2,
    }
    assert oeffentlich(eintrag)["status"] == "staged"
    print("patch_stage: Selbsttest bestanden")


if __name__ == "__main__":
    self_test()
