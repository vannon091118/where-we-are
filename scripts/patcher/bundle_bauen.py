#!/usr/bin/env python3
"""Schreibt config/patches/*.wpatch.json aus dem Arbeitsbaum gegen die Vertragsbasis.

Das Werkzeug ist der Gegenpart zu patch_bundle.py: der Pruefer rechnet
Basis+Patch nach, dieser Schreiber baut die Patches aus dem Arbeitsbaum. Beide
lesen dieselbe Basis aus config/patch-contracts.json; damit bleibt der Stempel
und das Buendel in einem Lauf konsistent.
"""
from __future__ import annotations

import argparse
import base64
import difflib
import hashlib
import json
import subprocess
import sys
from pathlib import Path

from bundle_quellen import GRUPPEN, SKIP

VERTRAG = "config/patch-contracts.json"
AUS = "config/patches"


def _git(root: Path, *args: str) -> bytes:
    return subprocess.run(["git", *args], cwd=root, capture_output=True, check=True).stdout


class BinärDatei(Exception):
    """Ein Beleg ist kein Text; er gehoert als Binaeroperation ins Buendel."""


def _binaer(op: str, rel: str, daten: bytes) -> dict:
    return {
        "op": op,
        "path": rel,
        "base_sha256": hashlib.sha256(b"").hexdigest(),
        "content_base64": base64.b64encode(daten).decode("ascii"),
        "content_sha256": hashlib.sha256(daten).hexdigest(),
        "max_bytes": max(1, len(daten)),
    }


def _diff(alt: bytes | None, neu: bytes, rel: str) -> str:
    # Belege sind binaer (PNG). Zeilenweise Vergleiche gibt es dort nicht; der
    # Pruefer bindet Hashes, also steht im Buendel nur der neue Hash.
    try:
        (alt or b"").decode("utf-8")
        neu.decode("utf-8")
    except UnicodeDecodeError:
        raise BinärDatei(rel)
    # Eine Zeile ohne Zeilenende darf nicht mit der naechsten verklebt werden.
    # Der Standardmarker sagt dem Leser, dass die Zeile ohne \n endet.
    roh = difflib.unified_diff((alt or b"").decode("utf-8", "surrogateescape").splitlines(True),
                               neu.decode("utf-8", "surrogateescape").splitlines(True),
                               fromfile=f"a/{rel}", tofile=f"b/{rel}", n=3)
    teile: list[str] = []
    for zeile in roh:
        teile.append(zeile if zeile.endswith("\n") else zeile + "\n\\ No newline at end of file\n")
    return "".join(teile)


def _gruppen(ops: list[dict]) -> dict[str, list[dict]]:
    gruppen: dict[str, list[dict]] = {}
    for op in ops:
        rel = op["path"]
        name = next((n for n, praefix in GRUPPEN if rel.startswith(praefix)), "07-root")
        gruppen.setdefault(name, []).append(op)
    return gruppen


def baue(root: Path) -> tuple[int, list[str]]:
    vertrag = json.loads((root / VERTRAG).read_text(encoding="utf-8"))["bundle"]
    basis, kopf = vertrag["basis"], vertrag["basis"]
    # -uall: unverfolgte Dateien einzeln, nicht als Verzeichnis. Sonst fehlt der
    # Inhalt eines neuen Ordners im Buendel und die Rekonstruktion bricht.
    status = _git(root, "status", "--porcelain", "-z", "-uall").decode("utf-8").split("\0")
    geaendert = _git(root, "diff", "--name-only", basis).decode("utf-8").split()
    pfade: dict[str, str] = {}
    i = 0
    while i < len(status):
        eintrag = status[i]
        i += 1
        if not eintrag:
            continue
        code, rel = eintrag[:2], eintrag[3:]
        if "R" in code or "C" in code:
            i += 1
        pfade[rel] = code
    for rel in geaendert:
        pfade.setdefault(rel, " M")
    ops: list[dict] = []
    for rel, code in sorted(pfade.items()):
        if any(rel == x or (x.endswith("/") and rel.startswith(x)) for x in SKIP) or "/__pycache__/" in rel or rel in ("COMMIT.OK", ".git"):
            continue
        p = root / rel
        if rel.endswith("/") or p.is_dir():
            continue  # ein Verzeichnis ist keine Operation; status nennt es nur untracked
        alt = _git(root, "show", f"{basis}:{rel}") if subprocess.run(
            ["git", "cat-file", "-e", f"{basis}:{rel}"], cwd=root, capture_output=True).returncode == 0 else None
        if code.strip() == "D" or (not p.exists() and alt is not None):
            if alt is None:
                continue  # untracked und weg: in der Basis gibt es nichts zu loeschen
            ops.append({"op": "DELETE", "path": rel, "base_sha256": hashlib.sha256(alt).hexdigest()})
        elif alt is None:
            neu = p.read_bytes()
            try:
                ops.append({"op": "CREATE", "path": rel,
                            "base_sha256": hashlib.sha256(b"").hexdigest(),
                            "diff": _diff(b"", neu, rel)})
            except BinärDatei:
                ops.append(_binaer("BINARY_ADD", rel, neu))
        elif alt != (neu := p.read_bytes()):
            try:
                ops.append({"op": "MODIFY", "path": rel,
                            "base_sha256": hashlib.sha256(alt).hexdigest(),
                            "diff": _diff(alt, neu, rel)})
            except BinärDatei:
                ops.append(_binaer("BINARY_REPLACE", rel, neu))
    ziel = root / AUS
    ziel.mkdir(exist_ok=True)
    for datei in ziel.glob("*.wpatch.json"):
        datei.unlink()
    for name, group in sorted(_gruppen(ops).items()):
        json.dump({"format": "where-we-are.patch", "schema_version": 1, "id": name,
                   "task": f"Buendel {name} gegen {basis[:12]} aus dem Arbeitsbaum gebaut",
                   "base_revision": kopf,
                   "created": {"at": "2026-12-03T23:00:00Z", "by": "VANNON091118",
                               "tool": "scripts/patcher/bundle_bauen.py"},
                   "contracts": [], "checks": [], "operations": group},
                  (ziel / f"{name}.wpatch.json").open("w", encoding="utf-8"), ensure_ascii=False, indent=2)
    return 0, [f"OPS: {len(ops)} in {len(_gruppen(ops))} Gruppen gegen {basis}"]


def main(argv: list[str] | None = None) -> int:
    zerleger = argparse.ArgumentParser(description="Patchdateien des Buendels neu bauen")
    zerleger.add_argument("--root", default=".")
    args = zerleger.parse_args(argv)
    code, zeilen = baue(Path(args.root).resolve())
    print("\n".join(zeilen))
    return code


if __name__ == "__main__":
    sys.exit(main())
