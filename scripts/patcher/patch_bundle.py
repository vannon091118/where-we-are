#!/usr/bin/env python3
"""Rechnet das Patch-Bundle gegen seine Basis nach: auspacken, anwenden, vergleichen.

Erwartet sind nur Dateien aus Basis+Patch und die in config/bundle-reste.txt
einzeln benannten Pfade. Jede andere Datei wird mit ihrem Pfad gemeldet.
"""
from __future__ import annotations

import argparse
import json
import os
import subprocess
import sys
import tempfile
from dataclasses import dataclass, field
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

import bundle_quellen as quellen
import patch_io
import bundle_reste
from bundle_quellen import UNVERGLEICHEN

BUNDLE = quellen.BUNDLE
@dataclass
class Ergebnis:
    status: str
    fehler: list[str] = field(default_factory=list)
    quellen: str | None = None
    anker: str = ""
    liste: str | None = None


def auspacken(root: Path, basis: str, ziel: Path) -> str | None:
    archiv = subprocess.run(["git", "-C", str(root), "archive", "--format=tar", basis],
                            capture_output=True)
    if archiv.returncode != 0:
        grund = archiv.stderr.decode("utf-8", "replace").strip().splitlines()
        return f"Basis {basis} nicht lesbar: {grund[0][:160] if grund else 'git archive fehlgeschlagen'}"
    if subprocess.run(["tar", "-xf", "-"], cwd=ziel, input=archiv.stdout, capture_output=True).returncode:
        return f"Basis {basis} nicht entpackbar"
    return None


def _scan(basis: Path) -> tuple[set[str], set[str]]:
    dateien: set[str] = set(); links: set[str] = set()
    for pfad in basis.rglob("*"):
        rel = pfad.relative_to(basis).as_posix()
        if rel in (".git", ".wpatch-journal") or rel.startswith((".git/", ".wpatch-journal/")):
            continue  # Repo-Metadaten und Journal entstehen beim Lauf, nicht aus Basis+Patch
        if "__pycache__" in rel.split("/") or rel.endswith(".pyc"):
            continue  # Bytecode ist laufzeit- und versionsabhaengig; bundle_bauen baut ihn nie nach
        if bundle_reste.marke(rel):
            continue  # Freigabe-/Checkpoint-Marke: lokal, in keiner Basis und kein Rest
        if pfad.is_symlink():
            links.add(rel)
        elif pfad.is_file():
            dateien.add(rel)
    return dateien, links


_VERFOLGT: dict[str, frozenset[str]] = {}


def _verfolgt(root: Path) -> frozenset[str]:
    """Dateien unter audit/, die im HEAD oder im Index stehen.

    Der Index zaehlt mit, weil ein frischer Bericht erst durch seinen eigenen
    Commit in HEAD kommt; ohne diese Zeile blockiert der Laufbeleg genau den
    Commit, der den Bericht bringt.
    """
    schluessel = str(root)
    if schluessel not in _VERFOLGT:
        dateien: set[str] = set()
        for args in (("ls-tree", "-r", "--name-only", "HEAD"), ("ls-files",)):
            lauf = subprocess.run(["git", "-C", str(root), *args, "--", quellen.AUDIT_ORDNER],
                                  capture_output=True, text=True)
            if lauf.returncode == 0:
                dateien |= {z.strip() for z in lauf.stdout.splitlines() if z.strip()}
        _VERFOLGT[schluessel] = frozenset(dateien)
    return _VERFOLGT[schluessel]


def _ausserhalb(rel: str, root: Path) -> bool:
    """Ausgenommen sind Stempel und Verlauf, der Auditbericht selbst und im HEAD
    verfolgte Dateien unter audit/. Eine dort abgelegte Fremddatei nicht."""
    if any(rel == pfad or (pfad.endswith("/") and rel.startswith(pfad)) for pfad in UNVERGLEICHEN):
        return True
    if rel.startswith(quellen.AUDIT_ORDNER):
        return rel in _verfolgt(root)
    return False


def baumvergleich(root: Path, ziel: Path, erwartet: set[str]) -> list[str]:
    abweichungen: list[str] = []
    gerechnet, gerechnet_links = _scan(ziel)
    gerechnet = {rel for rel in gerechnet if not _ausserhalb(rel, root)}
    for rel in sorted(gerechnet_links):
        abweichungen.append(f"Symlink nicht erlaubt: {rel}")
    for rel in sorted(gerechnet):
        echt = root / rel
        if not echt.is_file():
            abweichungen.append(f"nur in der Rekonstruktion: {rel}")
        elif echt.read_bytes() != (ziel / rel).read_bytes():
            abweichungen.append(f"weicht ab: {rel}")
    vorhanden, vorhanden_links = _scan(root)
    vorhanden = {rel for rel in vorhanden if not _ausserhalb(rel, root)}
    for rel in sorted(vorhanden_links):
        abweichungen.append(f"Symlink nicht erlaubt: {rel}")
    soll = bundle_reste.aus(vorhanden)
    for rel in sorted(vorhanden - gerechnet - erwartet):
        abweichungen.append(f"Liste veraltet: + {rel}" if rel in soll
                            else f"nicht aus Basis+Bundle und nicht erwartet: {rel}")
    return abweichungen


def _ende(q: quellen.Quellen, status: str, fehler: list[str]) -> Ergebnis:
    return Ergebnis(status, fehler, q.basis, q.anker_commit, q.liste_commit)


def pruefe(root: Path) -> Ergebnis:
    pakete = sorted((root / BUNDLE).glob("*.wpatch.json"))
    if not pakete:
        return Ergebnis(quellen.FEHLT, [f"kein Bundle in {BUNDLE}/"])
    q = quellen.ermittle(root)
    if q.fehler:
        return _ende(q, quellen.FAIL, q.fehler)
    try:
        basen = {str(json.loads(p.read_text(encoding="utf-8")).get("base_revision") or "") for p in pakete}
    except (OSError, UnicodeDecodeError, json.JSONDecodeError):
        return _ende(q, quellen.FAIL, [f"Patchdatei in {BUNDLE}/ nicht lesbar"])
    if len(basen) != 1 or not next(iter(basen)):
        return _ende(q, quellen.FAIL, ["Patchdateien nennen keine eindeutige Basis"])
    basiswert = basen.pop()
    if basiswert != q.basis:
        quellen_liste = ", ".join(quellen.QUELLEN)
        return _ende(q, quellen.FAIL, [f"Bundle-Basis {basiswert} weicht von der Quellenbasis {q.basis} ab ({quellen_liste}); ein Bundle gegen einen fremden Commit wird nicht anerkannt"])
    if str(q.anker.get("basis") or "") != basiswert:
        return _ende(q, quellen.FAIL, [f"Basis {basiswert} weicht von der im Anker-Commit {q.anker_commit} festgelegten Basis {q.anker.get('basis')} ab ({quellen.VERTRAG}); die Basis laesst sich nicht zusammen mit dem Bundle umschreiben"])
    namen = sorted(pfad.name for pfad in pakete)
    if sorted(q.namen) != namen:
        fehlt = [name for name in q.namen if name not in namen]
        dazu = [name for name in namen if name not in q.namen]
        teile = [f"fehlen: {', '.join(fehlt)}"] if fehlt else []
        if dazu:
            teile.append(f"unerwartet: {', '.join(dazu)}")
        return _ende(q, quellen.FAIL, [f"Bundle weicht von bundle.patches ab ({'; '.join(teile)})"])
    if q.liste_soll and sorted(q.liste_soll) != namen:
        return _ende(q, quellen.FAIL, [
            f"bundle.patches weicht von der im Listen-Anker-Commit {q.liste_commit} festgelegten "
            f"Liste ab ({', '.join(sorted(q.liste_soll))})"
        ])
    with tempfile.TemporaryDirectory() as tmp:
        ziel = Path(tmp)
        problem = auspacken(root, q.basis or "", ziel)
        if problem:
            return _ende(q, quellen.FAIL, [problem])
        abweichungen: list[str] = []
        for pfad in pakete:
            lauf = subprocess.run(
                [sys.executable, str(root / "scripts/patcher/patch_cli.py"), "apply",
                 "--root", str(ziel), "--patch", str(pfad)],
                capture_output=True, text=True,
                env={**os.environ, "PYTHONDONTWRITEBYTECODE": "1"},
            )
            if lauf.returncode != 0:
                abweichungen.append(f"{pfad.name}: Anwenden scheitert ({patch_io.fehlertext(lauf)})")
        erwartet, fehler = bundle_reste.lade(ziel)
        if fehler:
            return _ende(q, quellen.FAIL, fehler)
        abweichungen += baumvergleich(root, ziel, erwartet | {f"{BUNDLE}/{name}" for name in namen})
    status = quellen.PASS if not abweichungen else quellen.FAIL
    return _ende(q, status, abweichungen)


PFAD_BEFUNDE = (
    "nicht aus Basis+Bundle und nicht erwartet: ",
    "weicht ab: ",
    "nur in der Rekonstruktion: ",
    "Liste veraltet: ",
    "Symlink nicht erlaubt: ",
)
REST_GRENZE = 20


def meldungen(fehler: list[str]) -> list[str]:
    """Pfadabweichungen immer vollstaendig, den Rest gekappt — nie still."""
    pfad = [zeile for zeile in fehler if zeile.startswith(PFAD_BEFUNDE)]
    rest = [zeile for zeile in fehler if zeile not in pfad]
    zeilen = list(pfad) + rest[:REST_GRENZE]
    if len(rest) > REST_GRENZE:
        zeilen.append(
            f"... {len(rest) - REST_GRENZE} weitere Befunde nicht angezeigt; "
            f"{len(pfad)} Pfadabweichungen stehen oben vollstaendig"
        )
    return zeilen


def main(argv: list[str] | None = None) -> int:
    zerleger = argparse.ArgumentParser(description="Patch-Bundle gegen seine Basis nachrechnen")
    zerleger.add_argument("--root", default=".")
    zerleger.add_argument("--check", action="store_true", help="Quellen, Anker und Basis mit ausgeben")
    args = zerleger.parse_args(argv)
    lauf = pruefe(Path(args.root).resolve())
    print(f"BUNDLE: {lauf.status}")
    if args.check:
        if lauf.quellen:
            print(f"BUNDLE-QUELLEN: {', '.join(quellen.QUELLEN + (quellen.SPIEGEL,))} nennen {lauf.quellen}")
        if lauf.anker:
            print(f"BUNDLE-ANKER: Commit {lauf.anker} verlangt {lauf.quellen}")
        dateien = len(sorted((Path("config/patches")).glob("*.wpatch.json")))
        print(f"BUNDLE-LISTE: {lauf.liste or f'{dateien} Patchdateien im Buendel'}")
    for zeile in meldungen(lauf.fehler):
        print(f"- {zeile}")
    return 0 if lauf.status == quellen.PASS else 1


if __name__ == "__main__":
    sys.exit(main())
