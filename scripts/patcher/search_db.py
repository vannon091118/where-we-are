#!/usr/bin/env python3
"""SQLite-Ablage der Patch-Suche: Dateien, Zeilen, Symbole, Beziehungen.

FTS5 wird genutzt, wenn die lokale SQLite-Fassung es kann. Sonst laeuft ein
benannter Fallback ohne Volltextindex; jede Ausgabe nennt ihn ausdruecklich.
"""
from __future__ import annotations

import sqlite3
from datetime import datetime, timezone
from pathlib import Path

SCHEMA_VERSION = 1
TEXT_LIMIT = 4000
MODI = {"fts5", "fallback"}


def stempel() -> str:
    return datetime.now(timezone.utc).isoformat(timespec="seconds")


def _ddl(mode: str) -> list[str]:
    saetze = [
        "CREATE TABLE meta(key TEXT PRIMARY KEY, value TEXT NOT NULL)",
        "CREATE TABLE files(id INTEGER PRIMARY KEY, path TEXT NOT NULL UNIQUE, "
        "content_hash TEXT NOT NULL, line_count INTEGER NOT NULL, indexed_at TEXT NOT NULL)",
        "CREATE TABLE lines(id INTEGER PRIMARY KEY, file_id INTEGER NOT NULL, "
        "line_no INTEGER NOT NULL, text TEXT NOT NULL)",
        "CREATE INDEX lines_datei ON lines(file_id)",
        "CREATE TABLE symbols(id INTEGER PRIMARY KEY, file_id INTEGER NOT NULL, "
        "line_no INTEGER NOT NULL, name TEXT NOT NULL, kind TEXT NOT NULL)",
        "CREATE INDEX symbols_datei ON symbols(file_id)",
        "CREATE TABLE relations(id INTEGER PRIMARY KEY, file_id INTEGER NOT NULL, "
        "line_no INTEGER NOT NULL, kind TEXT NOT NULL, target TEXT NOT NULL, "
        "resolved TEXT, confidence TEXT NOT NULL)",
        "CREATE INDEX relations_datei ON relations(file_id)",
    ]
    if mode == "fts5":
        saetze.append(
            "CREATE VIRTUAL TABLE lines_fts USING fts5("
            "text, tokenize='unicode61 remove_diacritics 2')"
        )
    return saetze


def fts5_verfuegbar(conn: sqlite3.Connection) -> bool:
    try:
        conn.execute("CREATE VIRTUAL TABLE temp.fts_probe USING fts5(x)")
        conn.execute("DROP TABLE temp.fts_probe")
        return True
    except sqlite3.Error:
        return False


def meta_lesen(conn: sqlite3.Connection) -> dict[str, str]:
    try:
        return {row["key"]: row["value"] for row in conn.execute("SELECT key, value FROM meta")}
    except sqlite3.Error:
        return {}


def schreibe_meta(conn: sqlite3.Connection, werte: dict[str, str]) -> None:
    conn.executemany(
        "INSERT INTO meta(key, value) VALUES(?, ?) "
        "ON CONFLICT(key) DO UPDATE SET value = excluded.value",
        sorted(werte.items()),
    )


def _raeume(conn: sqlite3.Connection) -> None:
    for name in ("lines_fts", "relations", "symbols", "lines", "files", "meta"):
        conn.execute(f"DROP TABLE IF EXISTS {name}")


def oeffne(
    pfad: Path, fallback: bool = False, force_new: bool = False
) -> tuple[sqlite3.Connection, str]:
    pfad = Path(pfad)
    pfad.parent.mkdir(parents=True, exist_ok=True)
    conn = sqlite3.connect(str(pfad))
    conn.row_factory = sqlite3.Row
    conn.execute("PRAGMA foreign_keys = ON")
    meta = {} if force_new else meta_lesen(conn)
    mode = meta.get("mode")
    if (
        not force_new
        and meta.get("schema_version") == str(SCHEMA_VERSION)
        and mode in MODI
        and not (fallback and mode != "fallback")
        and (mode == "fallback" or _fts_tabelle(conn))
    ):
        return conn, str(mode)
    gewaehlt = "fallback" if fallback or not fts5_verfuegbar(conn) else "fts5"
    _raeume(conn)
    for satz in _ddl(gewaehlt):
        conn.execute(satz)
    schreibe_meta(
        conn, {"schema_version": str(SCHEMA_VERSION), "mode": gewaehlt, "revision": "0"}
    )
    conn.commit()
    return conn, gewaehlt


def _fts_tabelle(conn: sqlite3.Connection) -> bool:
    return conn.execute(
        "SELECT 1 FROM sqlite_master WHERE type = 'table' AND name = 'lines_fts'"
    ).fetchone() is not None


def bestand(conn: sqlite3.Connection) -> dict[str, str]:
    return {row["path"]: row["content_hash"] for row in conn.execute("SELECT path, content_hash FROM files")}


def _raeume_datei(conn: sqlite3.Connection, mode: str, file_id: int) -> None:
    if mode == "fts5":
        ids = [row["id"] for row in conn.execute("SELECT id FROM lines WHERE file_id = ?", (file_id,))]
        conn.executemany("DELETE FROM lines_fts WHERE rowid = ?", [(i,) for i in ids])
    for tabelle in ("symbols", "relations", "lines"):
        conn.execute(f"DELETE FROM {tabelle} WHERE file_id = ?", (file_id,))


def entferne_datei(conn: sqlite3.Connection, mode: str, rel: str) -> bool:
    row = conn.execute("SELECT id FROM files WHERE path = ?", (rel,)).fetchone()
    if row is None:
        return False
    _raeume_datei(conn, mode, row["id"])
    conn.execute("DELETE FROM files WHERE id = ?", (row["id"],))
    return True


def ersetze_datei(
    conn: sqlite3.Connection,
    mode: str,
    rel: str,
    digest: str,
    zeilen: list[str],
    symbole: list[tuple[int, str, str]],
    beziehungen: list[tuple[int, str, str, str | None]],
    zeit: str,
) -> int:
    row = conn.execute("SELECT id FROM files WHERE path = ?", (rel,)).fetchone()
    if row is None:
        cursor = conn.execute(
            "INSERT INTO files(path, content_hash, line_count, indexed_at) VALUES(?, ?, ?, ?)",
            (rel, digest, len(zeilen), zeit),
        )
        file_id = int(cursor.lastrowid)
    else:
        file_id = int(row["id"])
        _raeume_datei(conn, mode, file_id)
        conn.execute(
            "UPDATE files SET content_hash = ?, line_count = ?, indexed_at = ? WHERE id = ?",
            (digest, len(zeilen), zeit, file_id),
        )
    ids = []
    for nummer, text in enumerate(zeilen, 1):
        cursor = conn.execute(
            "INSERT INTO lines(file_id, line_no, text) VALUES(?, ?, ?)",
            (file_id, nummer, text[:TEXT_LIMIT]),
        )
        ids.append((int(cursor.lastrowid), text[:TEXT_LIMIT]))
    conn.executemany(
        "INSERT INTO symbols(file_id, line_no, name, kind) VALUES(?, ?, ?, ?)",
        [(file_id, nummer, name, art) for nummer, name, art in symbole],
    )
    conn.executemany(
        "INSERT INTO relations(file_id, line_no, kind, target, resolved, confidence) "
        "VALUES(?, ?, ?, ?, ?, ?)",
        [(file_id, nummer, art, ziel, aufgeloest, "hinweis") for nummer, art, ziel, aufgeloest in beziehungen],
    )
    if mode == "fts5":
        conn.executemany("INSERT INTO lines_fts(rowid, text) VALUES(?, ?)", ids)
    return file_id


def erhoehe_revision(conn: sqlite3.Connection) -> int:
    aktuell = int(meta_lesen(conn).get("revision", "0") or 0)
    neu = aktuell + 1
    schreibe_meta(conn, {"revision": str(neu)})
    return neu


def zaehle(conn: sqlite3.Connection) -> dict[str, object]:
    def anzahl(sql: str) -> int:
        return int(conn.execute(sql).fetchone()[0])

    meta = meta_lesen(conn)
    return {
        "dateien": anzahl("SELECT COUNT(*) FROM files"),
        "zeilen": anzahl("SELECT COUNT(*) FROM lines"),
        "symbole": anzahl("SELECT COUNT(*) FROM symbols"),
        "beziehungen": anzahl("SELECT COUNT(*) FROM relations"),
        "revision": meta.get("revision", "0"),
        "mode": meta.get("mode", "?"),
    }


def self_test() -> None:
    import tempfile

    with tempfile.TemporaryDirectory() as tmp:
        db = Path(tmp) / "index.sqlite3"
        conn, mode = oeffne(db)
        assert mode in MODI
        assert zaehle(conn)["dateien"] == 0
        ersetze_datei(conn, mode, "a.c", "hash", ["int a;"], [(1, "a", "variable")], [], stempel())
        conn.commit()
        assert bestand(conn) == {"a.c": "hash"}
        entferne_datei(conn, mode, "a.c")
        conn.commit()
        assert bestand(conn) == {}
        conn.close()
        zwang, zwang_mode = oeffne(db, fallback=True)
        assert zwang_mode == "fallback"
        zwang.close()
        print("search_db: Selbsttest bestanden")


if __name__ == "__main__":
    self_test()
