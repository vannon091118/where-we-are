#!/usr/bin/env python3
"""Verlauf: Kompressionen und Distill-Reports als committete Dokumente.

Rohdaten bleiben geraeteabhaengig lokal: `.agents/kompression/` und
`.agents_factory/agent_result/` sind gitignored und gehoeren je Umgebung dem
Rechner, auf dem sie entstanden sind. Geteilt wird der Inhalt: je Artefakt
liegt unter `docs/00-governance/verlauf/` ein Dokument mit Kopf, Inhalt und
Digest, verlinkt aus `docs/00-governance/agent-verlauf.md`.

`--sammeln` legt fehlende Dokumente und Tabellenzeilen an. `--check` blockt,
wenn eine lokale fertige Datei kein Dokument hat, das Dokument fehlt oder der
Digest nicht mehr zum lokalen Inhalt passt. Die Pruefung ist fail-closed fuer
fertige Dateien und still, solange eine Umgebung keine lokalen Artefakte hat.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import sys
import tempfile
from collections import Counter
from datetime import date
from pathlib import Path

VERLAUF = "docs/00-governance/agent-verlauf.md"
DOKUMENTE = "verlauf"
KOMPRESSION = ".agents/kompression"
JOBS = ".agents_factory/agent_result"
SPALTEN = 6
KOPF = "| ID | Datum | Art | Lauf | Status | Dokument |"
TRENNER = "|---|---|---|---|---|---|"
FENCE = "~~~~"


def _json(pfad: Path) -> dict:
    try:
        daten = json.loads(pfad.read_text(encoding="utf-8"))
    except (OSError, UnicodeDecodeError, json.JSONDecodeError):
        return {}
    return daten if isinstance(daten, dict) else {}


def _digest(text: str) -> str:
    return hashlib.sha256(text.encode("utf-8")).hexdigest()


def _datum(pfad: Path, manifest: dict, fallback: date) -> str:
    stamp = str(manifest.get("beendet") or manifest.get("gestartet") or "")
    if len(stamp) >= 10 and stamp[4] == "-":
        return stamp[:10]
    try:
        return date.fromtimestamp(pfad.stat().st_mtime).isoformat()
    except OSError:
        return fallback.isoformat()


def _lauf_und_nr(meta: Path, res: Path) -> tuple[str, str, dict]:
    """Lauf, Jobnummer und Manifest aus dem echten Ablage-Layout."""
    rel = meta.relative_to(res).parts
    archiv = rel[0] == "jobs"
    lauf = rel[1] if archiv else rel[0]
    nr = rel[2] if archiv and len(rel) > 3 else (
        rel[2] if not archiv and len(rel) > 3 and rel[1] == "jobs" else ""
    )
    run_dir = res / "jobs" if archiv else res
    manifest = _json(run_dir / lauf / "manifest.json")
    if manifest.get("run") is not None:
        lauf = str(manifest["run"])
    if not nr:
        jobs = manifest.get("jobs") or []
        nr = next(
            (str(job["nr"]) for job in jobs
             if isinstance(job, dict) and job.get("rolle") == "distill" and job.get("nr")),
            "flach",
        )
    return lauf, nr, manifest


def _scan(root: Path) -> list[dict[str, str]]:
    """Alle fertigen Artefakte dieser Umgebung; leer heisst nichts zu pruefen."""
    heute = date.today()
    out: list[dict[str, str]] = []
    kompression = root / KOMPRESSION
    if kompression.is_dir():
        for pfad in sorted(kompression.glob("*.md")):
            inhalt = pfad.read_text(encoding="utf-8")
            out.append({
                "id": f"K-{pfad.stem}", "datum": _datum(pfad, {}, heute),
                "art": "Kompression", "lauf": pfad.stem, "status": "fertig",
                "quelle": f"{KOMPRESSION}/{pfad.name}", "inhalt": inhalt,
                "digest": _digest(inhalt),
            })
    res = root / JOBS
    if res.is_dir():
        for meta in sorted(res.rglob("meta.json")):
            daten = _json(meta)
            if daten.get("rolle") != "distill":
                continue
            ergebnis = meta.parent / "result.md"
            if not ergebnis.is_file():
                continue
            inhalt = ergebnis.read_text(encoding="utf-8")
            lauf, nr, manifest = _lauf_und_nr(meta, res)
            exit_code = daten.get("exit")
            out.append({
                "id": f"D-{lauf}-{nr}", "datum": _datum(ergebnis, manifest, heute),
                "art": "Distill-Report", "lauf": lauf,
                "status": "ok" if exit_code == 0 else f"exit={exit_code}",
                "quelle": ergebnis.relative_to(root).as_posix(), "inhalt": inhalt,
                "digest": _digest(inhalt),
            })
    return out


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
    vorhanden = set(ids)
    offen = [eintrag for eintrag in _scan(root) if eintrag["id"] not in vorhanden]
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
    vorhanden = set(ids)
    for eintrag in _scan(root):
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
        archiv = root / JOBS / "jobs" / "6" / "003"
        archiv.mkdir(parents=True)
        (archiv / "meta.json").write_text(
            '{"rolle": "distill", "id": 6, "exit": 0}', encoding="utf-8"
        )
        (archiv / "result.md").write_text("report 6", encoding="utf-8")

        gefunden = {eintrag["id"]: eintrag for eintrag in _scan(root)}
        assert set(gefunden) == {"K-2026-12-03-0817-thema", "D-7-003", "D-9-001", "D-6-003"}, gefunden
        assert gefunden["D-7-003"]["datum"] == "2026-12-03"
        assert gefunden["D-7-003"]["status"] == "ok"
        assert gefunden["D-9-001"]["status"] == "exit=96"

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
    print("preflight_verlauf: Selbsttest bestanden")


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--check", action="store_true", help="Verlauf gegen lokale fertige Artefakte pruefen")
    parser.add_argument("--sammeln", action="store_true", help="fehlende Dokumente und Zeilen schreiben")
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
