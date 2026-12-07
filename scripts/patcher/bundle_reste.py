#!/usr/bin/env python3
"""Einziger Eigentuemer von config/bundle-reste.txt: lesen, pruefen, schreiben.

Die Liste enthaelt ausschliesslich Einzelpfade, die beim Lauf entstehen und nie
aus Basis+Patch kommen koennen: Build-Endprodukte, Laufzeitdateien, Bytecode.
Neue Pfade werden nur mit --neu uebernommen, damit kein Generatorlauf fremde
Dateien adelt.
"""
from __future__ import annotations

import argparse
import sys
from pathlib import Path

GRUPPEN = (".agents_factory", "cpp-core/build", "build/assets", "artifacts")
LISTE = "config/bundle-reste.txt"
# Lokale Workflow-Marken: Freigabe und Checkpoint-Stand existieren nur auf
# einem Arbeitsplatz mit offenem Vorgang. Sie stehen in keiner Basis, sind
# nicht versioniert und gehoeren deshalb in keine Erwartungsliste.
MARKEN = frozenset({"COMMIT.OK", "Status.0", "Status.1", ".env"})
# Maschinenrest: Verzeichnisse, die nur ein Arbeitsplatz mit offenem Vorgang
# hat (Agentenlaeufe, Job-Ergebnisse, erzeugte Hooks, Board-Aufgaben). Sie
# entstehen nie aus Basis+Patch und nie aus dem Gate; eine Erwartungsliste mit
# ihnen ist in einem frischen Clone unerfuellbar. Sie werden weder erwartet
# noch als fremde Datei gemeldet.
MASCHINE = ("artifacts/agents/", ".agents_factory/agent_result/",
            ".agents_factory/jobs/", ".agents_factory/board/tasks/",
            ".agents_factory/ci/hooks/")


def marke(rel: str) -> bool:
    """Wahr fuer lokale Workflow-Marken; sie gehoeren in keinen Baumvergleich."""
    return rel.rsplit("/", 1)[-1] in MARKEN


def aus(pfade: set[str]) -> set[str]:
    """Filtert relative Pfade auf die Generatorordner und Bytecode."""
    reste = {pfad for pfad in pfade if pfad == ".git" or pfad.endswith(".pyc")
             or any(pfad.startswith(gruppe + "/") for gruppe in GRUPPEN)}
    return {pfad for pfad in reste
            if not marke(pfad) and not pfad.startswith(MASCHINE)}


def _baum(root: Path) -> set[str]:
    return {datei.relative_to(root).as_posix() for datei in root.rglob("*")
            if datei.is_file() and not datei.is_symlink() and ".git/" not in datei.relative_to(root).as_posix()}


def links(root: Path) -> list[str]:
    """Symlinks in den Generatorordnern: nie erwartet, immer FAIL."""
    return sorted(datei.relative_to(root).as_posix() for datei in root.rglob("*")
                  if datei.is_symlink() and aus({datei.relative_to(root).as_posix()}))


def soll(root: Path) -> set[str]:
    """Alle Pfade, die der Generator in die Liste schreiben wuerde."""
    return aus(_baum(root) | {".git"})


def lade(root: Path) -> tuple[set[str], list[str]]:
    """Liest und validiert die Liste aus dem uebergebenen Baum (Basis+Patch)."""
    pfad = root / LISTE
    if not pfad.is_file():
        return set(), [f"{LISTE} fehlt; ohne Erwartungsliste ist kein Rest pruefbar"]
    eintraege = {zeile.strip() for zeile in pfad.read_text(encoding="utf-8").splitlines() if zeile.strip()}
    if not eintraege:
        return set(), [f"{LISTE} ist leer; ohne Erwartungsliste ist kein Rest pruefbar"]
    muster = sorted(wert for wert in eintraege if "*" in wert or "?" in wert)
    if muster:
        return set(), [f"{LISTE}: Muster statt Einzelpfade: {', '.join(muster[:3])}"]
    krumm = sorted(wert for wert in eintraege
                   if not wert or wert.startswith(("/", "./")) or wert.endswith("/")
                   or "\\" in wert or "//" in wert or ".." in wert.split("/") or "." in wert.split("/"))
    if krumm:
        return set(), [f"{LISTE}: ungueltige Pfade: {', '.join(krumm[:3])}"]
    return eintraege, []


def schreiben(root: Path, neu: list[str] | None = None) -> tuple[int, list[str]]:
    """Schreibt die Liste; nur mit --neu <pfad> genannte Pfade werden uebernommen."""
    ist, liste_fehler = lade(root)
    liste_fehler = liste_fehler + [f"Symlink in der Erwartungsliste: {pfad}" for pfad in links(root)]
    if liste_fehler:
        ist = set()  # ohne gueltige Liste ist jeder Pfad neu: fail-closed
    ziel = soll(root)
    fehlend, ueberzaehlig = ziel - ist, ist - ziel
    genannt = set(neu or ())
    fremd = sorted(genannt - fehlend)
    offen = sorted(fehlend - genannt)
    zeilen = [f"Liste veraltet: - {pfad} (nicht aus Basis+Bundle und nicht aus dem Baum)" for pfad in sorted(ueberzaehlig)]
    zeilen += [f"Liste veraltet: ? {pfad} (--neu nennt keinen fehlenden Pfad)" for pfad in fremd]
    zeilen += [f"Liste veraltet: + {pfad} (nur mit --neu {pfad} uebernehmen)" for pfad in offen]
    zeilen += liste_fehler
    if zeilen:
        return 1, zeilen + ["LISTE: FAIL — fremde Pfade werden nicht stillschweigend erwartet"]
    (root / LISTE).parent.mkdir(parents=True, exist_ok=True)
    (root / LISTE).write_text("".join(f"{pfad}\n" for pfad in sorted(ziel)), encoding="utf-8")
    return 0, [f"LISTE: {len(ziel)} Pfade geschrieben (+{len(genannt)} / -{len(ueberzaehlig)})"]


def main(argv: list[str] | None = None) -> int:
    zerleger = argparse.ArgumentParser(description="Erwartungsliste der Bundle-Reste pflegen")
    zerleger.add_argument("--root", default=".")
    zerleger.add_argument("--schreiben", action="store_true")
    zerleger.add_argument("--check", action="store_true")
    zerleger.add_argument("--neu", action="append", metavar="PFAD",
                          help="genau diesen neuen Pfad uebernehmen (mehrfach erlaubt)")
    args = zerleger.parse_args(argv)
    root = Path(args.root).resolve()
    if args.schreiben:
        code, zeilen = schreiben(root, args.neu)
        print("\n".join(zeilen))
        return code
    ist, fehler = lade(root)
    if fehler:
        print("\n".join(fehler))
        return 1
    ziel = soll(root)
    fehlend, ueberzaehlig = ziel - ist, ist - ziel
    for pfad in links(root):
        print(f"Symlink in der Erwartungsliste: {pfad}")
    if links(root):
        return 1
    for pfad in sorted(fehlend):
        print(f"Liste veraltet: + {pfad}")
    for pfad in sorted(ueberzaehlig):
        print(f"Liste veraltet: - {pfad}")
    print(f"LISTE: {'PASS' if not fehlend and not ueberzaehlig else 'FAIL'} ({len(ziel)} Pfade)")
    return 0 if not fehlend and not ueberzaehlig else 1


if __name__ == "__main__":
    sys.exit(main())
