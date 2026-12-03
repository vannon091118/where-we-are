#!/usr/bin/env python3
"""Verlauf: Kompressionen und Distill-Reports als committete Dokumente.

Geteilt wird der Inhalt: je Artefakt liegt unter `verlauf/` ein Dokument mit
Kopf, Inhalt und Digest, verlinkt aus `docs/00-governance/agent-verlauf.md`.
`--sammeln` legt fehlende Dokumente und Zeilen an; `--check` blockt, wenn eine
lokale fertige Datei fehlt, ein Dokument fehlt oder sein Digest nicht mehr
zum lokalen Inhalt passt. Die Erkennung liegt in `verlauf_daten.scan`.
"""
from __future__ import annotations

import argparse
import json
import subprocess
import sys
import tempfile
from collections import Counter
from pathlib import Path

from verlauf_daten import JOBS, KOMPRESSION, scan

VERLAUF = "docs/00-governance/agent-verlauf.md"
DOKUMENTE = "verlauf"
SPALTEN = 6
KOPF = "| ID | Datum | Art | Lauf | Status | Dokument |"
TRENNER = "|---|---|---|---|---|---|"
FENCE = "~~~~"


def _tabelle(text: str) -> tuple[list[str], str | None]:
    """Nur Eintragszeilen; andere Tabellen im Dokument bleiben unberuehrt."""
    if KOPF not in text or TRENNER not in text:
        return [], "keine Eintraege-Tabelle"
    ids: list[str] = []
    for zeile in text.splitlines():
        if not zeile.startswith("|"):
            continue
        spalten = [teil.strip() for teil in zeile.strip("|").split("|")]
        if not spalten or not spalten[0].startswith(("K-", "D-")):
            continue
        if len(spalten) != SPALTEN:
            return [], f"Zeile mit {len(spalten)} statt {SPALTEN} Spalten: {zeile[:60]}"
        ids.append(spalten[0])
    return ids, None


def _dokument(eintrag: dict[str, str]) -> str:
    return (
        f"# {eintrag['id']}\n\n"
        f"- Datum: {eintrag['datum']}\n"
        f"- Art: {eintrag['art']}\n"
        f"- Lauf: {eintrag['lauf']}\n"
        f"- Status: {eintrag['status']}\n"
        f"- Lokale Quelle: `{eintrag['quelle']}`\n"
        f"- Inhalt sha256: `{eintrag['digest']}`\n\n"
        f"## Inhalt\n\n{FENCE}text\n{eintrag['inhalt'].rstrip()}\n{FENCE}\n"
    )


def _zeile(eintrag: dict[str, str]) -> str:
    return (
        f"| {eintrag['id']} | {eintrag['datum']} | {eintrag['art']} | "
        f"{eintrag['lauf']} | {eintrag['status']} | "
        f"[verlauf/{eintrag['id']}.md](../../verlauf/{eintrag['id']}.md) |"
    )


def _lese(root: Path) -> str | None:
    try:
        return (root / VERLAUF).read_text(encoding="utf-8")
    except OSError:
        return None


def sammeln(root: Path) -> int:
    text = _lese(root)
    if text is None:
        print(f"BLOCK: {VERLAUF} fehlt; Verlauf ist Pflicht")
        return 1
    ids, fehler = _tabelle(text)
    if fehler:
        print(f"BLOCK: {VERLAUF}: {fehler}")
        return 1
    gefunden, lesefehler = scan(root)
    if lesefehler:
        for item in lesefehler:
            print(f"BLOCK: {item}")
        return 1
    vorhanden = set(ids)
    offen = [eintrag for eintrag in gefunden if eintrag["id"] not in vorhanden]
    if not offen:
        print("Verlauf: keine neuen fertigen Artefakte")
        return 0
    (root / DOKUMENTE).mkdir(parents=True, exist_ok=True)
    for eintrag in offen:
        (root / DOKUMENTE / f"{eintrag['id']}.md").write_text(
            _dokument(eintrag), encoding="utf-8"
        )
    rows = "\n".join(_zeile(eintrag) for eintrag in offen)
    (root / VERLAUF).write_text(text.rstrip("\n") + "\n" + rows + "\n", encoding="utf-8")
    print(f"Verlauf ergaenzt: {len(offen)} Dokumente")
    for eintrag in offen:
        print(f"- {eintrag['id']} ({eintrag['art']}, {eintrag['status']})")
    return 0


def _in_head(root: Path, pfad: str) -> bool:
    """Datei existiert im HEAD-Commit, nicht nur auf der Platte."""
    result = subprocess.run(
        ["git", "cat-file", "-e", f"HEAD:{pfad}"], cwd=root, capture_output=True
    )
    return result.returncode == 0


def _zeile_in_head(root: Path, id_: str) -> bool:
    result = subprocess.run(
        ["git", "show", f"HEAD:{VERLAUF}"], cwd=root, capture_output=True, text=True
    )
    return result.returncode == 0 and id_ in _tabelle(result.stdout)[0]


def prune(root: Path) -> int:
    """Loescht lokale Kompressionen, deren Dokument mit Digest committet ist.

    Laeufe bleiben lokal: die Runtime rotiert und archiviert sie. Gelöscht wird
    nur, was der geteilte Verlauf bereits vollstaendig traegt.
    """
    text = _lese(root)
    if text is None:
        print(f"BLOCK: {VERLAUF} fehlt")
        return 1
    ids, fehler = _tabelle(text)
    if fehler:
        print(f"BLOCK: {VERLAUF}: {fehler}")
        return 1
    gefunden, lesefehler = scan(root)
    if lesefehler:
        for item in lesefehler:
            print(f"BLOCK: {item}")
        return 1
    vorhanden = set(ids)
    entfernt = 0
    for eintrag in gefunden:
        if eintrag["art"] != "Kompression" or eintrag["id"] not in vorhanden:
            continue
        dokument = root / DOKUMENTE / f"{eintrag['id']}.md"
        relativ = dokument.relative_to(root).as_posix()
        try:
            inhalt = dokument.read_text(encoding="utf-8")
        except OSError:
            print(f"uebersprungen (kein Dokument): {eintrag['quelle']}")
            continue
        if f"Inhalt sha256: `{eintrag['digest']}`" not in inhalt:
            print(f"uebersprungen (Dokument veraltet): {eintrag['quelle']}")
            continue
        if not _in_head(root, relativ) or not _zeile_in_head(root, eintrag["id"]):
            print(f"uebersprungen (nicht in HEAD committet): {eintrag['quelle']}")
            continue
        (root / eintrag["quelle"]).unlink(missing_ok=True)
        entfernt += 1
    print(f"Aufgeraeumt: {entfernt} Kompressionen")
    return 0


def check(root: Path, blocking: list[str]) -> None:
    """Jedes lokale Artefakt braucht Dokument, Zeile und passenden Digest."""
    text = _lese(root)
    if text is None:
        blocking.append(f"{VERLAUF} fehlt; Verlauf ist Pflicht")
        return
    ids, fehler = _tabelle(text)
    if fehler:
        blocking.append(f"{VERLAUF}: {fehler}")
        return
    doppelt = sorted(id_ for id_, anzahl in Counter(ids).items() if anzahl > 1)
    if doppelt:
        blocking.append(f"Verlauf doppelt: {', '.join(doppelt)}")
    gefunden, lesefehler = scan(root)
    blocking.extend(lesefehler)
    vorhanden = set(ids)
    for eintrag in gefunden:
        if eintrag["id"] not in vorhanden:
            blocking.append(
                f"Verlauf fehlt: {eintrag['id']} ({eintrag['art']}, {eintrag['quelle']}); "
                "python3 scripts/preflight_verlauf.py --sammeln"
            )
            continue
        pfad = root / DOKUMENTE / f"{eintrag['id']}.md"
        try:
            dokument = pfad.read_text(encoding="utf-8")
        except OSError:
            blocking.append(f"Verlaufsdokument fehlt: {pfad.relative_to(root).as_posix()}")
            continue
        if f"Inhalt sha256: `{eintrag['digest']}`" not in dokument:
            blocking.append(
                f"Verlaufsdokument veraltet: {pfad.relative_to(root).as_posix()}; "
                "python3 scripts/preflight_verlauf.py --sammeln"
            )


def self_test() -> None:
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        (root / "docs" / "00-governance").mkdir(parents=True)
        (root / VERLAUF).write_text(f"# Verlauf\n\n{KOPF}\n{TRENNER}\n", encoding="utf-8")
        (root / KOMPRESSION).mkdir(parents=True)
        probe = root / KOMPRESSION / "2026-12-03-0817-thema.md"
        probe.write_text("verdichteter Inhalt", encoding="utf-8")

        def job(lauf: str, nr: str, flach: bool, exit_code: int) -> None:
            ordner = root / JOBS / lauf if flach else root / JOBS / lauf / "jobs" / nr
            ordner.mkdir(parents=True)
            (ordner / "meta.json").write_text(
                json.dumps({"rolle": "distill", "id": int(lauf), "exit": exit_code}),
                encoding="utf-8",
            )
            (ordner / "result.md").write_text(f"report {lauf}", encoding="utf-8")

        job("7", "003", False, 0)
        (root / JOBS / "7" / "manifest.json").write_text(
            '{"run": 7, "beendet": "2026-12-03T08:00:00Z"}', encoding="utf-8"
        )
        job("9", "001", True, 96)
        (root / JOBS / "9" / "manifest.json").write_text(
            '{"run": 9, "jobs": [{"nr": "001", "rolle": "distill"}]}', encoding="utf-8"
        )
        archiv = root / JOBS / "jobs" / "6" / "jobs" / "003"
        archiv.mkdir(parents=True)
        (archiv / "meta.json").write_text(
            '{"rolle": "distill", "id": 6, "exit": 0}', encoding="utf-8"
        )
        (archiv / "result.md").write_text("report 6", encoding="utf-8")

        gefunden, fehler = scan(root)
        assert fehler == [], fehler
        ids = {eintrag["id"]: eintrag for eintrag in gefunden}
        assert set(ids) == {"K-2026-12-03-0817-thema", "D-7-003", "D-9-001", "D-6-003"}, ids
        assert ids["D-7-003"]["datum"] == "2026-12-03"
        assert ids["D-7-003"]["status"] == "ok"
        assert ids["D-9-001"]["status"] == "exit=96"

        bloecke: list[str] = []
        check(root, bloecke)
        assert len(bloecke) == 4, bloecke
        assert sammeln(root) == 0
        dokument = (root / DOKUMENTE / "K-2026-12-03-0817-thema.md").read_text(encoding="utf-8")
        assert "verdichteter Inhalt" in dokument
        bloecke = []
        check(root, bloecke)
        assert bloecke == [], bloecke
        assert sammeln(root) == 0

        probe.write_text("geaenderter Inhalt", encoding="utf-8")
        bloecke = []
        check(root, bloecke)
        assert any("veraltet" in item for item in bloecke), bloecke

        text = (root / VERLAUF).read_text(encoding="utf-8")
        doppelt = "| K-1 | x | x | x | x | x |\n"
        (root / VERLAUF).write_text(text + doppelt + doppelt, encoding="utf-8")
        bloecke = []
        check(root, bloecke)
        assert any("doppelt" in item for item in bloecke), bloecke
        (root / VERLAUF).write_text(text + "| K-1 | x | x |\n", encoding="utf-8")
        bloecke = []
        check(root, bloecke)
        assert any("Spalten" in item for item in bloecke), bloecke
        (root / VERLAUF).write_text(text, encoding="utf-8")

        # Laufender Job ist nicht fertig und wird nicht gesammelt.
        job("12", "001", False, 0)
        (root / JOBS / "12" / "meta.json").write_text(
            '{"rolle": "distill", "id": 12}', encoding="utf-8"
        )
        (root / JOBS / "12" / "manifest.json").write_text(
            '{"run": 12, "status": "running"}', encoding="utf-8"
        )
        gefunden, fehler = scan(root)
        assert "D-12-001" not in {eintrag["id"] for eintrag in gefunden}
        assert fehler == [], fehler

        # Unlesbare Datei ist eine benannte Blockade, kein Absturz.
        (root / KOMPRESSION / "2026-12-03-9999-kaputt.md").write_bytes(b"\xff\xfe")
        bloecke = []
        check(root, bloecke)
        assert any("unlesbar" in item for item in bloecke), bloecke
        assert sammeln(root) == 1
        (root / KOMPRESSION / "2026-12-03-9999-kaputt.md").unlink()

        # Fehlerhafter Job mit veraltetem exit=0 im Meta darf nicht als ok gelten.
        job("13", "001", False, 0)
        (root / JOBS / "13" / "manifest.json").write_text(
            '{"run": 13, "status": "completed_with_errors", ' +
            '"jobs": [{"nr": "001", "rolle": "distill", "status": "fehler"}]}',
            encoding="utf-8",
        )
        gefunden, fehler = scan(root)
        assert "D-13-001" not in {eintrag["id"] for eintrag in gefunden}
        assert any("fehlerhaft" in item for item in fehler), fehler
    print("preflight_verlauf: Selbsttest bestanden")


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--check", action="store_true", help="Verlauf gegen lokale fertige Artefakte pruefen")
    parser.add_argument("--sammeln", action="store_true", help="fehlende Dokumente und Zeilen schreiben")
    parser.add_argument("--prune", action="store_true", help="lokale Kompressionen nach committetem Digest loeschen")
    parser.add_argument("--self-test", action="store_true")
    args = parser.parse_args()
    root = Path(__file__).resolve().parent.parent
    if args.self_test:
        self_test()
        return 0
    if args.sammeln:
        return sammeln(root)
    if args.prune:
        return prune(root)
    blocking: list[str] = []
    check(root, blocking)
    for item in blocking:
        print(f"BLOCK: {item}")
    return 1 if blocking else 0


if __name__ == "__main__":
    sys.exit(main())
