#!/usr/bin/env python3
"""Dateiprimitive fuer die Patch-Transaktion: Journal, atomares Schreiben."""
from __future__ import annotations

import json
from typing import Protocol


class Lauf(Protocol):
    """Fertiger Prozess des Patch-CLI: Exit, Ausgabe, Fehlerausgabe."""

    stdout: str
    stderr: str


def fehlertext(lauf: Lauf) -> str:
    """Liest die Fehlermeldung aus der JSON-Ausgabe des Patch-CLI (lauf: fertiger Prozess)."""
    roh = lauf.stdout or lauf.stderr
    try:
        bericht = json.loads(roh)
    except (json.JSONDecodeError, TypeError):
        zeilen = [zeile.strip() for zeile in roh.splitlines() if zeile.strip()]
        return zeilen[0][:200] if zeilen else "ohne Ausgabe"
    if not isinstance(bericht, dict):
        return str(bericht)[:200]
    fehler = bericht.get("errors")
    if isinstance(fehler, list) and fehler:
        return "; ".join(
            f"{e.get('code') or 'fehler'}: {e.get('detail') or e.get('message') or e}"
            if isinstance(e, dict) else str(e) for e in fehler)[:300]
    return str(bericht.get("status") or bericht)[:200]
import os
from datetime import datetime, timezone
from pathlib import Path


def jetzt() -> str:
    return datetime.now(timezone.utc).isoformat(timespec="seconds")


def fehler(code: str, meldung: str, pfad: str | None = None, pointer: str | None = None) -> dict:
    eintrag: dict = {"code": code, "message": meldung}
    if pfad is not None:
        eintrag["path"] = pfad
    if pointer is not None:
        eintrag["pointer"] = pointer
    return eintrag


class Journal:
    """Journal fuer den Nachweis: jede Aktion wird vor der Wirkung notiert."""

    def __init__(self, pfad: Path | str | None = None) -> None:
        self.pfad = Path(pfad) if pfad else None
        self.eintraege: list[dict] = []

    def schreibe(self, aktion: str, **felder: object) -> dict:
        eintrag = {"zeit": jetzt(), "aktion": aktion, **felder}
        self.eintraege.append(eintrag)
        if self.pfad is not None:
            self.pfad.parent.mkdir(parents=True, exist_ok=True)
            with self.pfad.open("a", encoding="utf-8") as griff:
                griff.write(json.dumps(eintrag, ensure_ascii=False) + "\n")
                griff.flush()
                os.fsync(griff.fileno())
        return eintrag


def _zwischendatei(ziel: Path, marke: str) -> Path:
    return ziel.with_name(f".{ziel.name}.{marke}-{os.getpid()}-{os.urandom(4).hex()}")


def atomar_schreiben(ziel: Path, daten: bytes, mode: int | None = None) -> None:
    zwischen = _zwischendatei(ziel, "wpatch")
    try:
        with zwischen.open("wb") as griff:
            griff.write(daten)
            griff.flush()
            os.fsync(griff.fileno())
        if mode is not None:
            os.chmod(zwischen, mode)
        os.replace(zwischen, ziel)
    finally:
        if zwischen.exists():
            zwischen.unlink()


def wiederherstellen(ziel: Path, daten: bytes, mode: int | None = None) -> None:
    """Rollback-Pfad, bewusst getrennt vom Schreibpfad der Transaktion."""
    ziel.parent.mkdir(parents=True, exist_ok=True)
    zwischen = _zwischendatei(ziel, "restore")
    try:
        with zwischen.open("wb") as griff:
            griff.write(daten)
            griff.flush()
            os.fsync(griff.fileno())
        if mode is not None:
            os.chmod(zwischen, mode)
        os.replace(zwischen, ziel)
    finally:
        if zwischen.exists():
            zwischen.unlink()


def eltern_anlegen(root: Path, ziel: Path) -> list[Path]:
    fehlend: list[Path] = []
    aktuell = ziel.parent
    while aktuell != root and not aktuell.exists():
        fehlend.append(aktuell)
        aktuell = aktuell.parent
    for verzeichnis in reversed(fehlend):
        verzeichnis.mkdir(exist_ok=True)
    return fehlend


def self_test() -> None:
    import tempfile

    with tempfile.TemporaryDirectory() as tmp:
        ziel = Path(tmp) / "a" / "b.txt"
        eltern_anlegen(Path(tmp), ziel)
        atomar_schreiben(ziel, b"eins\n")
        assert ziel.read_bytes() == b"eins\n"
        wiederherstellen(ziel, b"zwei\n", 0o600)
        assert ziel.read_bytes() == b"zwei\n"
        assert not [p for p in Path(tmp).rglob(".*wpatch*")]
        journal = Journal(Path(tmp) / "journal.jsonl")
        journal.schreibe("write", path="a/b.txt")
        assert journal.eintraege[0]["aktion"] == "write"
        assert (Path(tmp) / "journal.jsonl").read_text(encoding="utf-8").count("\n") == 1
    print("patch_io: Selbsttest bestanden")


if __name__ == "__main__":
    self_test()
