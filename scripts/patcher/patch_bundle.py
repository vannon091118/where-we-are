#!/usr/bin/env python3
"""Prueft das Patch-Bundle gegen seine Basis: rechnen, nicht vertrauen.

Das Bundle in `config/patches/` ist abgeleitet und damit faelschbar; die Ops
tragen nur `base_sha256` (Ausgangsseite), keinen Ergebnis-Hash. Der einzige
ehrliche Test ist deshalb die Gegenrechnung: Basis auschecken, Patches
anwenden, Ergebnis Datei fuer Datei gegen den Arbeitsbaum halten.
"""
from __future__ import annotations

import argparse
import json
import subprocess
import sys
import tempfile
from pathlib import Path

BUNDLE = "config/patches"
VERTRAG = "config/patch-contracts.json"
PASS = "BUNDLE_PASS"
FAIL = "BUNDLE_FAIL"
FEHLT = "BUNDLE_MISSING"
AUSGENOMMEN = (".git/", ".wpatch-journal", "config/patches/", "__pycache__/")


def _patches(root: Path) -> list[Path]:
    return sorted((root / BUNDLE).glob("*.wpatch.json"))


def _vertragsbasis(root: Path) -> tuple[str | None, str | None]:
    pfad = root / VERTRAG
    try:
        daten = json.loads(pfad.read_text(encoding="utf-8"))
    except (OSError, UnicodeDecodeError, json.JSONDecodeError) as exc:
        return None, f"{VERTRAG} nicht lesbar: {exc}"
    eintrag = daten.get("bundle") if isinstance(daten, dict) else None
    basis = str((eintrag or {}).get("basis") or "") if isinstance(eintrag, dict) else ""
    if not basis:
        return None, f"{VERTRAG}: bundle.basis fehlt; ohne Vorgabe ist keine Basis pruefbar"
    return basis, None


def _basis(patches: list[Path]) -> str | None:
    basen = set()
    for pfad in patches:
        try:
            daten = json.loads(pfad.read_text(encoding="utf-8"))
        except (OSError, UnicodeDecodeError, json.JSONDecodeError):
            return None
        basen.add(str(daten.get("base_revision") or ""))
    return basen.pop() if len(basen) == 1 and next(iter(basen)) else None


def _ausgepackt(root: Path, basis: str, ziel: Path) -> str | None:
    archiv = subprocess.run(
        ["git", "-C", str(root), "archive", "--format=tar", basis],
        capture_output=True,
    )
    if archiv.returncode != 0:
        return f"Basis {basis[:12]} nicht lesbar: {archiv.stderr.decode('utf-8', 'replace').strip()[:120]}"
    paket = ziel / "basis.tar"
    paket.write_bytes(archiv.stdout)
    entpackt = subprocess.run(["tar", "-xf", "basis.tar"], cwd=ziel, capture_output=True)
    paket.unlink(missing_ok=True)
    if entpackt.returncode != 0:
        return f"Basis {basis[:12]} nicht entpackbar"
    return None


def pruefe(root: Path) -> tuple[str, list[str]]:
    patches = _patches(root)
    if not patches:
        return FEHLT, [f"kein Bundle in {BUNDLE}/"]
    basis = _basis(patches)
    if basis is None:
        return FAIL, ["Patchdateien nennen keine eindeutige Basis"]
    erwartet, problem = _vertragsbasis(root)
    if problem:
        return FAIL, [problem]
    if basis != erwartet:
        return FAIL, [
            f"Bundle-Basis {basis[:12]} weicht von der Vertragsbasis {erwartet[:12]} ab "
            f"({VERTRAG}); ein Bundle gegen einen fremden Commit wird nicht anerkannt"
        ]
    fehler: list[str] = []
    with tempfile.TemporaryDirectory() as tmp:
        ziel = Path(tmp)
        problem = _ausgepackt(root, basis, ziel)
        if problem:
            return FAIL, [problem]
        for pfad in patches:
            lauf = subprocess.run(
                [
                    sys.executable,
                    str(root / "scripts/patcher/patch_cli.py"),
                    "apply",
                    "--root",
                    str(ziel),
                    "--patch",
                    str(pfad),
                ],
                capture_output=True,
                text=True,
            )
            if lauf.returncode != 0:
                meldung = (lauf.stdout or lauf.stderr).strip().splitlines()[:1]
                fehler.append(f"{pfad.name}: Anwenden scheitert ({meldung[0] if meldung else 'ohne Ausgabe'})")
        for datei in sorted(ziel.rglob("*")):
            if not datei.is_file():
                continue
            rel = datei.relative_to(ziel).as_posix()
            if rel.startswith(AUSGENOMMEN):
                continue
            echt = root / rel
            if not echt.is_file():
                fehler.append(f"nur in der Rekonstruktion: {rel}")
                continue
            if echt.read_bytes() != datei.read_bytes():
                fehler.append(f"weicht ab: {rel}")
    return (PASS if not fehler else FAIL), fehler


def main(argv: list[str] | None = None) -> int:
    zerleger = argparse.ArgumentParser(description="Patch-Bundle gegen seine Basis nachrechnen")
    zerleger.add_argument("--root", default=".")
    zerleger.add_argument("--check", action="store_true", help="nur pruefen, nichts schreiben")
    args = zerleger.parse_args(argv)
    root = Path(args.root).resolve()
    status, fehler = pruefe(root)
    print(f"BUNDLE: {status}")
    for zeile in fehler[:20]:
        print(f"- {zeile}")
    if status == FEHLT:
        print("- ohne Bundle ist keine Reproduktion geprueft")
        return 1
    return 0 if status == PASS else 1


if __name__ == "__main__":
    sys.exit(main())
