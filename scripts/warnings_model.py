#!/usr/bin/env python3
"""Freigegebene Warnungen: WARN ist BLOCK, ausser eine Warnung ist vorher angenommen.

Analog zu hot_zone.exceptions: jeder Eintrag nennt Grund, Owner und ein Datum, bis
zu dem er gilt. Ohne Eintrag blockt die Warnung; ein abgelaufener Eintrag blockt
wieder. Der Status der Pruefung folgt daraus: PASS, WARN_OPEN, WARN_ACCEPTED, BLOCK.
"""
from __future__ import annotations

import json
import tempfile
from datetime import date
from pathlib import Path

PATH = "config/accepted-warnings.json"


def load(root: Path) -> list[dict]:
    path = root / PATH
    if not path.exists():
        return []
    try:
        return (json.loads(path.read_text(encoding="utf-8")) or {}).get("accepted", [])
    except json.JSONDecodeError:
        return []


def _covers(entry: dict, warning: str) -> bool:
    needle = str(entry.get("match") or "")
    return bool(needle) and needle in warning


def _expired(entry: dict, today: str) -> bool:
    until = str(entry.get("until") or "")
    return bool(until) and until < today


def split(root: Path, warnings: list[str], today: str | None = None) -> tuple[list[str], list[str], list[str]]:
    """Teilt Warnungen in offene, angenommene und abgelaufene Freigaben."""
    today = today or date.today().isoformat()
    accepted = load(root)
    open_items: list[str] = []
    released: list[str] = []
    expired: list[str] = []
    for warning in warnings:
        matches = [entry for entry in accepted if _covers(entry, warning)]
        if not matches:
            open_items.append(warning)
            continue
        if any(not entry.get("owner") or not entry.get("reason") for entry in matches):
            open_items.append(f"{warning} (Freigabe ohne Owner oder Grund)")
            continue
        if all(_expired(entry, today) for entry in matches):
            expired.append(f"angenommene Warnung abgelaufen ({matches[0].get('id')}): {warning}")
            continue
        released.append(warning)
    return open_items, released, expired


def validate(root: Path) -> list[str]:
    """Struktur der Freigaben: Pflichtfelder, Datum, eindeutiger Treffer."""
    path = root / PATH
    if not path.exists():
        return []
    try:
        payload = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, UnicodeDecodeError, json.JSONDecodeError) as exc:
        return [f"accepted-warnings unlesbar: {exc}"]
    eintraege = payload.get("accepted") if isinstance(payload, dict) else None
    if not isinstance(eintraege, list):
        return ["accepted-warnings: 'accepted' muss eine Liste sein"]
    blocks: list[str] = []
    treffer: set[str] = set()
    for nummer, eintrag in enumerate(eintraege, 1):
        if not isinstance(eintrag, dict):
            blocks.append(f"accepted-warnings Eintrag {nummer} ist kein Objekt")
            continue
        label = eintrag.get("id") or nummer
        for feld in ("id", "match", "owner", "reason", "until"):
            if not str(eintrag.get(feld) or "").strip():
                blocks.append(f"accepted-warnings {label}: {feld} fehlt")
        try:
            date.fromisoformat(str(eintrag.get("until")))
        except ValueError:
            blocks.append(f"accepted-warnings {label}: until ist nicht YYYY-MM-DD")
        match = str(eintrag.get("match") or "")
        if match and match in treffer:
            blocks.append(f"accepted-warnings: match nicht eindeutig: {match}")
        treffer.add(match)
    return blocks


def status(blocking: list[str], open_items: list[str], released: list[str]) -> str:
    if blocking:
        return "BLOCK"
    if open_items:
        return "WARN_OPEN"
    if released:
        return "WARN_ACCEPTED"
    return "PASS"


def self_test() -> None:
    entry = {"id": "W-1", "match": "Zeile zu lang", "owner": "owner", "reason": "Altlast", "until": "2099-01-01"}
    assert _covers(entry, "Zeile zu lang: a.md") and not _covers(entry, "anderes")
    assert _expired(entry, "2099-01-02") and not _expired(entry, "2026-01-01")
    assert status([], [], []) == "PASS"
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        (root / "config").mkdir()
        assert validate(root) == []
        (root / PATH).write_text('{"accepted": [{"id": "W-1"}]}', encoding="utf-8")
        assert len(validate(root)) >= 4
    assert status([], ["x"], []) == "WARN_OPEN"
    assert status([], [], ["x"]) == "WARN_ACCEPTED"
    assert status(["x"], [], []) == "BLOCK"
