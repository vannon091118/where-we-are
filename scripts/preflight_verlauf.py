#!/usr/bin/env python3
"""Verlauf: fertige Kompressionen und Distill-Reports als committetes Dokument.

Rohdaten bleiben geraeteabhaengig lokal: `.agents/kompression/` und
`.agents_factory/agent_result/` sind gitignored und gehoeren je Umgebung dem
Rechner, auf dem sie entstanden sind. Nur der Verlauf als Ganzes ist Dokument
und wird mit dem Repo geteilt: `docs/00-governance/agent-verlauf.md` nennt je
abgeschlossenem Artefakt eine Zeile. `--sammeln` haengt fehlende Zeilen an,
`--check` blockt, solange eine lokale fertige Datei im Verlauf fehlt.

Die Pruefung ist fail-closed fuer fertige Dateien und still, solange eine
Umgebung keine lokalen Artefakte hat. Sie behauptet nie, ein fremder Rechner
sei geprueft.
"""
from __future__ import annotations

import argparse
import json
import re
import sys
import tempfile
from datetime import date, datetime
from pathlib import Path

VERLAUF = "docs/00-governance/agent-verlauf.md"
KOMPRESSION = ".agents/kompression"
JOBS = ".agents_factory/agent_result"
KOPF = "| ID | Datum | Art | Lauf | Quelle (lokal) |"
TRENNER = "|---|---|---|---|---|"
ID_MUSTER = re.compile(r"^\| (K|D)-[^|]+\|")


def _datum(pfad: Path, fallback: date) -> str:
    treffer = re.match(r"(\d{4}-\d{2}-\d{2})", pfad.name)
    if treffer:
        return treffer.group(1)
    try:
        return date.fromtimestamp(pfad.stat().st_mtime).isoformat()
    except OSError:
        return fallback.isoformat()


def _distill_jobs(root: Path) -> list[Path]:
    ergebnisse: set[Path] = set()
    jobs = root / JOBS
    if not jobs.is_dir():
        return []
    for meta in jobs.rglob("meta.json"):
        try:
            daten = json.loads(meta.read_text(encoding="utf-8"))
        except (OSError, UnicodeDecodeError, json.JSONDecodeError):
            continue
        if isinstance(daten, dict) and daten.get("role") == "distill":
            ergebnis = meta.parent / "result.md"
            if ergebnis.is_file():
                ergebnisse.add(ergebnis)
    for ergebnis in jobs.rglob("distill*/result.md"):
        if ergebnis.is_file():
            ergebnisse.add(ergebnis)
    return sorted(ergebnisse)


def _run_name(pfad: Path) -> str:
    for elternteil in pfad.parents:
        if elternteil.name.startswith("distill"):
            return elternteil.parent.name
    return pfad.parent.parent.name


def artefakte(root: Path) -> list[dict[str, str]]:
    """Fertige lokale Artefakte dieser Umgebung; leer heisst nichts zu pruefen."""
    heute = date.today()
    out: list[dict[str, str]] = []
    kompression = root / KOMPRESSION
    if kompression.is_dir():
        for pfad in sorted(kompression.glob("*.md")):
            out.append({
                "id": f"K-{pfad.stem}",
                "datum": _datum(pfad, heute),
                "art": "Kompression",
                "lauf": pfad.stem,
                "quelle": f"{KOMPRESSION}/{pfad.name}",
            })
    for pfad in _distill_jobs(root):
        relativ = pfad.relative_to(root).as_posix()
        lauf = _run_name(pfad)
        out.append({
            "id": f"D-{relativ.replace('/', '-')}",
            "datum": _datum(pfad, heute),
            "art": "Distill-Report",
            "lauf": lauf,
            "quelle": relativ,
        })
    return out


def eintraege(text: str) -> set[str]:
    ids: set[str] = set()
    for zeile in text.splitlines():
        if ID_MUSTER.match(zeile):
            ids.add(zeile.split("|")[1].strip())
    return ids


def zeile(eintrag: dict[str, str]) -> str:
    return (
        f"| {eintrag['id']} | {eintrag['datum']} | {eintrag['art']} | "
        f"{eintrag['lauf']} | `{eintrag['quelle']}` |"
    )


def fehlende(root: Path) -> list[dict[str, str]]:
    pfad = root / VERLAUF
    try:
        text = pfad.read_text(encoding="utf-8")
    except OSError:
        return artefakte(root)
    vorhanden = eintraege(text)
    return [eintrag for eintrag in artefakte(root) if eintrag["id"] not in vorhanden]


def sammeln(root: Path) -> int:
    pfad = root / VERLAUF
    try:
        text = pfad.read_text(encoding="utf-8")
    except OSError:
        print(f"BLOCK: {VERLAUF} fehlt; Verlauf ist Pflicht")
        return 1
    if KOPF not in text:
        print(f"BLOCK: {VERLAUF} hat keine Eintraege-Tabelle")
        return 1
    offen = fehlende(root)
    if not offen:
        print("Verlauf: keine neuen fertigen Artefakte")
        return 0
    rows = "\n".join(zeile(eintrag) for eintrag in offen)
    pfad.write_text(text.rstrip("\n") + "\n" + rows + "\n", encoding="utf-8")
    print(f"Verlauf ergaenzt: {len(offen)} Eintraege")
    for eintrag in offen:
        print(f"- {eintrag['id']} ({eintrag['art']})")
    return 0


def check(root: Path, blocking: list[str]) -> None:
    """Fertige lokale Artefakte muessen im committeten Verlauf stehen."""
    pfad = root / VERLAUF
    if not pfad.is_file():
        blocking.append(f"{VERLAUF} fehlt; Verlauf ist Pflicht")
        return
    for eintrag in fehlende(root):
        blocking.append(
            f"Verlauf fehlt: {eintrag['id']} ({eintrag['art']}, {eintrag['quelle']}); "
            "python3 scripts/preflight_verlauf.py --sammeln"
        )


def self_test() -> None:
    assert eintraege("| K-1 | 2026 | x | y | z |") == {"K-1"}
    assert eintraege("| X-1 | 2026 | x | y | z |") == set()
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        (root / "docs" / "00-governance").mkdir(parents=True)
        (root / VERLAUF).write_text(f"# Verlauf\n\n{KOPF}\n{TRENNER}\n", encoding="utf-8")
        (root / KOMPRESSION).mkdir(parents=True)
        (root / KOMPRESSION / "2026-12-03-0817-thema.md").write_text("x", encoding="utf-8")
        job = root / JOBS / "R-1" / "distill"
        job.mkdir(parents=True)
        (job / "meta.json").write_text('{"role": "distill"}', encoding="utf-8")
        (job / "result.md").write_text("report", encoding="utf-8")

        bloecke: list[str] = []
        check(root, bloecke)
        assert len(bloecke) == 2, bloecke
        assert sammeln(root) == 0
        bloecke = []
        check(root, bloecke)
        assert bloecke == [], bloecke
        assert sammeln(root) == 0
        assert (root / VERLAUF).read_text(encoding="utf-8").count("| K-") == 1
    print("preflight_verlauf: Selbsttest bestanden")


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--check", action="store_true", help="Verlauf gegen lokale fertige Artefakte pruefen")
    parser.add_argument("--sammeln", action="store_true", help="fehlende Eintraege in den Verlauf schreiben")
    parser.add_argument("--self-test", action="store_true")
    args = parser.parse_args()
    root = Path(__file__).resolve().parent.parent
    if args.self_test:
        self_test()
        return 0
    if args.sammeln:
        return sammeln(root)
    blocking: list[str] = []
    check(root, blocking)
    for item in blocking:
        print(f"BLOCK: {item}")
    return 1 if blocking else 0


if __name__ == "__main__":
    sys.exit(main())
