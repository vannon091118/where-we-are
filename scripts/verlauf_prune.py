#!/usr/bin/env python3
"""Aufraeumen lokaler Kompressionen: nur nach Commit und Push.

Der gemeinsame Verlauf ist die einzige verlaessliche Kopie; deshalb loescht
`--prune` erst, wenn Dokument und Tabellenzeile in `HEAD` committet und im
Upstream (Remote-Tracking-Ref) veroeffentlicht sind.
"""
from __future__ import annotations

import subprocess
from pathlib import Path

from preflight_verlauf import (
    DOKUMENTE, VERLAUF, _lese, _pruefe_dokument, _tabelle,
)
from verlauf_daten import scan


def _in_head(root: Path, pfad: str) -> bool:
    """Datei existiert im HEAD-Commit, nicht nur auf der Platte."""
    result = subprocess.run(
        ["git", "cat-file", "-e", f"HEAD:{pfad}"], cwd=root, capture_output=True
    )
    return result.returncode == 0


def _upstream(root: Path) -> str | None:
    result = subprocess.run(
        ["git", "rev-parse", "--abbrev-ref", "--symbolic-full-name", "@{upstream}"],
        cwd=root, capture_output=True, text=True,
    )
    if result.returncode == 0:
        return result.stdout.strip()
    branch = subprocess.run(
        ["git", "symbolic-ref", "--short", "HEAD"], cwd=root, capture_output=True, text=True
    ).stdout.strip()
    if branch and subprocess.run(
        ["git", "rev-parse", "--verify", f"refs/remotes/origin/{branch}"],
        cwd=root, capture_output=True,
    ).returncode == 0:
        return f"origin/{branch}"
    return None


def _im_upstream(root: Path, ref: str, pfad: str, id_: str) -> bool:
    if subprocess.run(
        ["git", "cat-file", "-e", f"{ref}:{pfad}"], cwd=root, capture_output=True
    ).returncode != 0:
        return False
    show = subprocess.run(
        ["git", "show", f"{ref}:{VERLAUF}"], cwd=root, capture_output=True, text=True
    )
    return show.returncode == 0 and any(
        zeile["id"] == id_ for zeile in _tabelle(show.stdout)[0]
    )


def prune(root: Path) -> int:
    """Loescht lokale Kompressionen, die committet und gepusht sind.

    Laeufe bleiben lokal: die Runtime rotiert und archiviert sie.
    """
    text = _lese(root)
    if text is None:
        print(f"BLOCK: {VERLAUF} fehlt")
        return 1
    zeilen, fehler = _tabelle(text)
    if fehler:
        print(f"BLOCK: {VERLAUF}: {fehler}")
        return 1
    gefunden, lesefehler = scan(root)
    if lesefehler:
        for item in lesefehler:
            print(f"BLOCK: {item}")
        return 1
    vorhanden = {zeile["id"] for zeile in zeilen}
    upstream = _upstream(root)
    entfernt = 0
    for eintrag in gefunden:
        if eintrag["art"] != "Kompression" or eintrag["id"] not in vorhanden:
            continue
        dokument = root / DOKUMENTE / f"{eintrag['id']}.md"
        relativ = dokument.relative_to(root).as_posix()
        try:
            inhalt = dokument.read_text(encoding="utf-8")
        except OSError:
            print(f"uebersprungen (kein Dokument): {eintrag['quelle']}")
            continue
        abweichung = _pruefe_dokument(inhalt, eintrag)
        if abweichung:
            print(f"uebersprungen (Dokument veraltet: {abweichung}): {eintrag['quelle']}")
            continue
        if not _in_head(root, relativ):
            print(f"uebersprungen (nicht in HEAD committet): {eintrag['quelle']}")
            continue
        if upstream is None or not _im_upstream(root, upstream, relativ, eintrag["id"]):
            print(f"uebersprungen (nicht im Upstream veroeffentlicht): {eintrag['quelle']}")
            continue
        (root / eintrag["quelle"]).unlink(missing_ok=True)
        entfernt += 1
    print(f"Aufgeraeumt: {entfernt} Kompressionen")
    return 0
