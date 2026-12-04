#!/usr/bin/env python3
"""Erkennung lokaler fertiger Artefakte fuer den Verlauf.

Rohdaten bleiben geraeteabhaengig lokal: `.agents/kompression/` und
`.agents_factory/agent_result/`. Erkannt wird an dem, was die Runtime
schreibt: `meta.json` mit `rolle`, `exit`, `manifest.json` mit `run` und
`status`, Job-Ordner `<lauf>/jobs/<nr>` (flache Jobs direkt im Lauf, Archiv
unter `agent_result/jobs/<lauf>/jobs/<nr>/`).
"""
from __future__ import annotations

import hashlib
import json
from datetime import date
from pathlib import Path

KOMPRESSION = ".agents/kompression"
JOBS = ".agents_factory/agent_result"


def _json(pfad: Path) -> tuple[dict, str | None]:
    """Fehlende Datei ist kein Fehler, unlesbare schon."""
    if not pfad.is_file():
        return {}, None
    try:
        daten = json.loads(pfad.read_text(encoding="utf-8"))
    except (OSError, UnicodeDecodeError, json.JSONDecodeError) as exc:
        return {}, f"{pfad.name}: unlesbar ({exc.__class__.__name__})"
    if not isinstance(daten, dict):
        return {}, f"{pfad.name}: kein JSON-Objekt"
    return daten, None


def digest(text: str) -> str:
    return hashlib.sha256(text.encode("utf-8")).hexdigest()


def _datum(pfad: Path, manifest: dict, fallback: date) -> str:
    stamp = str(manifest.get("beendet") or manifest.get("gestartet") or "")
    if len(stamp) >= 10 and stamp[4] == "-":
        return stamp[:10]
    try:
        return date.fromtimestamp(pfad.stat().st_mtime).isoformat()
    except OSError:
        return fallback.isoformat()


def _laeufe(res: Path) -> tuple[list[dict], list[str], set[str]]:
    """Ein Durchlauf ueber alle Lauf-Manifeste: Lauf, Ordner, Status, Datum.

    `run` wird als Zahl verglichen, damit `7` in `007/` kein anderer Lauf ist.
    Ein Manifest im Job-Ordner ist kein Lauf; ein Manifest mit widersprechender
    Nummer ist eine benannte Blockade statt eines stillen Verwerfens.
    """
    laeufe: list[dict] = []
    fehler: list[str] = []
    verworfen: set[str] = set()
    if not res.is_dir():
        return laeufe, fehler, verworfen
    for pfad in sorted(res.rglob("manifest.json")):
        manifest, problem = _json(pfad)
        rel = pfad.relative_to(res).as_posix()
        if problem:
            fehler.append(f"{rel}: {problem}")
            continue
        lauf = manifest.get("run")
        name = pfad.parent.name
        if isinstance(lauf, bool):
            fehler.append(f"{rel}: run darf kein bool sein")
            verworfen.add(name)
            continue
        if str(lauf) == name:
            laeufe.append({"ordner": pfad.parent, "lauf": str(lauf), "manifest": manifest})
            continue
        zahl = lauf if isinstance(lauf, int) else (int(lauf) if str(lauf).isdigit() else None)
        if zahl is None:
            continue
        if name.isdigit() and int(name) == zahl:
            laeufe.append({"ordner": pfad.parent, "lauf": str(zahl), "manifest": manifest})
        elif manifest.get("nr") is not None:
            continue
        else:
            fehler.append(f"{rel}: run {lauf} passt nicht zum Ordner {name}")
            verworfen.add(name)
    return laeufe, fehler, verworfen


def _jobs(eintrag: dict) -> tuple[list[str], str | None]:
    """Jobnummern ausschliesslich aus der `jobs`-Liste des Manifests."""
    jobs = [
        str(job["nr"]) for job in (eintrag["manifest"].get("jobs") or [])
        if isinstance(job, dict) and job.get("rolle") == "distill" and job.get("nr")
    ]
    if not jobs:
        return [], "Manifest ohne jobs-Liste"
    return jobs, None


def _nr_flach(jobs: list[str]) -> tuple[str, str | None]:
    if len(jobs) == 1:
        return jobs[0], None
    return "", "flacher Lauf mit mehreren Jobs im Manifest"


def _nr_verschachtelt(ordner_name: str, jobs: list[str]) -> tuple[str, str | None]:
    if ordner_name in jobs:
        return ordner_name, None
    return "", f"Job {ordner_name} nicht im Manifest"


def _zu_meta(meta: Path, laeufe: list[dict]) -> tuple[str, str, dict, str | None]:
    """Ordnet einen Job seinem Lauf zu, ohne Pfad zu raten."""
    ordner = meta.parent
    treffer = [
        lauf for lauf in laeufe
        if ordner == lauf["ordner"] or lauf["ordner"] in ordner.parents
    ]
    if not treffer:
        return "", "", {}, "kein Manifest fuer diesen Job"
    eintrag = max(treffer, key=lambda lauf: len(lauf["ordner"].parts))
    jobs, jobfehler = _jobs(eintrag)
    if jobfehler:
        return eintrag["lauf"], "", eintrag["manifest"], jobfehler
    if meta.parent == eintrag["ordner"]:
        nr, fehler = _nr_flach(jobs)
    else:
        nr, fehler = _nr_verschachtelt(meta.parent.name, jobs)
    return eintrag["lauf"], nr, eintrag["manifest"], fehler


def _eintrag(id_: str, datum: str, art: str, lauf: str, status: str,
             quelle: str, inhalt: str) -> dict[str, str]:
    return {
        "id": id_, "datum": datum, "art": art, "lauf": lauf,
        "status": status, "quelle": quelle, "inhalt": inhalt,
        "digest": digest(inhalt),
    }


def _kompressionen(root: Path, heute: date) -> tuple[list[dict[str, str]], list[str]]:
    out: list[dict[str, str]] = []
    fehler: list[str] = []
    ordner = root / KOMPRESSION
    if not ordner.is_dir():
        return out, fehler
    for pfad in sorted(ordner.glob("*.md")):
        try:
            inhalt = pfad.read_text(encoding="utf-8")
        except (OSError, UnicodeDecodeError) as exc:
            fehler.append(f"{KOMPRESSION}/{pfad.name}: unlesbar ({exc.__class__.__name__})")
            continue
        out.append(_eintrag(
            f"K-{pfad.stem}", _datum(pfad, {}, heute), "Kompression",
            pfad.stem, "fertig", f"{KOMPRESSION}/{pfad.name}", inhalt,
        ))
    return out, fehler


def _distill(root: Path, heute: date) -> tuple[list[dict[str, str]], list[str]]:
    out: list[dict[str, str]] = []
    fehler: list[str] = []
    res = root / JOBS
    if not res.is_dir():
        return out, fehler
    laeufe, manifest_fehler, verworfen = _laeufe(res)
    fehler.extend(manifest_fehler)
    gemeldet: set[tuple[str, str]] = set()
    for meta in sorted(res.rglob("meta.json")):
        daten, meta_fehler = _json(meta)
        if meta_fehler:
            fehler.append(
                f"{meta.relative_to(root).as_posix()}: {meta_fehler}"
            )
            continue
        if daten.get("rolle") != "distill":
            continue
        ergebnis = meta.parent / "result.md"
        if not ergebnis.is_file():
            continue
        if verworfen & set(meta.parents[0].parts):
            continue
        lauf, nr, manifest, zuordnung = _zu_meta(meta, laeufe)
        if zuordnung:
            # Gleiche Ursache je Lauf einmal melden, nicht je Job.
            paar = (lauf, zuordnung)
            if paar not in gemeldet:
                gemeldet.add(paar)
                fehler.append(f"Lauf {lauf}: {zuordnung}" if lauf else zuordnung)
            continue
        if manifest.get("status") == "running":
            if ergebnis.is_file():
                fehler.append(
                    f"{ergebnis.relative_to(root).as_posix()}: Lauf laeuft noch (running)"
                )
            continue
        job = next(
            (job for job in (manifest.get("jobs") or [])
             if isinstance(job, dict) and str(job.get("nr")) == nr),
            {},
        )
        exit_code = job.get("exit", daten.get("exit"))
        quelle = ergebnis.relative_to(root).as_posix()
        if job.get("status") == "fehler":
            fehler.append(f"{quelle}: Job im Manifest fehlerhaft, nicht abgeschlossen")
            continue
        if exit_code is None:
            fehler.append(f"{quelle}: ohne exit, nicht abgeschlossen")
            continue
        try:
            inhalt = ergebnis.read_text(encoding="utf-8")
        except (OSError, UnicodeDecodeError) as exc:
            fehler.append(f"{quelle}: unlesbar ({exc.__class__.__name__})")
            continue
        out.append(_eintrag(
            f"D-{lauf}-{nr}", _datum(ergebnis, manifest, heute), "Distill-Report",
            lauf, "ok" if exit_code == 0 else f"exit={exit_code}", quelle, inhalt,
        ))
    return out, fehler


def scan(root: Path) -> tuple[list[dict[str, str]], list[str]]:
    """Fertige Artefakte und Lesefehler dieser Umgebung."""
    heute = date.today()
    kompression, fehler = _kompressionen(root, heute)
    distill, distill_fehler = _distill(root, heute)
    return kompression + distill, fehler + distill_fehler
