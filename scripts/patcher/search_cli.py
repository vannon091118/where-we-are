#!/usr/bin/env python3
"""Kommandozeile der lokalen Patch-Suche.

Aufruf: `python3 scripts/patcher/search_cli.py --query "..."` oder ueber
`make patch-search QUERY="..."`. Ein Suchlauf aktualisiert den Index vorher
inkrementell; unveraenderte Dateien werden nicht neu geschrieben.
"""
from __future__ import annotations

import argparse
import sys
import time
from pathlib import Path

HIER = str(Path(__file__).resolve().parent)
if HIER not in sys.path:
    sys.path.insert(0, HIER)

import search_config
import search_db
import search_index
import search_query


def _planer() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        prog="patch-search",
        description="Lokale, inkrementelle Suche ueber den Repository-Index.",
    )
    parser.add_argument("--root", default=".", help="Repository-Wurzel (Standard: .)")
    parser.add_argument("--db", help="Datenbankdatei; Standard ist .git/patch-search/index.sqlite3")
    parser.add_argument("--query", "-q", help="Suchbegriff")
    parser.add_argument("--index", action="store_true", help="Index nur aktualisieren")
    parser.add_argument("--stats", action="store_true", help="Zahlen des Index ausgeben")
    parser.add_argument("--related", metavar="PFAD", help="Suchhinweise zu einer Datei")
    parser.add_argument("--context", type=int, default=1, help="Kontextzeilen je Treffer")
    parser.add_argument("--limit", type=int, default=20, help="hoechstens so viele Treffer")
    parser.add_argument("--fallback", action="store_true", help="Fallback ohne FTS5 erzwingen")
    parser.add_argument("--no-refresh", action="store_true", help="Index vor der Suche nicht anfassen")
    return parser


def _verwandt(conn, pfad: str) -> int:
    rows = conn.execute(
        "SELECT kind, line_no, target, resolved FROM relations WHERE file_id = "
        "(SELECT id FROM files WHERE path = ?) ORDER BY line_no, kind",
        (pfad,),
    ).fetchall()
    print(f"{len(rows)} Suchhinweise fuer {pfad} (kein Compiler-Graph):")
    for row in rows:
        ziel = row["resolved"] or row["target"]
        print(f"  {row['line_no']}: {row['kind']} -> {ziel}")
    return 0 if rows else 1


def main(argv: list[str] | None = None) -> int:
    args = _planer().parse_args(argv)
    root = Path(args.root).resolve()
    try:
        konfiguration = search_config.lade_konfiguration(root)
        pfad = Path(args.db) if args.db else search_config.datenbank_pfad(root)
        conn, mode = search_db.oeffne(pfad, fallback=args.fallback)
    except search_config.SuchFehler as exc:
        print(f"BLOCK: {exc}", file=sys.stderr)
        return 2
    try:
        if args.index or (args.query and not args.no_refresh):
            bericht = search_index.aktualisiere(
                conn, mode, search_index.sammle(root, konfiguration)
            )
            if args.index:
                print(
                    f"Index {bericht['status']}: {bericht['dateien']} Dateien, "
                    f"{bericht['neu']} neu, {bericht['geaendert']} geaendert, "
                    f"{bericht['geloescht']} geloescht, {bericht['unveraendert']} unveraendert "
                    f"(Modus {bericht['mode']}, Revision {bericht['revision']})"
                )
                if bericht["mode"] == "fallback":
                    print("Hinweis: lokales SQLite ohne FTS5; der Index nutzt den benannten Fallback.")
                if not args.query:
                    return 0
        if args.query:
            start = time.perf_counter()
            try:
                treffer = search_query.suche(
                    conn, mode, args.query, args.limit, max(0, args.context)
                )
            except ValueError as exc:
                print(f"FEHLER: {exc}", file=sys.stderr)
                return 2
            dauer = (time.perf_counter() - start) * 1000
            print(search_query.formatiere(treffer, mode))
            print()
            print(f"Abfrage: {args.query!r} in {dauer:.1f} ms")
            return 0 if treffer else 1
        if args.stats:
            zahlen = search_db.zaehle(conn)
            zusatz = " (Fallback ohne FTS5)" if zahlen["mode"] == "fallback" else ""
            print(f"Modus: {zahlen['mode']}{zusatz}")
            for schluessel in ("dateien", "zeilen", "symbole", "beziehungen", "revision"):
                print(f"{schluessel}: {zahlen[schluessel]}")
            return 0
        if args.related:
            return _verwandt(conn, args.related)
        _planer().print_help()
        return 2
    finally:
        conn.close()


if __name__ == "__main__":
    raise SystemExit(main())
