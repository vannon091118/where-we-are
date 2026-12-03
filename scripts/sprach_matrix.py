"""Abgleich der Prozesssicht gegen die Quelle.

Die Matrix wird zeichengleich und spaltenweise geprueft: ID, Kontext, Text,
Platzhalter, Typen und Status. Eine fehlende, zusaetzliche, doppelte oder
abweichende Zeile blockiert.
"""
from __future__ import annotations

import re

MATRIX = "docs/11-interfaces/string-matrix.md"
ZEILE = re.compile(r"^\|\s*`(ui\.[^`]+)`\s*\|")
PLATZHALTER = re.compile(r"\{([a-z_]+)\}")


def _zellen(line: str) -> list[str]:
    return [zelle.strip() for zelle in line.strip().strip("|").split("|")]


def _typen(typen: dict, namen: list[str]) -> str:
    return "; ".join(f"{name}: {typen[name]}" for name in namen) if namen else "\u2014"


def pruefe(contents: dict[str, str], quelle: dict, typen: dict, blocking: list[str]) -> None:
    text = contents.get(MATRIX)
    if text is None:
        blocking.append(f"Sprachdatei fehlt: {MATRIX}")
        return
    zeilen: dict[str, list[str]] = {}
    for line in text.splitlines():
        treffer = ZEILE.match(line.strip())
        if not treffer:
            continue
        ident = treffer.group(1)
        if ident in zeilen:
            blocking.append(f"{MATRIX}: Zeile doppelt: {ident}")
            continue
        zellen = _zellen(line)
        if len(zellen) != 6:
            blocking.append(f"{MATRIX}: Zeile hat {len(zellen)} statt 6 Spalten: {ident}")
            continue
        zeilen[ident] = zellen
    quell: dict[str, dict] = {str(item["id"]): item for item in quelle.get("items", [])}
    fehlend = sorted(set(quell) - set(zeilen))
    extra = sorted(set(zeilen) - set(quell))
    if fehlend:
        blocking.append(f"{MATRIX}: fehlende IDs: {', '.join(fehlend)}")
    if extra:
        blocking.append(f"{MATRIX}: unbekannte IDs: {', '.join(extra)}")
    for ident in sorted(set(zeilen) & set(quell)):
        zellen = zeilen[ident]
        item = quell[ident]
        namen = [str(name) for name in item.get("placeholders", [])]
        if zellen[1] != str(item.get("context", "")):
            blocking.append(f"{MATRIX}: Kontext weicht ab: {ident}")
        if zellen[2] != str(item.get("text", "")):
            blocking.append(f"{MATRIX}: Text weicht von der Quelle ab: {ident}")
        if sorted(PLATZHALTER.findall(zellen[3])) != sorted(namen):
            blocking.append(f"{MATRIX}: Platzhalterspalte weicht ab: {ident}")
        if zellen[4] != _typen(typen, namen):
            blocking.append(f"{MATRIX}: Typenspalte weicht ab: {ident}")
        if zellen[5] != "QUELLE":
            blocking.append(f"{MATRIX}: Status ist nicht QUELLE: {ident}")
