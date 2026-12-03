#!/usr/bin/env python3
"""Patch laden, gegen das Schema pruefen und in Operationen uebersetzen."""
from __future__ import annotations

import base64
import binascii
import hashlib
import json
import sys
from dataclasses import dataclass
from pathlib import Path

HIER = str(Path(__file__).resolve().parent)
if HIER not in sys.path:
    sys.path.insert(0, HIER)

import patch_diff
import patch_paths
import patch_schema
import patch_validate

ERLAUBTE = {"CREATE", "MODIFY", "DELETE", "BINARY_ADD", "BINARY_REPLACE", "BINARY_DELETE"}
TEXT = {"CREATE", "MODIFY"}
ANLEGEN = {"CREATE", "BINARY_ADD"}
BINAR = {"BINARY_ADD", "BINARY_REPLACE", "BINARY_DELETE"}


class PatchFehler(Exception):
    def __init__(self, fehler: list[dict]) -> None:
        super().__init__("; ".join(str(eintrag.get("message", "")) for eintrag in fehler))
        self.fehler = fehler


@dataclass(frozen=True)
class Operation:
    index: int
    op: str
    pfad: str
    base_sha256: str
    diff: str | None = None
    payload: bytes | None = None
    max_bytes: int | None = None

    @property
    def text(self) -> bool:
        return self.op in TEXT


def lade(pfad: Path) -> dict:
    try:
        rohdaten = Path(pfad).read_bytes()
    except OSError as exc:
        raise PatchFehler(
            [{"code": "io", "message": f"Patch nicht lesbar: {exc}"}]
        ) from exc
    try:
        daten = json.loads(rohdaten.decode("utf-8"))
    except (UnicodeDecodeError, json.JSONDecodeError) as exc:
        raise PatchFehler(
            [{"code": "json", "message": f"Patch ist kein UTF-8-JSON: {exc}"}]
        ) from exc
    if not isinstance(daten, dict):
        raise PatchFehler(
            [{"code": "schema_violation", "pointer": "$", "message": "Wurzel muss ein Objekt sein"}]
        )
    return daten


def _binar_fehler(nummer: int, roh: dict, max_binary: int) -> list[dict]:
    fehler: list[dict] = []
    grenze = min(int(roh["max_bytes"]), int(max_binary))
    try:
        rohdaten = base64.b64decode(roh["content_base64"], validate=True)
    except (binascii.Error, ValueError) as exc:
        return [
            {
                "code": "binary_base64",
                "pointer": f"$/operations/{nummer}/content_base64",
                "message": f"Base64 unlesbar: {exc}",
            }
        ]
    if len(rohdaten) > grenze:
        fehler.append(
            {
                "code": "binary_too_large",
                "pointer": f"$/operations/{nummer}/content_base64",
                "message": f"{len(rohdaten)} Bytes ueberschreiten die Grenze {grenze}",
            }
        )
    if hashlib.sha256(rohdaten).hexdigest() != roh["content_sha256"]:
        fehler.append(
            {
                "code": "binary_hash_mismatch",
                "pointer": f"$/operations/{nummer}/content_sha256",
                "message": "content_sha256 passt nicht zum dekodierten Inhalt",
            }
        )
    return fehler


def _semantik(patch: dict, max_binary: int) -> list[dict]:
    fehler: list[dict] = []
    for nummer, rel in enumerate(patch["contracts"]):
        try:
            patch_paths.pruefe_relativ(rel)
        except patch_paths.PfadFehler as exc:
            fehler.append({**exc.als_fehler(), "pointer": f"$/contracts/{nummer}"})
    gesehen: dict[str, int] = {}
    for nummer, roh in enumerate(patch["operations"]):
        try:
            normal = patch_paths.pruefe_relativ(roh["path"])
        except patch_paths.PfadFehler as exc:
            fehler.append({**exc.als_fehler(), "pointer": f"$/operations/{nummer}/path"})
            continue
        schluessel = normal.casefold()
        if schluessel in gesehen:
            fehler.append(
                {
                    "code": "duplicate_target",
                    "pointer": f"$/operations/{nummer}/path",
                    "path": roh["path"],
                    "message": f"Ziel doppelt: {roh['path']} (Operation {gesehen[schluessel]})",
                }
            )
        else:
            gesehen[schluessel] = nummer
        if roh["op"] in ANLEGEN and roh["base_sha256"] != patch_paths.LEER_HASH:
            fehler.append(
                {
                    "code": "base_mismatch",
                    "pointer": f"$/operations/{nummer}/base_sha256",
                    "path": roh["path"],
                    "message": "neue Datei muss den Hash des leeren Ausgangsinhalts tragen",
                }
            )
        if roh["op"] in TEXT:
            try:
                hunks = patch_diff.parse(roh["diff"])
                if roh["op"] == "CREATE":
                    patch_diff.anwenden("", hunks, normal)
            except patch_diff.DiffFehler as exc:
                fehler.append(
                    {
                        "code": "diff_invalid",
                        "pointer": f"$/operations/{nummer}/diff",
                        "path": roh["path"],
                        "message": str(exc),
                    }
                )
        if roh["op"] in BINAR and roh["op"] != "BINARY_DELETE":
            fehler.extend(_binar_fehler(nummer, roh, max_binary))
    return fehler


def validiere(patch: dict, max_binary: int = patch_schema.MAX_BINARY) -> list[dict]:
    fehler: list[dict] = []
    if not isinstance(patch, dict):
        return [
            {"code": "schema_violation", "pointer": "$", "message": "Wurzel muss ein Objekt sein"}
        ]
    roh_ops = patch.get("operations")
    if isinstance(roh_ops, list):
        for nummer, roh in enumerate(roh_ops):
            if isinstance(roh, dict) and roh.get("op") not in ERLAUBTE:
                fehler.append(
                    {
                        "code": "unsupported_operation",
                        "pointer": f"$/operations/{nummer}/op",
                        "message": f"nicht unterstuetzte Operation: {roh.get('op')!r}",
                    }
                )
    fehler.extend(patch_validate.validiere(patch, patch_schema.SCHEMA))
    if fehler:
        return fehler
    return _semantik(patch, max_binary)


def plane(patch: dict, max_binary: int = patch_schema.MAX_BINARY) -> list[Operation]:
    fehler = validiere(patch, max_binary)
    if fehler:
        raise PatchFehler(fehler)
    ops: list[Operation] = []
    for nummer, roh in enumerate(patch["operations"]):
        payload = None
        if "content_base64" in roh:
            payload = base64.b64decode(roh["content_base64"], validate=True)
        ops.append(
            Operation(
                index=nummer,
                op=roh["op"],
                pfad=patch_paths.pruefe_relativ(roh["path"]),
                base_sha256=roh["base_sha256"],
                diff=roh.get("diff"),
                payload=payload,
                max_bytes=roh.get("max_bytes"),
            )
        )
    return ops


def self_test() -> None:
    assert patch_paths.LEER_HASH == hashlib.sha256(b"").hexdigest()
    assert TEXT == {"CREATE", "MODIFY"}
    assert len(ERLAUBTE) == 6
    print("patch_parse: Selbsttest bestanden")


if __name__ == "__main__":
    self_test()
