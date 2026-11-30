#!/usr/bin/env python3
"""Einmal-Freigaben aus HEAD: eine Aenderung wird vorher autorisiert, nicht im selben Lauf.

Freigaben liegen in config/change-authorizations.json. Gelesen wird ausschliesslich
HEAD: ein Eintrag im Arbeitsbaum zaehlt nicht, und eine bereits verbrauchte ID
(steht schon in Vertrag oder Register) zaehlt kein zweites Mal.
"""
from __future__ import annotations

import json
import subprocess
from pathlib import Path

PATH = "config/change-authorizations.json"


def _git(root: Path, *args: str) -> str:
    result = subprocess.run(["git", *args], cwd=root, capture_output=True, text=True)
    return result.stdout if result.returncode == 0 else ""


def _load(payload: str) -> dict | None:
    try:
        return json.loads(payload) if payload.strip() else None
    except json.JSONDecodeError:
        return None


def head_entries(root: Path) -> list[dict]:
    data = _load(_git(root, "show", f"HEAD:{PATH}")) or {}
    return data.get("authorizations", [])


def working_entries(root: Path) -> list[dict]:
    path = root / PATH
    return (_load(path.read_text(encoding="utf-8")) or {}).get("authorizations", []) if path.exists() else []


def released(root: Path, ident: str, kind: str) -> dict | None:
    for entry in head_entries(root):
        if entry.get("id") == ident and entry.get("kind") == kind:
            return entry
    return None


def _used(root: Path) -> set[str]:
    used: set[str] = set()
    vector = _load(_git(root, "show", "HEAD:content/parity.json")) or {}
    register = _load(_git(root, "show", "HEAD:docs/08-validation/golden-register.json")) or {}
    for value in (vector.get("authorization"), register.get("contractAuthorization"), register.get("startChange")):
        if isinstance(value, str) and value:
            used.add(value.split(" ", 1)[0])
    return used


def require(root: Path, ident: str | None, kind: str) -> str:
    if not ident:
        raise SystemExit(f"BLOCK: Aenderung braucht eine Freigabe ({kind}); config/change-authorizations.json in HEAD eintragen und committen")
    if released(root, ident, kind) is None:
        raise SystemExit(f"BLOCK: Freigabe {ident} ({kind}) steht nicht in HEAD; erst committen, dann binden")
    if ident in _used(root):
        raise SystemExit(f"BLOCK: Freigabe {ident} ist bereits verbraucht; jede Aenderung braucht eine eigene")
    return ident


def check_used(root: Path, ident: str, kind: str, blocking: list[str]) -> None:
    if released(root, ident, kind) is None:
        blocking.append(f"Freigabe {ident} ({kind}) fehlt in HEAD; Aenderung entstand im selben Lauf wie die Freigabe")
