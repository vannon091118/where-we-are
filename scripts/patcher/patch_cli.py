#!/usr/bin/env python3
"""Kommandozeile fuer Patch-Format und Transaktion (Phase 2, nur lokal).

Kein Aufruf aus dem Makefile und keine Verknuepfung mit Commit oder Push.
"""
from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path

HIER = str(Path(__file__).resolve().parent)
if HIER not in sys.path:
    sys.path.insert(0, HIER)

import patch_parse
import patch_schema
import patch_tx


def _planer() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        prog="wpatch",
        description="Patch-Dateien pruefen und kontrolliert auf einen Arbeitsbaum anwenden.",
    )
    parser.add_argument("--schema", action="store_true", help="JSON-Schema ausgeben")
    unter = parser.add_subparsers(dest="befehl")
    pruefen = unter.add_parser("validate", help="nur pruefen, nichts anwenden")
    pruefen.add_argument("--patch", required=True)
    pruefen.add_argument("--max-binary-bytes", type=int, default=patch_schema.MAX_BINARY)
    anwenden = unter.add_parser("apply", help="in eine temporaere Kopie stagen und anwenden")
    anwenden.add_argument("--patch", required=True)
    anwenden.add_argument("--root", default=".")
    anwenden.add_argument("--dry-run", action="store_true")
    anwenden.add_argument("--journal")
    anwenden.add_argument("--report")
    anwenden.add_argument("--max-binary-bytes", type=int, default=patch_schema.MAX_BINARY)
    return parser


def _druck(daten: dict) -> None:
    print(json.dumps(daten, ensure_ascii=False, indent=2))


def main(argv: list[str] | None = None) -> int:
    parser = _planer()
    args = parser.parse_args(argv)
    if args.schema:
        sys.stdout.write(patch_schema.als_text())
        return 0
    if args.befehl is None:
        parser.print_help()
        return 2
    try:
        patch = patch_parse.lade(Path(args.patch))
    except patch_parse.PatchFehler as exc:
        _druck({"status": "rejected", "errors": exc.fehler, "checks": {"executed": False}})
        return 1
    if args.befehl == "validate":
        fehler = patch_parse.validiere(patch, args.max_binary_bytes)
        _druck(
            {
                "status": "valid" if not fehler else "invalid",
                "patch_id": patch.get("id"),
                "errors": fehler,
                "checks": {"declared": list(patch.get("checks") or []), "executed": False},
            }
        )
        return 0 if not fehler else 1
    report = patch_tx.wende_an(
        Path(args.root),
        patch,
        dry_run=args.dry_run,
        journal_pfad=args.journal,
        report_pfad=args.report,
        max_binary=args.max_binary_bytes,
    )
    _druck(report)
    return 0 if report["status"] in {"applied", "validated"} else 1


if __name__ == "__main__":
    raise SystemExit(main())
