#!/usr/bin/env python3
"""Beleg je Arbeitsstand: `config/run-evidence.json` gebunden an Aenderungen.

Der Beleg nennt entweder einen Lauf im lokalen Archiv oder einen Ersatz mit
Werkzeug-Ergebnis. `stand` ist der SHA-256 ueber Pfad und Inhalts-Hash jeder
Aenderung, die Belegdatei ausgenommen. Sind Pfade gestaged, zaehlt der Inhalt
im Index, also genau das, was `git commit` schreibt; sonst der Arbeitsbaum.
Auf sauberem Baum prueft die Stufe jeden Commit seit dem ersten Stand-Beleg
gegen seinen eigenen Diff, damit `--no-verify` nicht still bleibt.
"""
from __future__ import annotations

import sys

sys.dont_write_bytecode = True

import hashlib
import json
from datetime import date
from pathlib import Path

import run_evidence_beleg as beleg
import gitquery
from preflight_git import git_status

EVIDENZ = "config/run-evidence.json"
ARCHIV = ".agents_factory/agent_result/jobs"
ARTEN = {"factory", "ersatz"}
# Fassung der Standbildung. Der Stempel schreibt sie mit; die Commit-Kette
# prueft ab dem ersten Commit mit dieser Fassung. Aeltere Belege entstanden
# mit dem kombinierten Merge-Diff und sind mit dem heutigen Stand nicht
# vergleichbar; sie werden nicht stillschweigend als gruen gefuehrt, sondern
# liegen vor dem Anfang der Kette.
STAND_VERSION = 3
STATUS_OK = {"success", "completed_with_errors"}


def stand(zeilen: list[tuple[str, str]]) -> str:
    hash_ = hashlib.sha256()
    for rel, inhalt in sorted(zeilen):
        hash_.update(f"{rel}\t{inhalt}\n".encode("utf-8"))
    return hash_.hexdigest()


def _staged(root: Path) -> list[str]:
    roh = gitquery.bytes_out(root, "diff", "--cached", "--name-only", "-z")
    if not roh:
        return []
    return [teil.decode("utf-8", "replace") for teil in roh.split(b"\0") if teil]


def _inhalt(blob: bytes | None) -> str:
    return hashlib.sha256(blob).hexdigest() if blob is not None else "weg"


ABGELEITET = ("config/patches/",)


STEMPELFELDER = ("datum", "stand", "standVersion")


def beleg_nur_gestempelt(alt: bytes | None, neu: object) -> bool:
    """Wahr, wenn sich nur Datum, Stand und Standfassung unterscheiden.

    Ein frischer Stempel ist erlaubt; jede Aenderung an `beleg`, `art` oder den
    uebrigen Feldern ist eine Behauptung ohne Arbeitsstand und blockt.
    """
    if not alt or not isinstance(neu, dict):
        return False
    try:
        vorher = json.loads(alt.decode("utf-8"))
    except (UnicodeDecodeError, json.JSONDecodeError):
        return False
    if not isinstance(vorher, dict):
        return False
    aussen_vor = {k: v for k, v in vorher.items() if k != "arbeit"}
    aussen_neu = {k: v for k, v in neu.items() if k != "arbeit"}
    if aussen_vor != aussen_neu:
        return False
    vorher_arbeit = vorher.get("arbeit")
    neu_arbeit = neu.get("arbeit")
    if not isinstance(vorher_arbeit, dict) or not isinstance(neu_arbeit, dict):
        return False
    for schluessel in set(vorher_arbeit) | set(neu_arbeit):
        if schluessel in STEMPELFELDER:
            continue
        if vorher_arbeit.get(schluessel) != neu_arbeit.get(schluessel):
            return False
    return True


def _zaehlt(rel: str) -> bool:
    """Abgeleitete Artefakte (Patch-Bundle) gehoeren nicht in den Beleg-Stempel."""
    return rel != EVIDENZ and not rel.startswith(ABGELEITET)


def stand_aus(root: Path, changes: dict[str, str]) -> str:
    staged = [rel for rel in _staged(root) if _zaehlt(rel)]
    if staged:
        return stand(sorted((rel, _inhalt(gitquery.bytes_out(root, "show", f":{rel}"))) for rel in staged))
    zeilen: list[tuple[str, str]] = []
    for rel in changes:
        if not _zaehlt(rel):
            continue
        pfad = root / rel
        try:
            inhalt = _inhalt(pfad.read_bytes()) if pfad.is_file() else "weg"
        except OSError:
            inhalt = "unlesbar"
        zeilen.append((rel, inhalt))
    return stand(zeilen)


def archiv_ids(root: Path) -> list[int]:
    basis = root / ARCHIV
    if not basis.is_dir():
        return []
    return sorted(
        int(pfad.name) for pfad in basis.iterdir() if pfad.is_dir() and pfad.name.isdigit()
    )


def _manifest(root: Path, archiv: list[int]) -> tuple[str | None, bool]:
    if not archiv:
        return None, False
    pfad = root / ARCHIV / str(max(archiv)) / "manifest.json"
    try:
        daten = json.loads(pfad.read_text(encoding="utf-8"))
    except (OSError, UnicodeDecodeError, json.JSONDecodeError):
        return None, False
    return str(daten.get("status") or ""), "checkpoint" in daten


def pruefe(
    eintrag: dict | None,
    fehler: list[str],
    stand_ist: str | None,
    soll_datum: str,
    archiv: list[int],
    manifest_status: str | None,
    manifest_checkpoint: bool,
) -> list[str]:
    blocks = list(fehler)
    if eintrag is None:
        return blocks + [
            f"Arbeitsstand ohne Beleg: {EVIDENZ} fehlt; "
            "python3 scripts/preflight_run_evidence.py --stempel"
        ]
    arbeit = eintrag.get("arbeit") if isinstance(eintrag, dict) else None
    if not isinstance(arbeit, dict):
        return blocks + [f"{EVIDENZ}: 'arbeit' muss ein Objekt sein"]
    art = arbeit.get("art")
    if art not in ARTEN:
        return blocks + [f"{EVIDENZ}: art muss factory oder ersatz sein"]
    if str(arbeit.get("datum") or "") != soll_datum:
        blocks.append(
            f"{EVIDENZ}: datum {arbeit.get('datum') or 'fehlt'} != {soll_datum}"
        )
    if stand_ist is not None and str(arbeit.get("stand") or "") != stand_ist:
        blocks.append(
            f"{EVIDENZ}: stand passt nicht zum Arbeitsstand "
            f"({str(arbeit.get('stand') or 'fehlt')[:12]} != {stand_ist[:12]}); "
            "python3 scripts/preflight_run_evidence.py --stempel"
        )
    if art == "factory":
        if not archiv:
            blocks.append("Belegart factory ohne lokales Archiv; kein Lauf nachweisbar")
        elif manifest_status not in STATUS_OK:
            blocks.append(
                f"Belegart factory: Manifest-Status {manifest_status or 'fehlt'} nicht abgeschlossen"
            )
        elif not manifest_checkpoint:
            blocks.append("Belegart factory: Manifest ohne Checkpoint-Eintrag")
    else:
        for feld in ("grund", "beleg"):
            if not str(arbeit.get(feld) or "").strip():
                blocks.append(f"{EVIDENZ}: Ersatzbeleg ohne {feld}")
        agenten = arbeit.get("agenten")
        if not isinstance(agenten, list) or not agenten:
            blocks.append(f"{EVIDENZ}: Ersatzbeleg ohne agenten-Liste")
    return blocks


def _lade(root: Path) -> tuple[dict | None, list[str]]:
    pfad = root / EVIDENZ
    if not pfad.exists():
        return None, []
    try:
        return json.loads(pfad.read_text(encoding="utf-8")), []
    except (OSError, UnicodeDecodeError, json.JSONDecodeError) as exc:
        return None, [f"{EVIDENZ} unlesbar: {exc}"]


def run(root: Path, blocking: list[str], changes: dict[str, str]) -> None:
    """`changes` ist der ungefilterte Git-Status; die Belegdatei zaehlt nur als Pruefling."""
    if not changes:
        from preflight_commit_chain import commit_kette

        blocking.extend(commit_kette(root))
        return
    eintrag, fehler = _lade(root)
    status, checkpoint = _manifest(root, archiv_ids(root))
    andere = [rel for rel in changes if _zaehlt(rel)]
    if (
        changes
        and not andere
        and all(rel == EVIDENZ for rel in changes)
        and not beleg_nur_gestempelt(gitquery.bytes_out(root, "show", f"HEAD:{EVIDENZ}"), eintrag)
    ):
        blocking.append(
            f"{EVIDENZ}: nur der Beleg geaendert, kein Arbeitsstand dazu; "
            "Belegzahlen ohne Aenderung sind unbelegt"
        )
    blocking.extend(
        pruefe(
            eintrag,
            fehler,
            stand_aus(root, changes) if andere else None,
            date.today().isoformat(),
            archiv_ids(root),
            status,
            checkpoint,
        )
    )


def stempel(root: Path) -> int:
    hat_git, changes, fehler = git_status(root)
    if not hat_git or fehler:
        print(f"BLOCK: Git-Status nicht lesbar: {fehler or 'kein Repository'}")
        return 1
    pfad = root / EVIDENZ
    try:
        daten = json.loads(pfad.read_text(encoding="utf-8"))
    except (OSError, UnicodeDecodeError, json.JSONDecodeError) as exc:
        print(f"BLOCK: {EVIDENZ} fehlt oder ist unlesbar: {exc}")
        return 1
    arbeit = daten.setdefault("arbeit", {})
    fakten = beleg.messe(root, changes)
    if fakten is None:
        return 1
    text, fehler = beleg.einsetzen(str(arbeit.get("beleg") or ""), fakten)
    if fehler:
        for zeile in fehler:
            print(f"BLOCK: {zeile}")
        return 1
    arbeit["beleg"] = text
    arbeit["datum"] = date.today().isoformat()
    arbeit["stand"] = stand_aus(root, changes)
    arbeit["standVersion"] = STAND_VERSION
    pfad.write_text(
        json.dumps(daten, ensure_ascii=False, indent=2) + "\n", encoding="utf-8"
    )
    print(f"Stempel gesetzt: {arbeit['stand']} ({len(changes)} Aenderungen)")
    return 0


def self_test() -> None:
    assert stand([]) == stand([])
    assert stand([("a", "1")]) == stand([("a", "1")])
    assert stand([("a", "1")]) != stand([("a", "2")])
    assert stand([("a", "1")]) != stand([("b", "1")])
    assert stand([("a", "1"), ("b", "2")]) == stand([("b", "2"), ("a", "1")])
    heute = "2026-12-03"
    ersatz = {
        "arbeit": {
            "art": "ersatz",
            "datum": heute,
            "stand": "abc",
            "grund": "kein Schluessel",
            "beleg": "doctor: 0",
            "agenten": ["A"],
        }
    }
    assert pruefe(ersatz, [], "abc", heute, [], None, False) == []
    assert any("stand passt nicht" in item for item in pruefe(ersatz, [], "def", heute, [], None, False))
    alt = {**ersatz, "arbeit": {**ersatz["arbeit"], "datum": "2026-12-01"}}
    assert any("!= 2026-12-03" in item for item in pruefe(alt, [], "abc", heute, [], None, False))
    ohne = {**ersatz, "arbeit": {**ersatz["arbeit"], "beleg": ""}}
    assert any("ohne beleg" in item for item in pruefe(ohne, [], "abc", heute, [], None, False))
    kaputt = {"arbeit": {**ersatz["arbeit"], "art": "fantasie"}}
    assert any("art muss" in item for item in pruefe(kaputt, [], "abc", heute, [], None, False))
    fabrik = {"arbeit": {"art": "factory", "datum": heute, "stand": "abc"}}
    assert any("ohne lokales Archiv" in item for item in pruefe(fabrik, [], "abc", heute, [], None, False))
    assert pruefe(fabrik, [], "abc", heute, [7], "success", True) == []
    assert any("ohne Checkpoint" in item for item in pruefe(fabrik, [], "abc", heute, [7], "success", False))
    assert any("Manifest-Status" in item for item in pruefe(fabrik, [], "abc", heute, [7], None, True))
    assert any("ohne Beleg" in item for item in pruefe(None, [], "abc", heute, [], None, False))
    assert pruefe({**ersatz, "arbeit": {**ersatz["arbeit"], "stand": "egal"}}, [], None, heute, [], None, False) == []
    assert any("ohne grund" in item for item in pruefe({**ersatz, "arbeit": {"art": "ersatz", "datum": heute}}, [], None, heute, [], None, False))
    print("preflight_run_evidence: Selbsttest bestanden")


if __name__ == "__main__":
    if "--self-test" in sys.argv:
        self_test()
        raise SystemExit(0)
    if "--stempel" in sys.argv:
        raise SystemExit(stempel(Path.cwd()))
    print("Aufruf: python scripts/preflight_run_evidence.py [--self-test|--stempel]")
    raise SystemExit(2)
