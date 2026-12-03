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


def _lauf_und_nr(meta: Path, res: Path) -> tuple[str, str, dict, str | None]:
    """Lauf, Jobnummer und Manifest aus dem echten Ablage-Layout."""
    rel = meta.relative_to(res).parts
    archiv = rel[0] == "jobs"
    lauf = rel[1] if archiv else rel[0]
    if archiv:
        nr = rel[3] if len(rel) > 4 and rel[2] == "jobs" else (rel[2] if len(rel) > 3 else "")
    else:
        nr = rel[2] if len(rel) > 3 and rel[1] == "jobs" else ""
    run_dir = res / "jobs" if archiv else res
    manifest, fehler = _json(run_dir / lauf / "manifest.json")
    if manifest.get("run") is not None:
        lauf = str(manifest["run"])
    if not nr:
        jobs = manifest.get("jobs") or []
        nr = next(
            (str(job["nr"]) for job in jobs
             if isinstance(job, dict) and job.get("rolle") == "distill" and job.get("nr")),
            "",
        )
    if not nr:
        return lauf, "", manifest, fehler or "Job ohne Nummer im Manifest"
    return lauf, nr, manifest, fehler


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
        lauf, nr, manifest, manifest_fehler = _lauf_und_nr(meta, res)
        if manifest_fehler:
            fehler.append(
                f"{ergebnis.relative_to(root).as_posix()}: {manifest_fehler}"
            )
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
