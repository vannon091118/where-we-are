#!/usr/bin/env python3
"""Verlauf: fertige Kompressionen und Distill-Reports als committetes Dokument.

Rohdaten bleiben geraeteabhaengig lokal: `.agents/kompression/` und
`.agents_factory/agent_result/` sind gitignored und gehoeren je Umgebung dem
Rechner, auf dem sie entstanden sind. Nur der Verlauf als Ganzes ist Dokument
und wird mit dem Repo geteilt: `docs/00-governance/agent-verlauf.md` nennt je
abgeschlossenem Artefakt eine Zeile. `--sammeln` haengt fehlende Zeilen an,
`--check` blockt, solange eine lokale fertige Datei im Verlauf fehlt.

Erkannt wird an dem, was die Runtime schreibt: `meta.json` mit `rolle`,
`id` und `exit`, Job-Ordner `<lauf>/jobs/<nr>` (flache Jobs direkt im Lauf),
Archiv unter `agent_result/jobs/<lauf>/`. Die Pruefung ist fail-closed fuer
fertige Dateien und still, solange eine Umgebung keine lokalen Artefakte hat.
Sie behauptet nie, ein fremder Rechner sei geprueft.
"""
from __future__ import annotations

import argparse
import json
import re
import sys
import tempfile
from datetime import date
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


def _lauf_und_nr(meta: Path, res: Path) -> tuple[str, str]:
    """Lauf und Jobnummer aus Manifest, sonst aus dem Pfad; flach ohne nr."""
    rel = meta.relative_to(res).parts
    archiv = rel[0] == "jobs"
    lauf = rel[1] if archiv else rel[0]
    if archiv:
        nr = rel[2] if len(rel) > 3 else ""
    else:
        nr = rel[2] if len(rel) > 3 and rel[1] == "jobs" else ""
    run_dir = res / "jobs" if archiv else res
    manifest = _meta(run_dir / lauf / "manifest.json")
    if manifest.get("run") is not None:
        lauf = str(manifest["run"])
    if not nr:
        jobs = manifest.get("jobs") or []
        nr = next(
            (str(job.get("nr")) for job in jobs
             if isinstance(job, dict) and job.get("rolle") == "distill" and job.get("nr")),
            "flach",
        )
    return lauf, nr


def _meta(pfad: Path) -> dict:
    try:
        daten = json.loads(pfad.read_text(encoding="utf-8"))
    except (OSError, UnicodeDecodeError, json.JSONDecodeError):
        return {}
    return daten if isinstance(daten, dict) else {}


def _distill_jobs(root: Path) -> list[dict[str, str]]:
    res = root / JOBS
    if not res.is_dir():
        return []
    out: list[dict[str, str]] = []
    for meta_pfad in sorted(res.rglob("meta.json")):
        daten = _meta(meta_pfad)
        rolle = daten.get("rolle") or daten.get("role")
        if rolle != "distill":
            continue
        ergebnis = meta_pfad.parent / "result.md"
        if not ergebnis.is_file():
            continue
        lauf, nummer = _lauf_und_nr(meta_pfad, res)
        out.append({
            "id": f"D-{lauf}-{nummer}",
            "datum": _datum(ergebnis, date.today()),
            "art": "Distill-Report",
            "lauf": lauf,
            "quelle": ergebnis.relative_to(root).as_posix(),
        })
    return out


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
    return out + _distill_jobs(root)


def eintraege(text: str) -> list[str]:
    ids: list[str] = []
    for zeile in text.splitlines():
        if ID_MUSTER.match(zeile):
            ids.append(zeile.split("|")[1].strip())
    return ids


def zeile(eintrag: dict[str, str]) -> str:
    return (
        f"| {eintrag['id']} | {eintrag['datum']} | {eintrag['art']} | "
        f"{eintrag['lauf']} | `{eintrag['quelle']}` |"
    )


def _lese(root: Path) -> str | None:
    try:
        return (root / VERLAUF).read_text(encoding="utf-8")
    except OSError:
        return None


def fehlende(root: Path) -> list[dict[str, str]]:
    text = _lese(root)
    if text is None:
        return artefakte(root)
    vorhanden = set(eintraege(text))
    return [eintrag for eintrag in artefakte(root) if eintrag["id"] not in vorhanden]


def sammeln(root: Path) -> int:
    text = _lese(root)
    if text is None:
        print(f"BLOCK: {VERLAUF} fehlt; Verlauf ist Pflicht")
        return 1
    if KOPF not in text or TRENNER not in text:
        print(f"BLOCK: {VERLAUF} hat keine Eintraege-Tabelle")
        return 1
    offen = fehlende(root)
    if not offen:
        print("Verlauf: keine neuen fertigen Artefakte")
        return 0
    rows = "\n".join(zeile(eintrag) for eintrag in offen)
    (root / VERLAUF).write_text(text.rstrip("\n") + "\n" + rows + "\n", encoding="utf-8")
    print(f"Verlauf ergaenzt: {len(offen)} Eintraege")
    for eintrag in offen:
        print(f"- {eintrag['id']} ({eintrag['art']})")
    return 0


def check(root: Path, blocking: list[str]) -> None:
    """Fertige lokale Artefakte muessen im committeten Verlauf stehen."""
    text = _lese(root)
    if text is None:
        blocking.append(f"{VERLAUF} fehlt; Verlauf ist Pflicht")
        return
    if KOPF not in text or TRENNER not in text:
        blocking.append(f"{VERLAUF} hat keine Eintraege-Tabelle")
        return
    ids = eintraege(text)
    doppelt = sorted({item for item in ids if ids.count(item) > 1})
    if doppelt:
        blocking.append(f"Verlauf doppelt: {', '.join(doppelt)}")
    for eintrag in fehlende(root):
        blocking.append(
            f"Verlauf fehlt: {eintrag['id']} ({eintrag['art']}, {eintrag['quelle']}); "
            "python3 scripts/preflight_verlauf.py --sammeln"
        )


def self_test() -> None:
    assert eintraege("| K-1 | 2026 | x | y | z |") == ["K-1"]
    assert eintraege("| X-1 | 2026 | x | y | z |") == []
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        (root / "docs" / "00-governance").mkdir(parents=True)
        (root / VERLAUF).write_text(f"# Verlauf\n\n{KOPF}\n{TRENNER}\n", encoding="utf-8")
        (root / KOMPRESSION).mkdir(parents=True)
        (root / KOMPRESSION / "2026-12-03-0817-thema.md").write_text("x", encoding="utf-8")
        # Layout der Runtime: <lauf>/jobs/<nr>/meta.json mit rolle/id/exit.
        job = root / JOBS / "7" / "jobs" / "003"
        job.mkdir(parents=True)
        (job / "meta.json").write_text(
            '{"rolle": "distill", "id": 7, "exit": 0}', encoding="utf-8"
        )
        (job / "result.md").write_text("report", encoding="utf-8")
        # Archiv-Layout: agent_result/jobs/<lauf>/<nr>/.
        archiv = root / JOBS / "jobs" / "6" / "003"
        archiv.mkdir(parents=True)
        (archiv / "meta.json").write_text(
            '{"rolle": "distill", "id": 6, "exit": 0}', encoding="utf-8"
        )
        (archiv / "result.md").write_text("report", encoding="utf-8")
        # Flacher Lauf: Job direkt im Lauf, Nummer steht im Manifest.
        flach = root / JOBS / "9"
        flach.mkdir(parents=True)
        (flach / "manifest.json").write_text(
            '{"run": 9, "jobs": [{"nr": "001", "rolle": "distill"}]}', encoding="utf-8"
        )
        (flach / "meta.json").write_text(
            '{"rolle": "distill", "id": 9, "exit": 0}', encoding="utf-8"
        )
        (flach / "result.md").write_text("report", encoding="utf-8")

        gefunden = {eintrag["id"]: eintrag for eintrag in artefakte(root)}
        assert set(gefunden) == {
            "K-2026-12-03-0817-thema", "D-7-003", "D-6-003", "D-9-001"
        }, gefunden
        assert gefunden["D-7-003"]["lauf"] == "7"
        assert gefunden["D-9-001"]["lauf"] == "9"

        bloecke: list[str] = []
        check(root, bloecke)
        assert len(bloecke) == 4, bloecke
        assert sammeln(root) == 0
        bloecke = []
        check(root, bloecke)
        assert bloecke == [], bloecke
        assert sammeln(root) == 0
        zeile_doppelt = "| K-1 | x | x | x | x |\n"
        text = (root / VERLAUF).read_text(encoding="utf-8")
        (root / VERLAUF).write_text(text + zeile_doppelt + zeile_doppelt, encoding="utf-8")
        bloecke = []
        check(root, bloecke)
        assert any("doppelt" in item for item in bloecke), bloecke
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
