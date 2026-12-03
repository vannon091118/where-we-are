#!/usr/bin/env python3
"""Commit-Kette: jeder Commit seit dem ersten Stand-Beleg braucht einen Beleg.

Die Stufe laeuft auf sauberem Baum. Sie prueft alle Commits seit der Basis
mit `--no-merges`, Seitenzweige eingeschlossen, und zieht nur ab, was vor der
Gabelung von HEAD und main lag. Ein Commit nur mit der Belegdatei entgeht der
Hash-Pruefung, nicht der Feldpruefung.
"""
from __future__ import annotations

import json
import sys
from datetime import date
from pathlib import Path

import gitquery
from preflight_run_evidence import (
    ARCHIV,
    EVIDENZ,
    _inhalt,
    _manifest,
    archiv_ids,
    pruefe,
    stand,
)


def _erster_beleg_commit(root: Path) -> str | None:
    """Erster Commit der ersten Elternkette, dessen Beleg ein `stand`-Feld traegt."""
    revs = (gitquery.text(root, "rev-list", "--first-parent", "--reverse", "HEAD") or "").split()
    for sha in revs:
        blob = gitquery.bytes_out(root, "show", f"{sha}:{EVIDENZ}")
        if not blob:
            continue
        try:
            arbeit = json.loads(blob.decode("utf-8")).get("arbeit") or {}
        except (UnicodeDecodeError, json.JSONDecodeError, AttributeError):
            continue
        if isinstance(arbeit, dict) and "stand" in arbeit:
            return sha
    return None


def _main_ref(root: Path) -> str | None:
    for ref in ("origin/main", "main"):
        if gitquery.text(root, "rev-parse", "--verify", "-q", ref):
            return ref
    return None


def _kette(root: Path, basis: str) -> list[str]:
    """Commits seit der Basis, ohne was vor der Gabelung zu main gehoerte."""
    revs = (gitquery.text(root, "rev-list", "--no-merges", f"{basis}..HEAD") or "").split()
    main = _main_ref(root)
    gabel = (gitquery.text(root, "merge-base", "HEAD", main) or "").strip() if main else ""
    if gabel:
        revs = [
            sha for sha in revs
            if gitquery.lauf(root, "merge-base", "--is-ancestor", sha, gabel)[0] != 0
        ]
    else:
        erste = set((gitquery.text(root, "rev-list", "--first-parent", f"{basis}..HEAD") or "").split())
        revs = [sha for sha in revs if sha in erste]
    return list(reversed(revs)) + [basis]


def _andere(root: Path, sha: str) -> list[str] | None:
    """Dateien eines Commits ohne Beleg: gegen den ersten Elternteil.

    `git show` liefert bei Merge-Commits nur den kombinierten Diff, also die
    Dateien, die von beiden Seiten abweichen. Der Beleg eines Merges deckt aber
    den ganzen zusammengefuehrten Stand; deshalb der Vergleich mit dem ersten
    Elternteil.
    """
    eltern = (gitquery.text(root, "rev-list", "--parents", "-n", "1", sha) or "").split()[1:]
    if eltern:
        treffer = gitquery.pfade_gegen(root, eltern[0], sha)
        return sorted(treffer) if treffer is not None else None
    roh = gitquery.bytes_out(root, "show", "--name-only", "-z", "--format=", sha)
    if roh is None:
        return None
    return [teil.decode("utf-8", "replace") for teil in roh.split(b"\0") if teil]


def commit_kette(root: Path) -> list[str]:
    """Prueft jeden Commit gegen seinen eigenen Diff und den eigenen Beleg."""
    basis = _erster_beleg_commit(root)
    if basis is None:
        return []
    status, checkpoint = _manifest(root, archiv_ids(root))
    blocks: list[str] = []
    for sha in _kette(root, basis):
        eigene = _andere(root, sha)
        kurz = sha[:8]
        if eigene is None:
            blocks.append(
                f"Commit {kurz}: Elternvergleich fehlgeschlagen; Stand nicht pruefbar"
            )
            continue
        andere = [rel for rel in eigene if rel != EVIDENZ]
        datei = gitquery.bytes_out(root, "show", f"{sha}:{EVIDENZ}")
        try:
            daten = json.loads(datei.decode("utf-8")) if datei else None
        except (UnicodeDecodeError, json.JSONDecodeError):
            daten = None
        if daten is None:
            if andere:
                blocks.append(f"Commit {kurz} ohne {EVIDENZ}")
            continue
        # Ohne erreichbaren Elternteil (Shallow-Klon, Wurzel) meldet git den
        # ganzen Baum als Diff; dann ist kein Stand pruefbar.
        elternlos = gitquery.text(root, "rev-parse", "--verify", "-q", f"{sha}^") is None
        soll = None
        if andere and not elternlos:
            soll = stand(
                sorted(
                    (rel, _inhalt(gitquery.bytes_out(root, "show", f"{sha}:{rel}")))
                    for rel in andere
                )
            )
        datum = (gitquery.text(root, "log", "-1", "--format=%cs", sha) or "").strip()
        blocks.extend(
            f"Commit {kurz}: {item}"
            for item in pruefe(daten, [], soll, datum, archiv_ids(root), status, checkpoint)
        )
    return blocks


def _repo_probe() -> None:
    """Zwei Commits plus Shallow-Klon: linear blockt, Shallow nicht."""
    import os
    import tempfile

    from preflight_run_evidence import run

    # GIT_* aus der Hook-Umgebung wuerde den Test in den Hauptbaum schreiben.
    sauber = {k: v for k, v in os.environ.items() if not k.startswith("GIT_")}

    def g(cwd: Path, *args: str) -> tuple[int, str]:
        return gitquery.lauf(cwd, *args, env=sauber)

    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp) / "repo"
        root.mkdir()
        g(root, "init", "-q", "-b", "main")
        (root / "config").mkdir()
        daten = {
            "arbeit": {
                "art": "ersatz",
                "datum": date.today().isoformat(),
                "stand": "x",
                "grund": "Probe",
                "beleg": "Probe",
                "agenten": ["Probe"],
            }
        }
        (root / EVIDENZ).write_text(json.dumps(daten), encoding="utf-8")

        def commit(nachricht: str) -> None:
            g(root, "add", "-A")
            g(
                root, "-c", "user.name=Probe", "-c", "user.email=probe@example.org",
                "commit", "-q", "-m", nachricht,
            )

        commit("nur Beleg")
        g(root, "checkout", "-q", "-b", "work")
        (root / "README.md").write_text("ohne Beleg\n", encoding="utf-8")
        commit("Code ohne Beleg")
        flach = Path(tmp) / "flach"
        g(
            Path(tmp), "clone", "-q", "--depth", "1", "--branch", "work",
            f"file://{root}", str(flach),
        )
        blocks: list[str] = []
        flach_blocks: list[str] = []
        gerettet = {k: os.environ.pop(k) for k in [k for k in os.environ if k.startswith("GIT_")]}
        try:
            run(root, blocks, {})
            run(flach, flach_blocks, {})
        finally:
            os.environ.update(gerettet)
        assert any("stand passt nicht" in item for item in blocks), blocks
        assert flach_blocks == [], flach_blocks
        original = gitquery.pfade_gegen
        gitquery.pfade_gegen = lambda *args, **kwargs: None
        try:
            assert _andere(root, "HEAD") is None
        finally:
            gitquery.pfade_gegen = original


def self_test() -> None:
    _repo_probe()
    print("preflight_commit_chain: Selbsttest bestanden")


if __name__ == "__main__":
    if "--self-test" in sys.argv:
        self_test()
        raise SystemExit(0)
    print("Aufruf: python scripts/preflight_commit_chain.py --self-test")
    raise SystemExit(2)
