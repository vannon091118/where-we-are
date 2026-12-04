#!/usr/bin/env python3
"""Belegbindung: kein Verifier ohne Aufrufer, kein Beleg ohne Quelle.

Die Inventarliste steht in `config/evidence-map.json`. Jeder Verifier im Baum
muss dort mit Umgebung, Gate, Owner und Beleg stehen; jede genannte Belegdatei
muss existieren. Fuer die Pflichtzuordnungen gilt: aendert sich eine Quelle,
muss im selben Arbeitsstand mindestens einer ihrer Belege mitgeaendert sein.
Die Pruefung startet keinen Host, braucht kein X11 und kein Netz.
"""
from __future__ import annotations

import fnmatch
import json
import re
import sys
from pathlib import Path

import gitquery

MAP = "config/evidence-map.json"
UMGEBUNGEN = {"host", "ohne-host", "browser"}
GATE_RE = re.compile(r"^(preflight(\+ci)?|make:[a-z0-9-]+|extern:(host|ohne-host|browser|ci))$")


def make_ziele(root: Path) -> set[str]:
    try:
        text = (root / "Makefile").read_text(encoding="utf-8")
    except OSError:
        return set()
    return set(re.findall(r"^([a-z0-9-]+):", text, re.M))


def normalisiere(path: str) -> str:
    wert = str(path).replace("\\", "/")
    return wert[2:] if wert.startswith("./") else wert


def pflicht_treffer(quelle: str, rel: str) -> bool:
    """Ein Glob trifft den ganzen Pfad oder den Dateinamen."""
    ziel = normalisiere(rel)
    return fnmatch.fnmatch(ziel, quelle) or fnmatch.fnmatch(Path(ziel).name, quelle)


def pruefe_verifier_daten(
    vorhanden: list[str],
    eintraege: list[dict],
    existiert,
    ziele: set[str] | None = None,
) -> list[str]:
    blocking: list[str] = []
    genannt: list[str] = []
    for nummer, eintrag in enumerate(eintraege, 1):
        if not isinstance(eintrag, dict):
            blocking.append(f"Beleg-Map Verifier {nummer}: Eintrag ist kein Objekt")
            continue
        script = normalisiere(eintrag.get("script", ""))
        if not script:
            blocking.append(f"Beleg-Map Verifier {nummer}: script fehlt")
            continue
        if script in genannt:
            blocking.append(f"Beleg-Map: Verifier doppelt: {script}")
        genannt.append(script)
        if not existiert(script):
            blocking.append(f"Beleg-Map: Verifier fehlt im Baum: {script}")
        if eintrag.get("umgebung") not in UMGEBUNGEN:
            blocking.append(f"Beleg-Map: {script}: umgebung muss host, ohne-host oder browser sein")
        for feld in ("gate", "owner", "grund"):
            if not str(eintrag.get(feld, "")).strip():
                blocking.append(f"Beleg-Map: {script}: {feld} fehlt")
        gate = str(eintrag.get("gate") or "").strip()
        if gate and not GATE_RE.match(gate):
            blocking.append(f"Beleg-Map: {script}: gate ungueltig: {gate}")
        elif gate.startswith("make:") and ziele is not None and gate[5:] not in ziele:
            blocking.append(f"Beleg-Map: {script}: Make-Ziel fehlt: {gate[5:]}")
        belege = eintrag.get("belege", [])
        if not isinstance(belege, list):
            blocking.append(f"Beleg-Map: {script}: belege muss eine Liste sein")
            continue
        for beleg in belege:
            if not existiert(normalisiere(beleg)):
                blocking.append(f"Beleg-Map: {script}: Beleg fehlt: {beleg}")
    for script in vorhanden:
        if script not in genannt:
            blocking.append(f"Verifier ohne Aufrufer: {script} (config/evidence-map.json ergaenzen)")
    return blocking


def geerbte(root: Path, changes: dict[str, str]) -> tuple[set[str], str | None]:
    """Pfade, die im Merge unveraendert von der anderen Seite kommen.

    Ein Merge bringt fremde Aenderungen mit; deren Belege liegen auf der
    anderen Seite und muessen hier nicht erneut mitgeaendert werden. Die
    Ausnahme gilt nur waehrend eines laufenden Merges (`MERGE_HEAD`).
    Scheitert der Elternvergleich, bleibt die Belegpflicht fuer alle Pfade.
    """
    umgebung = gitquery.sauber()
    if not gitquery.gitquery_ref(root, "MERGE_HEAD", env=umgebung):
        return set(), None
    eigene = gitquery.pfade_gegen(root, "MERGE_HEAD", None, env=umgebung)
    if eigene is None:
        return set(), "Merge: Elternvergleich fehlgeschlagen; Belegpflicht bleibt fuer alle Pfade"
    eigene = {normalisiere(rel) for rel in eigene}
    return {rel for rel in changes if normalisiere(rel) not in eigene}, None


def pruefe_pflicht_daten(
    eintraege: list[dict],
    changes: dict[str, str],
    existiert,
    verifier: set[str],
    geerbt: set[str] | None = None,
) -> list[str]:
    blocking: list[str] = []
    for nummer, eintrag in enumerate(eintraege, 1):
        if not isinstance(eintrag, dict):
            blocking.append(f"Beleg-Map Pflicht {nummer}: Eintrag ist kein Objekt")
            continue
        quelle = str(eintrag.get("quelle", "")).strip()
        belege = eintrag.get("belege", [])
        script = normalisiere(eintrag.get("verifier", ""))
        if not quelle or not script or not isinstance(belege, list) or not belege:
            blocking.append(f"Beleg-Map Pflicht {nummer}: quelle, verifier und belege sind Pflicht")
            continue
        if script not in verifier:
            blocking.append(f"Beleg-Map Pflicht {nummer}: Verifier nicht im Inventar: {script}")
        for beleg in belege:
            if not existiert(normalisiere(beleg)):
                blocking.append(f"Beleg-Map Pflicht {nummer}: Beleg fehlt: {beleg}")
        treffer = sorted(rel for rel in changes if rel not in (geerbt or set()) and pflicht_treffer(quelle, rel))
        if not treffer:
            continue
        geaendert = {normalisiere(rel) for rel in changes}
        if not any(normalisiere(beleg) in geaendert for beleg in belege):
            blocking.append(
                f"Beleg fehlt zu {treffer[0]}: {', '.join(belege)} "
                f"(Quelle {quelle}, Verifier {script})"
            )
    return blocking


def lade_map(root: Path, blocking: list[str]) -> dict | None:
    pfad = root / MAP
    try:
        payload = json.loads(pfad.read_text(encoding="utf-8"))
    except (OSError, UnicodeDecodeError, json.JSONDecodeError) as exc:
        blocking.append(f"Beleg-Map fehlt oder ist unlesbar: {MAP} ({exc})")
        return None
    if not isinstance(payload, dict):
        blocking.append(f"Beleg-Map ist kein Objekt: {MAP}")
        return None
    if payload.get("schemaVersion") != 1:
        blocking.append(f"Beleg-Map: schemaVersion muss 1 sein: {MAP}")
        return None
    return payload


def run(
    root: Path,
    blocking: list[str],
    changes: dict[str, str],
    notes: list[str] | None = None,
) -> None:
    """Prueft Inventar und Pflichtbelege. `changes` kommt aus preflight_git."""
    payload = lade_map(root, blocking)
    if payload is None:
        return
    existiert = lambda rel: (root / rel).is_file()
    vorhanden = sorted(
        pfad.relative_to(root).as_posix() for pfad in (root / "scripts").glob("verify_*.py")
    )
    eintraege = payload.get("verifiers")
    if not isinstance(eintraege, list) or not eintraege:
        blocking.append("Beleg-Map: verifiers muss eine nichtleere Liste sein")
        eintraege = []
    blocking.extend(pruefe_verifier_daten(vorhanden, eintraege, existiert, make_ziele(root)))
    if notes is not None:
        aussen = [
            eintrag for eintrag in eintraege
            if isinstance(eintrag, dict) and str(eintrag.get("gate", "")).startswith("extern:")
        ]
        if aussen:
            notes.append(
                f"Belege: {len(aussen)} von {len(eintraege)} Verifiern ausserhalb des Gates "
                "(extern:host, extern:ohne-host, extern:browser, extern:ci)"
            )
    pflicht = payload.get("pflicht", [])
    if not isinstance(pflicht, list):
        blocking.append("Beleg-Map: pflicht muss eine Liste sein")
        return
    verifier = {normalisiere(eintrag.get("script", "")) for eintrag in eintraege if isinstance(eintrag, dict)}
    ausnahme, fehler = geerbte(root, changes)
    if fehler:
        blocking.append(fehler)
    blocking.extend(pruefe_pflicht_daten(pflicht, changes, existiert, verifier, ausnahme))


def self_test() -> None:
    vorhanden = ["scripts/verify_a.py", "scripts/verify_b.py"]
    existiert = lambda rel: rel in {
        "scripts/verify_a.py",
        "scripts/verify_b.py",
        "docs/beleg.json",
    }
    eintraege = [
        {
            "script": "scripts/verify_a.py",
            "belege": ["docs/beleg.json"],
            "umgebung": "ohne-host",
            "gate": "make:a",
            "owner": "Kernel",
            "grund": "Test",
        },
        {
            "script": "scripts/verify_b.py",
            "belege": [],
            "umgebung": "host",
            "gate": "extern:host",
            "owner": "Presentation",
            "grund": "Test",
        },
    ]
    assert pruefe_verifier_daten(vorhanden, eintraege, existiert) == []
    fehlend = pruefe_verifier_daten(vorhanden, eintraege[:1], existiert)
    assert any("Verifier ohne Aufrufer: scripts/verify_b.py" in item for item in fehlend)
    doppelt = pruefe_verifier_daten(vorhanden, eintraege + [eintraege[0]], existiert)
    assert any("doppelt" in item for item in doppelt)
    kaputt = [dict(eintraege[0], belege=["docs/weg.json"])]
    assert any("Beleg fehlt" in item for item in pruefe_verifier_daten(vorhanden[:1], kaputt, existiert))
    assert pflicht_treffer("content/strings.json", "content/strings.json")
    assert not pflicht_treffer("content/strings.json", "content/kernel.json")
    assert pflicht_treffer("host/m1_commands.txt", "./host/m1_commands.txt")
    pflicht = [
        {
            "quelle": "content/strings.json",
            "belege": ["docs/beleg.json"],
            "verifier": "scripts/verify_a.py",
            "grund": "Test",
        }
    ]
    verifier = {"scripts/verify_a.py"}
    assert pruefe_pflicht_daten(pflicht, {"content/kernel.json": "M"}, existiert, verifier) == []
    ohne = pruefe_pflicht_daten(pflicht, {"content/strings.json": "M"}, existiert, verifier)
    assert any("Beleg fehlt zu content/strings.json" in item for item in ohne)
    mit = pruefe_pflicht_daten(
        pflicht,
        {"content/strings.json": "M", "docs/beleg.json": "M"},
        existiert,
        verifier,
    )
    assert mit == []
    fremd = pruefe_pflicht_daten(pflicht, {}, existiert, set())
    assert any("Verifier nicht im Inventar" in item for item in fremd)
    _merge_probe()
    print("preflight_evidence: Selbsttest bestanden")


def _merge_probe() -> None:
    """Ein echter Merge: nur die eigene Seite zaehlt fuer die Belegpflicht."""
    import os
    import subprocess
    import tempfile

    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        umgebung = {k: v for k, v in os.environ.items() if not k.startswith("GIT_")}
        umgebung.update({"HOME": tmp, "GIT_CONFIG_GLOBAL": os.devnull, "GIT_CONFIG_SYSTEM": os.devnull})

        def g(*args: str) -> int:
            return subprocess.run(
                ["git", *args], cwd=root, capture_output=True, text=True, env=umgebung
            ).returncode

        assert g("init", "-q", "-b", "main") == 0
        assert g("config", "user.name", "Probe") == 0
        assert g("config", "user.email", "probe@example.org") == 0
        (root / "a.txt").write_text("a\n", encoding="utf-8")
        (root / "b.txt").write_text("b\n", encoding="utf-8")
        (root / "c.txt").write_text("c\n", encoding="utf-8")
        assert g("add", "-A") == 0 and g("commit", "-qm", "Basis") == 0
        assert g("checkout", "-q", "-b", "zweit") == 0
        (root / "b.txt").write_text("zweit\n", encoding="utf-8")
        (root / "c.txt").write_text("nur zweit\n", encoding="utf-8")
        assert g("add", "-A") == 0 and g("commit", "-qm", "Zweit") == 0
        assert g("checkout", "-q", "main") == 0
        (root / "a.txt").write_text("eigen\n", encoding="utf-8")
        (root / "b.txt").write_text("eigen\n", encoding="utf-8")
        assert g("add", "-A") == 0 and g("commit", "-qm", "Eigen") == 0
        g("merge", "zweit")
        assert (root / ".git" / "MERGE_HEAD").is_file(), "Merge-Konflikt fehlt"
        ausnahme, fehler = geerbte(root, {"a.txt": "M", "b.txt": "UU", "c.txt": "M"})
        assert fehler is None, fehler
        assert ausnahme == {"c.txt"}, ausnahme
        original = gitquery.pfade_gegen
        gitquery.pfade_gegen = lambda *args, **kwargs: None
        try:
            ausnahme, fehler = geerbte(root, {"a.txt": "M"})
            assert ausnahme == set() and fehler, (ausnahme, fehler)
        finally:
            gitquery.pfade_gegen = original
        g("merge", "--abort")
        assert geerbte(root, {"a.txt": "M"}) == (set(), None)


if __name__ == "__main__":
    if "--self-test" in sys.argv:
        self_test()
        raise SystemExit(0)
    print("Aufruf: python scripts/preflight_evidence.py --self-test")
    raise SystemExit(2)
