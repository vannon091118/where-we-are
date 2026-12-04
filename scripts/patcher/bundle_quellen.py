#!/usr/bin/env python3
"""Quellen, Anker und Pflichtliste der Bundle-Basis — je Datei genau ein Lesevorgang."""
from __future__ import annotations

import json
import subprocess
from dataclasses import dataclass, field
from pathlib import Path

BUNDLE = "config/patches"
VERTRAG = "config/patch-contracts.json"
QUELLEN = (VERTRAG, "config/evidence-map.json")
SPIEGEL = "docs/08-validation/patch-mirror.json"
PASS, FAIL, FEHLT = "BUNDLE_PASS", "BUNDLE_FAIL", "BUNDLE_MISSING"


@dataclass
class Quellen:
    basis: str | None = None
    vertrag: dict = field(default_factory=dict)
    anker: dict = field(default_factory=dict)
    anker_commit: str = ""
    liste_commit: str | None = None
    liste_soll: list[str] = field(default_factory=list)
    fehler: list[str] = field(default_factory=list)

    @property
    def namen(self) -> list[str]:
        liste = self.vertrag.get("patches")
        return [str(name) for name in liste] if isinstance(liste, list) else []


def git(root: Path, *args: str) -> str | None:
    lauf = subprocess.run(["git", "-C", str(root), *args], capture_output=True, text=True)
    return lauf.stdout if lauf.returncode == 0 else None


def _json(pfad: Path) -> tuple[dict, list[str]]:
    try:
        daten = json.loads(pfad.read_text(encoding="utf-8"))
    except (OSError, UnicodeDecodeError, json.JSONDecodeError) as exc:
        return {}, [f"{pfad.as_posix()} nicht lesbar: {exc}"]
    return (daten if isinstance(daten, dict) else {}), []


def _basis(block: dict, rel: str) -> tuple[str, list[str]]:
    wert = str(block.get("basis") or "")
    return wert, [] if wert else [f"{rel}: bundle.basis fehlt; ohne Vorgabe ist keine Basis pruefbar"]


def _anker(root: Path, marke: str) -> tuple[dict, str, list[str]]:
    liste = git(root, "log", "--format=%H", "-S", f'"{marke}"', "--", VERTRAG)
    if liste is None:
        return {}, "", [f"git log nicht lesbar; ohne Historie ist {marke} nicht prüfbar"]
    commits = [zeile.strip() for zeile in liste.splitlines() if zeile.strip()]
    if not commits:
        return {}, "", []
    commit = commits[-1]
    roh = git(root, "show", f"{commit}:{VERTRAG}")
    if roh is None:
        return {}, commit, [f"Anker-Commit {commit} nicht lesbar; ohne ihn ist die Basis nicht geprueft"]
    try:
        daten = json.loads(roh)
    except json.JSONDecodeError:
        return {}, commit, [f"Anker-Commit {commit}: {VERTRAG} ist kein JSON"]
    block = daten.get("bundle") if isinstance(daten, dict) else None
    return (block if isinstance(block, dict) else {}), commit, []


def ermittle(root: Path) -> Quellen:
    ergebnis = Quellen()
    vertrag, fehler = _json(root / VERTRAG)
    ergebnis.vertrag = vertrag.get("bundle") if isinstance(vertrag.get("bundle"), dict) else {}
    ergebnis.fehler += fehler
    werte: dict[str, str] = {}
    for rel in QUELLEN:
        datei, problem = _json(root / rel)
        block = datei.get("bundle") if isinstance(datei.get("bundle"), dict) else {}
        ergebnis.fehler += problem
        wert, problem = _basis(block, rel)
        ergebnis.fehler += problem
        if wert:
            werte[rel] = wert
    spiegel = root / SPIEGEL
    if not spiegel.is_file():
        ergebnis.fehler.append(f"{SPIEGEL} fehlt; die dritte Basisquelle ist Pflicht")
    else:
        datei, problem = _json(spiegel)
        ergebnis.fehler += problem
        wert = str(datei.get("sourceRevision") or "")
        if wert:
            werte[SPIEGEL] = wert
        else:
            ergebnis.fehler.append(f"{SPIEGEL}: sourceRevision fehlt")
    if len(set(werte.values())) > 1:
        paar = "; ".join(f"{rel} = {wert}" for rel, wert in werte.items())
        ergebnis.fehler.append(f"Quellen widersprechen sich ({paar}); solange sie nicht uebereinstimmen, "
                               "wird keine Bundle-Basis anerkannt")
    ergebnis.basis = werte.get(VERTRAG)
    ergebnis.anker, ergebnis.anker_commit, problem = _anker(root, "basis")
    if not ergebnis.anker_commit and not problem:
        problem = [f"kein Commit mit basis in {VERTRAG}; Anker fehlt"]
    ergebnis.fehler += problem
    block, liste_commit, problem = _anker(root, "patches")
    ergebnis.fehler += problem
    if liste_commit:
        ergebnis.liste_commit = liste_commit
        liste = block.get("patches")
        ergebnis.liste_soll = [str(name) for name in liste] if isinstance(liste, list) else []
    return ergebnis

# Auditbericht, Stempel und Verlauf entstehen NACH dem Stand-Commit und duerfen
# sich laut audit_bericht.ERLAUBT_NACH_STAND seither aendern; im Bundle wuerden
# sie die Abnahme gegen ihren eigenen Stand sperren.
# Der Bericht und seine Belegdatei sind immer ausgenommen. Andere Dateien unter
# audit/ nur, wenn sie im HEAD verfolgt sind (committet, also gelesen); eine
# abgelegte Fremddatei faellt damit im Baumvergleich auf.
AUDIT_BERICHT = ("audit/phase-newworld.md", "audit/belege/phase-newworld.txt")
AUDIT_ORDNER = "audit/"
UNVERGLEICHEN = (*AUDIT_BERICHT, "config/run-evidence.json", "docs/00-governance/agent-verlauf.md")
SKIP = ("__pycache__/", "cpp-core/build/", "build/", "host/build/", "config/patches/",
        "artifacts/", ".agents_factory/agent_result/", ".agents_factory/.env",
        ".wpatch-journal/", AUDIT_ORDNER, *UNVERGLEICHEN)
GRUPPEN = (("01-kern", "simcore/"), ("02-akzeptanz", "cpp-core/"),
           ("03-patcher", "scripts/patcher/"), ("04-skripte", "scripts/"),
           ("05-config", "config/"), ("06-belege", "docs/"))
