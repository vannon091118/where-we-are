#!/usr/bin/env python3
"""Inkrementeller Index: Dateien, Symbole und heuristische Beziehungen.

Beziehungen sind Suchhinweise, kein Compiler-Graph: sie werden aus Textmustern
erkannt und mit `resolved` nur dann auf einen Pfad gelegt, wenn dieser Pfad im
Index existiert. Jede Beziehung traegt die Kennzeichnung `hinweis`.
"""
from __future__ import annotations

import hashlib
import posixpath
import re
import sys
from pathlib import Path
from typing import Any

HIER = str(Path(__file__).resolve().parent)
if HIER not in sys.path:
    sys.path.insert(0, HIER)

import search_config
import search_db

C_SUFFIXE = {".c", ".h", ".cc", ".cpp", ".cxx", ".hh", ".hpp", ".hxx"}
JS_SUFFIXE = {".js", ".mjs", ".cjs"}
TEST_MARKER = ("/tests/", "/test/", "/acceptance/", "/bench/")

C_STRUKTUR = re.compile(r"^\s*(?:typedef\s+)?(?:struct|enum|union)\s+([A-Za-z_]\w*)")
C_MAKRO = re.compile(r"^\s*#\s*define\s+([A-Za-z_]\w*)")
C_FUNKTION = re.compile(
    r"^\s*(?:static\s+|extern\s+|inline\s+|const\s+|unsigned\s+|signed\s+|struct\s+)*"
    r"[A-Za-z_][\w\s\*]*?\b([A-Za-z_]\w*)\s*\([^;]*\)\s*(?:\{|$)"
)
C_SCHLUESSEL = {
    "if", "for", "while", "switch", "return", "sizeof", "do", "else", "case", "typedef",
}
PY_FUNKTION = re.compile(r"^\s*(?:async\s+)?def\s+([A-Za-z_]\w*)")
PY_KLASSE = re.compile(r"^\s*class\s+([A-Za-z_]\w*)")
JS_FUNKTION = re.compile(
    r"^\s*(?:export\s+)?(?:default\s+)?(?:async\s+)?function\s+([A-Za-z_$][\w$]*)"
)
JS_KLASSE = re.compile(r"^\s*(?:export\s+)?(?:default\s+)?class\s+([A-Za-z_$][\w$]*)")
JS_PFEIL = re.compile(
    r"^\s*(?:export\s+)?(?:const|let|var)\s+([A-Za-z_$][\w$]*)\s*=\s*"
    r"(?:async\s*)?(?:\([^)]*\)|[A-Za-z_$][\w$]*)\s*=>"
)
MD_UEBERSCHRIFT = re.compile(r"^(#{1,6})\s+(.+?)\s*#*\s*$")
C_INCLUDE = re.compile(r"^\s*#\s*include\s*[<\"]([^>\"]+)[>\"]")
PY_IMPORT = re.compile(r"^\s*import\s+([\w.]+)")
PY_FROM = re.compile(r"^\s*from\s+([\w.]*)\s+import\s+")
JS_IMPORT = re.compile(r"^\s*import\s+(?:[^\"']*?\s+from\s+)?[\"']([^\"']+)[\"']")
JS_REQUIRE = re.compile(r"\b(?:require|import)\s*\(\s*[\"']([^\"']+)[\"']\s*\)")


def _lies(pfad: Path) -> tuple[str | None, str]:
    try:
        roh = pfad.read_bytes()
    except OSError as exc:
        raise search_config.SuchFehler(f"Datei nicht lesbar: {pfad} ({exc})") from exc
    if b"\x00" in roh[:8192]:
        return None, ""
    return hashlib.sha256(roh).hexdigest(), roh.decode("utf-8", "replace")


def _zeilen(text: str) -> list[str]:
    return [zeile[: search_db.TEXT_LIMIT] for zeile in text.splitlines()]


def sammle(root: Path, konfiguration: dict[str, Any]) -> dict[str, dict[str, Any]]:
    bestand: dict[str, dict[str, Any]] = {}
    for rel, pfad in search_config.sammle_pfade(root, konfiguration):
        digest, text = _lies(pfad)
        if digest is None:
            continue
        bestand[rel] = {"digest": digest, "zeilen": _zeilen(text)}
    return bestand


def extrahiere_symbole(rel: str, zeilen: list[str]) -> list[tuple[int, str, str]]:
    suffix = Path(rel).suffix.lower()
    treffer: list[tuple[int, str, str]] = []
    for nummer, zeile in enumerate(zeilen, 1):
        if suffix in C_SUFFIXE:
            for muster, art in ((C_STRUKTUR, "typ"), (C_MAKRO, "makro"), (C_FUNKTION, "funktion")):
                match = muster.match(zeile)
                if match and match.group(1) not in C_SCHLUESSEL:
                    treffer.append((nummer, match.group(1), art))
        elif suffix == ".py":
            match = PY_FUNKTION.match(zeile)
            if match:
                treffer.append((nummer, match.group(1), "funktion"))
            match = PY_KLASSE.match(zeile)
            if match:
                treffer.append((nummer, match.group(1), "klasse"))
        elif suffix in JS_SUFFIXE:
            for muster, art in (
                (JS_FUNKTION, "funktion"),
                (JS_KLASSE, "klasse"),
                (JS_PFEIL, "funktion"),
            ):
                match = muster.match(zeile)
                if match:
                    treffer.append((nummer, match.group(1), art))
        elif suffix == ".md":
            match = MD_UEBERSCHRIFT.match(zeile)
            if match:
                treffer.append((nummer, match.group(2).strip(), "ueberschrift"))
    return treffer


def _aufloeser(pfade: list[str]) -> dict[str, list[str]]:
    nach_name: dict[str, list[str]] = {}
    for pfad in pfade:
        nach_name.setdefault(posixpath.basename(pfad), []).append(pfad)
    for werte in nach_name.values():
        werte.sort()
    return nach_name


def _c_ziel(ziel: str, namen: dict[str, list[str]]) -> str | None:
    werte = namen.get(posixpath.basename(ziel))
    if not werte:
        return None
    for kandidat in werte:
        if kandidat == ziel or kandidat.endswith("/" + ziel):
            return kandidat
    return werte[0]


def _py_ziel(rel: str, modul: str, bekannt: set[str]) -> str | None:
    basis = posixpath.dirname(rel)
    if modul.startswith("."):
        tiefe = len(modul) - len(modul.lstrip("."))
        rest = modul[tiefe:]
        for _ in range(tiefe - 1):
            basis = posixpath.dirname(basis)
        roh = posixpath.normpath(posixpath.join(basis, rest.replace(".", "/"))) if rest else basis
    else:
        roh = modul.replace(".", "/")
    for kandidat in (roh + ".py", posixpath.join(roh, "__init__.py"), roh):
        if kandidat in bekannt:
            return kandidat
    return None


def _js_ziel(rel: str, ziel: str, bekannt: set[str]) -> str | None:
    if not ziel.startswith("."):
        return None
    roh = posixpath.normpath(posixpath.join(posixpath.dirname(rel), ziel))
    kandidaten = [roh, roh + ".mjs", roh + ".js", roh + ".cjs", roh + ".json"]
    kandidaten.extend(posixpath.join(roh, "index" + endung) for endung in (".mjs", ".js"))
    for kandidat in kandidaten:
        if kandidat in bekannt:
            return kandidat
    return None


def ist_testpfad(rel: str) -> bool:
    name = posixpath.basename(rel)
    return (
        any(marker in f"/{rel}" for marker in TEST_MARKER)
        or name.startswith("test_")
        or name.endswith("_test.py")
        or name.endswith("_tests.py")
        or "_test." in name
        or ".test." in name
    )


def _test_verweise(rel: str, tests: list[str]) -> list[str]:
    stamm = Path(rel).stem.casefold()
    if len(stamm) < 4 or ist_testpfad(rel):
        return []
    treffer = set()
    for test in tests:
        rumpf = Path(test).stem.casefold()
        for praefix in ("test_", "test-"):
            if rumpf.startswith(praefix):
                rumpf = rumpf[len(praefix):]
        for suffix in ("_tests", "_test", ".test"):
            if rumpf.endswith(suffix):
                rumpf = rumpf[: -len(suffix)]
        if stamm in rumpf or (len(rumpf) >= 6 and rumpf in stamm):
            treffer.add(test)
    return sorted(treffer)[:6]


def extrahiere_beziehungen(
    rel: str,
    zeilen: list[str],
    namen: dict[str, list[str]],
    pfade: list[str],
    tests: list[str],
) -> list[tuple[int, str, str, str | None]]:
    suffix = Path(rel).suffix.lower()
    bekannt = set(pfade)
    treffer: list[tuple[int, str, str, str | None]] = []
    for nummer, zeile in enumerate(zeilen, 1):
        if suffix in C_SUFFIXE:
            match = C_INCLUDE.match(zeile)
            if match:
                ziel = match.group(1)
                treffer.append((nummer, "include", ziel, _c_ziel(ziel, namen)))
        elif suffix == ".py":
            for muster in (PY_IMPORT, PY_FROM):
                match = muster.match(zeile)
                if match and match.group(1):
                    ziel = match.group(1)
                    treffer.append((nummer, "import", ziel, _py_ziel(rel, ziel, bekannt)))
        elif suffix in JS_SUFFIXE:
            for muster, verankert in ((JS_IMPORT, True), (JS_REQUIRE, False)):
                match = muster.match(zeile) if verankert else muster.search(zeile)
                if match:
                    ziel = match.group(1)
                    treffer.append((nummer, "import", ziel, _js_ziel(rel, ziel, bekannt)))
    for test in _test_verweise(rel, tests):
        treffer.append((1, "test", test, test))
    eindeutig: dict[tuple[int, str, str, str | None], None] = {}
    for eintrag in treffer:
        eindeutig[eintrag] = None
    return list(eindeutig)


def aktualisiere(
    conn: Any, mode: str, gesammelt: dict[str, dict[str, Any]]
) -> dict[str, Any]:
    vorhanden = search_db.bestand(conn)
    pfade = sorted(gesammelt)
    namen = _aufloeser(pfade)
    tests = [pfad for pfad in pfade if ist_testpfad(pfad)]
    neu = geaendert = unveraendert = 0
    for rel in pfade:
        eintrag = gesammelt[rel]
        alt = vorhanden.get(rel)
        if alt == eintrag["digest"]:
            unveraendert += 1
            continue
        zeilen = eintrag["zeilen"]
        search_db.ersetze_datei(
            conn,
            mode,
            rel,
            eintrag["digest"],
            zeilen,
            extrahiere_symbole(rel, zeilen),
            extrahiere_beziehungen(rel, zeilen, namen, pfade, tests),
            search_db.stempel(),
        )
        if alt is None:
            neu += 1
        else:
            geaendert += 1
    geloescht = 0
    for rel in sorted(set(vorhanden) - set(pfade)):
        if search_db.entferne_datei(conn, mode, rel):
            geloescht += 1
    if neu or geaendert or geloescht:
        search_db.erhoehe_revision(conn)
        conn.commit()
        status = "aktualisiert"
    else:
        status = "unveraendert"
    return {
        "status": status,
        "neu": neu,
        "geaendert": geaendert,
        "geloescht": geloescht,
        "unveraendert": unveraendert,
        "dateien": len(pfade),
        "mode": mode,
        "revision": search_db.zaehle(conn)["revision"],
    }
