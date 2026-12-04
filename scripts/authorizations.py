#!/usr/bin/env python3
"""Einmal-Freigaben: aus HEAD oder vorgezogen aus dem Arbeitsbaum, je ID genau einmal.

Ein Eintrag im Arbeitsbaum gilt als vorgezogen, solange er nicht committet ist; der
naechste Commit muss ihn enthalten. Eine verbrauchte ID zaehlt kein zweites Mal.
"""
from __future__ import annotations

import json
from pathlib import Path

import gitquery

PATH = "config/change-authorizations.json"
VORGEZOGEN: list[str] = []


def _git(root: Path, *args: str) -> str:
    return gitquery.text(root, *args) or ""


def _load(payload: str) -> dict | None:
    try:
        return json.loads(payload) if payload.strip() else None
    except json.JSONDecodeError:
        return None


def head_entries(root: Path) -> list[dict]:
    return (_load(_git(root, "show", f"HEAD:{PATH}")) or {}).get("authorizations", [])


def working_entries(root: Path) -> list[dict]:
    path = root / PATH
    return (_load(path.read_text(encoding="utf-8")) or {}).get("authorizations", []) if path.exists() else []


def _pick(entries: list[dict], ident: str, kind: str) -> dict | None:
    return next((e for e in entries if e.get("id") == ident and e.get("kind") == kind), None)


def released(root: Path, ident: str, kind: str) -> dict | None:
    return _pick(head_entries(root), ident, kind)


def pending(root: Path, ident: str, kind: str) -> dict | None:
    """Im Arbeitsbaum vorhanden, noch nicht in HEAD: vorgezogen."""
    return _pick(working_entries(root), ident, kind)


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
        raise SystemExit(f"BLOCK: Aenderung braucht eine Freigabe ({kind}); config/change-authorizations.json eintragen")
    if released(root, ident, kind) is None:
        if pending(root, ident, kind) is None:
            raise SystemExit(f"BLOCK: Freigabe {ident} ({kind}) steht weder in HEAD noch im Arbeitsbaum")
        VORGEZOGEN.append(ident)
        print(f"VORGEZOGEN: {ident} ({kind}) aus dem Arbeitsbaum; der naechste Commit muss sie enthalten")
    if ident in _used(root):
        raise SystemExit(f"BLOCK: Freigabe {ident} ist bereits verbraucht; jede Aenderung braucht eine eigene")
    return ident


def check_used(root: Path, ident: str, kind: str, blocking: list[str]) -> None:
    if released(root, ident, kind) is not None:
        return
    if pending(root, ident, kind) is not None:
        VORGEZOGEN.append(ident)
        return
    blocking.append(f"Freigabe {ident} ({kind}) fehlt in HEAD und im Arbeitsbaum; Aenderung entstand im selben Lauf")
