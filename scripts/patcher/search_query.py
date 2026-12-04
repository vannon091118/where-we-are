#!/usr/bin/env python3
"""Suche im Index: FTS5 oder benannter Fallback, immer mit Kontext."""
from __future__ import annotations

import re
import sqlite3

WORT = re.compile(r"[^\W_]+", re.UNICODE)
SUCH_SQL = """
SELECT f.path AS path, l.line_no AS line_no, l.text AS text, l.file_id AS file_id
FROM lines_fts
JOIN lines l ON l.id = lines_fts.rowid
JOIN files f ON f.id = l.file_id
WHERE lines_fts MATCH ?
ORDER BY f.path, l.line_no
LIMIT ?
"""


def woerter(text: str) -> list[str]:
    return WORT.findall(text)


def fts_ausdruck(query: str) -> str | None:
    teile = woerter(query)
    if not teile:
        return None
    return " AND ".join(f'"{teil}"*' for teil in teile)


def _passt(text: str, teile: list[str]) -> bool:
    vorhanden = [wort.casefold() for wort in woerter(text)]
    return all(
        any(wort.startswith(teil.casefold()) for wort in vorhanden) for teil in teile
    )


def suche(
    conn: sqlite3.Connection, mode: str, query: str, limit: int = 20, context: int = 1
) -> list[dict[str, object]]:
    teile = woerter(query)
    if not teile:
        raise ValueError("Leere Suchanfrage: es gibt kein Wort zum Suchen.")
    grenze = max(1, limit)
    if mode == "fts5":
        rows = conn.execute(SUCH_SQL, (fts_ausdruck(query), grenze)).fetchall()
    else:
        rows = []
        for row in conn.execute(
            "SELECT f.path AS path, l.line_no AS line_no, l.text AS text, l.file_id AS file_id "
            "FROM lines l JOIN files f ON f.id = l.file_id ORDER BY f.path, l.line_no"
        ):
            if _passt(row["text"], teile):
                rows.append(row)
                if len(rows) >= grenze:
                    break
    treffer: list[dict[str, object]] = []
    for row in rows:
        umgebung = conn.execute(
            "SELECT line_no, text FROM lines WHERE file_id = ? AND line_no BETWEEN ? AND ? "
            "ORDER BY line_no",
            (row["file_id"], row["line_no"] - context, row["line_no"] + context),
        ).fetchall()
        treffer.append(
            {
                "pfad": row["path"],
                "zeile": row["line_no"],
                "text": row["text"],
                "kontext": [(k["line_no"], k["text"]) for k in umgebung],
            }
        )
    return treffer


def formatiere(treffer: list[dict[str, object]], mode: str) -> str:
    kopf = f"{len(treffer)} Treffer"
    if mode == "fallback":
        kopf += " (FALLBACK ohne FTS5: zeilenweise Suche, kein Volltextindex)"
    zeilen = [kopf]
    for eintrag in treffer:
        zeilen.append("")
        zeilen.append(f"{eintrag['pfad']}:{eintrag['zeile']}")
        for nummer, text in eintrag["kontext"]:
            marker = ">" if nummer == eintrag["zeile"] else " "
            zeilen.append(f"  {marker} {nummer:>5} | {text}")
    return "\n".join(zeilen)


def self_test() -> None:
    assert woerter("Grüße aus Köln") == ["Grüße", "aus", "Köln"]
    assert woerter("日本 語") == ["日本", "語"]
    assert fts_ausdruck("welt tick") == '"welt"* AND "tick"*'
    assert fts_ausdruck("  ") is None
    assert _passt("void welt_tick(void)", ["welt"])
    assert not _passt("void welt_tick(void)", ["zeichne"])
    print("search_query: Selbsttest bestanden")


if __name__ == "__main__":
    self_test()
