#!/usr/bin/env python3
"""Pipeline-Signal: `Last run`, Archiv und der Beleg je Arbeitseinheit.

Die Laufdaten sind lokal und gitignored; ein frischer Klon hat kein Archiv.
Deshalb prueft diese Stufe drei entscheidbare Dinge: die Zeile in `AGENTS.md`,
ihr Rueckwaerts-Lauf gegen HEAD und die Ordnung im vorhandenen Archiv. Fuer
jeden Arbeitsstand mit Aenderungen kommt der Belegzwang dazu: entweder ein
echter Lauf im Archiv oder ein datierter Ersatzbeleg mit Werkzeug-Ergebnis.
"""
from __future__ import annotations

import json
import re
import subprocess
import sys
from datetime import date
from pathlib import Path

LAST_RUN = re.compile(r"^Last run:\s*(\d+)\s*$", re.M)
ARCHIV = ".agents_factory/agent_result/jobs"
EVIDENZ = "config/run-evidence.json"
ARTEN = {"factory", "ersatz"}
STATUS_OK = {"success", "completed_with_errors"}


def _git(root: Path, *args: str) -> str | None:
    try:
        lauf = subprocess.run(["git", *args], cwd=root, capture_output=True, text=True)
    except OSError:
        return None
    return lauf.stdout if lauf.returncode == 0 else None


def last_run(text: str | None) -> int | None:
    treffer = LAST_RUN.search(text or "")
    return int(treffer.group(1)) if treffer else None


def archiv_ids(root: Path) -> list[int]:
    basis = root / ARCHIV
    if not basis.is_dir():
        return []
    return sorted(
        int(pfad.name) for pfad in basis.iterdir() if pfad.is_dir() and pfad.name.isdigit()
    )


def pruefe(neu: int | None, alt: int | None, archiv: list[int], offen: bool) -> list[str]:
    blocks: list[str] = []
    if neu is None:
        return ["AGENTS.md ohne gueltige 'Last run: <n>'-Zeile"]
    if alt is not None and neu < alt:
        blocks.append(f"Last run rueckwaerts: {alt} -> {neu}")
    if offen and alt is not None and neu != alt:
        blocks.append("Last run geaendert bei offenem Checkpoint (Status.1)")
    if archiv and neu < max(archiv):
        blocks.append(f"Last run {neu} aelter als archivierter Run {max(archiv)}")
    return blocks


def pruefe_evidenz(
    eintrag: dict | None,
    fehler: list[str],
    archiv: list[int],
    heute: str,
    changes: dict[str, str],
    manifest_status: str | None,
    manifest_checkpoint: bool,
) -> list[str]:
    """Belegzwang je Arbeitsstand. Ohne Aenderungen gibt es nichts zu belegen."""
    if not changes:
        return []
    blocks = list(fehler)
    if eintrag is None:
        return blocks + [
            f"Arbeitsstand ohne Beleg: {EVIDENZ} fehlt (Lauf oder dokumentierter Ersatz)"
        ]
    arbeit = eintrag.get("arbeit") if isinstance(eintrag, dict) else None
    if not isinstance(arbeit, dict):
        return blocks + [f"{EVIDENZ}: 'arbeit' muss ein Objekt sein"]
    art = arbeit.get("art")
    if art not in ARTEN:
        blocks.append(f"{EVIDENZ}: art muss factory oder ersatz sein")
        return blocks
    if str(arbeit.get("datum") or "") != heute:
        blocks.append(
            f"{EVIDENZ}: datum {arbeit.get('datum') or 'fehlt'} ist nicht heute ({heute}); "
            "Beleg je Arbeitsstand neu schreiben"
        )
    if art == "factory":
        if not archiv:
            blocks.append("Belegart factory ohne lokales Archiv; kein Lauf nachweisbar")
        elif manifest_status not in STATUS_OK:
            blocks.append(f"Belegart factory: Manifest-Status {manifest_status or 'fehlt'} nicht abgeschlossen")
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


def _lade_evidenz(root: Path) -> tuple[dict | None, list[str]]:
    pfad = root / EVIDENZ
    if not pfad.exists():
        return None, []
    try:
        return json.loads(pfad.read_text(encoding="utf-8")), []
    except (OSError, UnicodeDecodeError, json.JSONDecodeError) as exc:
        return None, [f"{EVIDENZ} unlesbar: {exc}"]


def _manifest(root: Path, archiv: list[int]) -> tuple[str | None, bool]:
    if not archiv:
        return None, False
    pfad = root / ARCHIV / str(max(archiv)) / "manifest.json"
    try:
        daten = json.loads(pfad.read_text(encoding="utf-8"))
    except (OSError, UnicodeDecodeError, json.JSONDecodeError):
        return None, False
    return str(daten.get("status") or ""), "checkpoint" in daten


def run(root: Path, contents: dict[str, str], blocking: list[str], changes: dict[str, str]) -> None:
    text = contents.get("AGENTS.md")
    if text is None:
        blocking.append("AGENTS.md fehlt: Last run nicht pruefbar")
        return
    neu = last_run(text)
    alt = None
    if (root / ".git").exists():
        kopf = _git(root, "show", "HEAD:AGENTS.md")
        alt = last_run(kopf) if kopf else None
    archiv = archiv_ids(root)
    blocking.extend(pruefe(neu, alt, archiv, (root / "Status.1").exists()))
    eintrag, fehler = _lade_evidenz(root)
    status, checkpoint = _manifest(root, archiv)
    blocking.extend(
        pruefe_evidenz(eintrag, fehler, archiv, date.today().isoformat(), changes, status, checkpoint)
    )


def self_test() -> None:
    assert last_run("Last run: 78\n") == 78
    assert last_run("Last run: keine Zahl\n") is None
    assert last_run(None) is None
    assert pruefe(78, 77, [], False) == []
    assert any("rueckwaerts" in item for item in pruefe(70, 78, [], False))
    assert any("offenem Checkpoint" in item for item in pruefe(79, 78, [], True))
    assert any("aelter als archivierter" in item for item in pruefe(70, None, [78], False))
    assert pruefe(78, None, [78], False) == []
    assert pruefe(None, 78, [], False)
    heute = "2026-12-03"
    aenderung = {"scripts/a.py": "M"}
    assert pruefe_evidenz(None, [], [], heute, {}, None, False) == []
    assert any("ohne Beleg" in item for item in pruefe_evidenz(None, [], [], heute, aenderung, None, False))
    ersatz = {"arbeit": {"art": "ersatz", "datum": heute, "grund": "kein Schluessel", "beleg": "doctor: 0", "agenten": ["A"]}}
    assert pruefe_evidenz(ersatz, [], [], heute, aenderung, None, False) == []
    alt = {"arbeit": {**ersatz["arbeit"], "datum": "2026-12-01"}}
    assert any("nicht heute" in item for item in pruefe_evidenz(alt, [], [], heute, aenderung, None, False))
    ohne = {"arbeit": {**ersatz["arbeit"], "beleg": ""}}
    assert any("ohne beleg" in item for item in pruefe_evidenz(ohne, [], [], heute, aenderung, None, False))
    fabrik = {"arbeit": {"art": "factory", "datum": heute}}
    assert any("ohne lokales Archiv" in item for item in pruefe_evidenz(fabrik, [], [], heute, aenderung, None, False))
    assert pruefe_evidenz(fabrik, [], [78], heute, aenderung, "success", True) == []
    assert any("ohne Checkpoint" in item for item in pruefe_evidenz(fabrik, [], [78], heute, aenderung, "success", False))
    print("preflight_pipeline: Selbsttest bestanden")


if __name__ == "__main__":
    if "--self-test" in sys.argv:
        self_test()
        raise SystemExit(0)
    print("Aufruf: python scripts/preflight_pipeline.py --self-test")
    raise SystemExit(2)
