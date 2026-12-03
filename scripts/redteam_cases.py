#!/usr/bin/env python3
"""Fallkatalog der Gegenproben.

Ausfuehrung, Sandkasten und Bewertung bleiben in `redteam.py`; hier stehen nur
die Faelle und ihre Fixtures, damit die Fallzahl wachsen darf, ohne die
Hotzone der Laufdatei zu sprengen.
"""
from __future__ import annotations

import hashlib
import json
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent


def read(path: Path) -> str:
    return path.read_text(encoding="utf-8")


def flip(value: str) -> str:
    first = value[0]
    return ("1" if first != "1" else "2") + value[1:]


def pixel_sha() -> tuple[str, str]:
    sys.path.insert(0, str(ROOT / "scripts"))
    import verify_m4

    name, entry = sorted(verify_m4.PIXEL_SHA.items())[0]
    return name, entry[1]


def start_hash() -> str:
    match = re.search(r'^START_HASH = "([0-9a-f]{64})"$', read(ROOT / "scripts" / "verify_sequence.py"), re.MULTILINE)
    if not match:
        raise SystemExit("BLOCK: START_HASH fehlt")
    return match.group(1)


def sha256_von(pfad: Path) -> str:
    return hashlib.sha256(pfad.read_bytes()).hexdigest()


def _kopf() -> str:
    return subprocess.run(["git", "rev-parse", "HEAD"], cwd=ROOT, capture_output=True, text=True).stdout.strip()


def _wpatch(kennung: str, ops: list[dict]) -> str:
    """Patch-Fixture mit echter Basisrevision, nur fuer den Sandkasten."""
    return json.dumps({
        "format": "where-we-are.patch", "schema_version": 1, "id": kennung,
        "task": "Red-Team-Probe im Sandkasten",
        "base_revision": _kopf(),
        "created": {"at": "2026-12-03T17:30:00Z", "by": "VANNON091118", "tool": "redteam"},
        "contracts": [], "checks": [], "operations": ops,
    }, ensure_ascii=False, indent=2)


def _neu(pfad: str) -> dict:
    return {"op": "CREATE", "path": pfad, "base_sha256": hashlib.sha256(b"").hexdigest(),
            "diff": f"--- /dev/null\n+++ b/{pfad}\n@@ -0,0 +1 @@\n+probe\n"}


def _zusatzfaelle() -> list[dict]:
    """Vier Gegenproben mit Fixtures; die Marker stammen aus echten Laeufen."""
    gut = _wpatch("redteam-gut", [_neu("fixtures/gut.txt")])
    kaputt = _wpatch("redteam-kaputt", [
        _neu("fixtures/probe.txt"),
        {"op": "MODIFY", "path": "README.md", "base_sha256": sha256_von(ROOT / "README.md"),
         "diff": "--- a/README.md\n+++ b/README.md\n@@ -1 +1 @@\n-# gibt es nicht\n+# ersetzt\n"},
    ])
    leer = hashlib.sha256(b"").hexdigest()
    faelle = [
        {"check": "patch", "name": "Hash-Kollision", "marker": "base_mismatch",
         "cmd": ["scripts/patcher/patch_cli.py", "apply", "--root", ".", "--patch",
                 "fixtures/kollision.wpatch.json", "--dry-run"],
         "path": "fixtures/kollision.wpatch.json",
         "old": f'"base_sha256": "{leer}"', "new": f'"base_sha256": "{flip(leer)}"',
         "fixture": {"fixtures/kollision.wpatch.json": _wpatch("redteam-kollision", [_neu("fixtures/kollision.txt")])}},
        {"check": "patch", "name": "Rollback nach Fehler in Operation 2", "marker": "diff_mismatch",
         "cmd": ["scripts/patcher/patch_cli.py", "apply", "--root", ".", "--patch",
                 "fixtures/gut.wpatch.json", "--dry-run"],
         "cmd_fehler": ["scripts/patcher/patch_cli.py", "apply", "--root", ".", "--patch",
                        "fixtures/kaputt.wpatch.json"],
         "kein_inject": True, "sha_stabil": ["README.md"], "nicht_da": ["fixtures/probe.txt"],
         "fixture": {"fixtures/gut.wpatch.json": gut, "fixtures/kaputt.wpatch.json": kaputt}},
    ]
    spiegel = ROOT / "docs" / "08-validation" / "patch-mirror.json"
    payload = json.loads(spiegel.read_text(encoding="utf-8")) if spiegel.is_file() else {}
    felder = ("coreHash", "startHash", "drawHash", "contentDigest", "viewsHash", "save", "snapshot", "views")
    adapter = {k: payload[k] for k in felder if k in payload}
    if adapter.get("views"):
        faelle.append({"check": "mirror", "name": "Adapter-Views abweichend", "marker": "views weichen ab",
                       "cmd": ["scripts/patcher/patch_mirror.py", "--check", "--adapter", "fixtures/adapter-views.json"],
                       "path": "fixtures/adapter-views.json",
                       "old": f'"col": {adapter["views"][0]["col"]}',
                       "new": f'"col": {adapter["views"][0]["col"] + 1}',
                       "fixture": {"fixtures/adapter-views.json": json.dumps(adapter, ensure_ascii=False, indent=2)}})
    if "tick" in (adapter.get("snapshot") or {}):
        faelle.append({"check": "mirror", "name": "Adapter-Snapshot abweichend", "marker": "snapshot.tick weicht ab",
                       "cmd": ["scripts/patcher/patch_mirror.py", "--check", "--adapter", "fixtures/adapter-snapshot.json"],
                       "path": "fixtures/adapter-snapshot.json",
                       "old": f'"tick": {adapter["snapshot"]["tick"]}',
                       "new": f'"tick": {adapter["snapshot"]["tick"] + 1}',
                       "fixture": {"fixtures/adapter-snapshot.json": json.dumps(adapter, ensure_ascii=False, indent=2)}})
    return faelle


def golden_baseline_stale() -> bool:
    """HEAD-Register veraltet: die Golden-Gegenproben brauchen einen committeten Bezug."""
    register = ROOT / "docs" / "08-validation" / "golden-register.json"
    if not register.is_file():
        return True
    shown = subprocess.run(["git", "show", "HEAD:docs/08-validation/golden-register.json"],
                           cwd=ROOT, capture_output=True, text=True)
    if shown.returncode != 0:
        return True
    return shown.stdout.strip() != register.read_text(encoding="utf-8").strip()


def build_cases() -> list[dict]:
    image, sha = pixel_sha()
    start = start_hash()
    gitdatei = "gitdir:" if (ROOT / ".git").is_file() else ""
    kern = json.loads((ROOT / "content" / "parity.json").read_text(encoding="utf-8"))["expected"]["coreHash"]
    spiegel = ROOT / "docs" / "08-validation" / "patch-mirror.json"
    hat_views = spiegel.is_file() and '"viewsHash"' in spiegel.read_text(encoding="utf-8")
    faelle = [
        {
            "check": "preflight", "name": "Defektes Git ist Blockade",
            "cmd": ["scripts/preflight.py"], "marker": "Git-Status nicht lesbar",
            "path": ".git", "old": "gitdir:", "new": "kein-gitdir:",
        },
        {
            "check": "parity", "name": "Vektor verfaelscht",
            "cmd": ["scripts/parity.py", "--vector"], "marker": "coreHash",
            "path": "content/parity.json", "old": f'"coreHash": "{kern}"',
            "new": f'"coreHash": "{flip(kern)}"',
        },
        {
            "check": "golden", "name": "Freigabe im selben Lauf",
            "cmd": ["scripts/golden.py", "--write"], "marker": "Freigabe (contract)",
            "path": "content/site-instances.json", "old": '"berry": 42000', "new": '"berry": 42001',

        },
        {
            "check": "golden", "name": "Kernaenderung ohne Wirkung",
            "cmd": ["scripts/golden.py", "--check"], "marker": "Kernaenderung ohne Wirkung",
            "path": "simcore/src/world_citizens.c", "old": None, "new": "\n/* Red-Team-Probelauf ohne Wirkung. */\n",
        },
        {
            "check": "gate", "name": "AUS-011 entfernt, Gate blockt",
            "cmd": ["scripts/parity.py", "--check"], "marker": "Render-Gates BLOCK",
            "path": "config/sprach-ausnahmen.json", "old": '"id": "AUS-011"', "new": '"id": "AUS-XX11"',
        },
        {
            "check": "m4", "name": "Pixel-SHA verfaelscht",
            "cmd": ["scripts/verify_m4.py"], "marker": "Pixel-SHA weicht ab",
            "path": "scripts/verify_m4.py", "old": sha, "new": flip(sha),
        },
        {
            "check": "draw", "name": "Draw-Entscheidung verdreht",
            "cmd": ["scripts/verify_draw_parity.py"], "marker": "Draw-Entscheidung weicht ab",
            "path": "preview/lib/draw-list.js", "old": "const LAYER_ACTOR = 2;", "new": "const LAYER_ACTOR = 3;",
        },
        {
            "check": "sequence", "name": "StartHash verfaelscht",
            "cmd": ["scripts/verify_sequence.py"], "marker": "StartHash weicht ab",
            "path": "scripts/verify_sequence.py", "old": f'START_HASH = "{start}"', "new": f'START_HASH = "{flip(start)}"',
        },
        {
            "check": "mirror", "name": "Referenz-Hash verfaelscht",
            "cmd": ["scripts/patcher/patch_mirror.py", "--check"], "marker": "referenzHash",
            "path": "docs/08-validation/patch-mirror.json", "old": '"referenzHash": "', "new": '"referenzHash": "0',
        },
        {
            "check": "mirror", "name": "Save-SHA verfaelscht",
            "cmd": ["scripts/patcher/patch_mirror.py", "--check"], "marker": "MIRROR_INVALID",
            "path": "docs/08-validation/patch-mirror.json", "old": '"sha256": "', "new": '"sha256": "0',
        },
        {
            "check": "mirror", "name": "ViewsHash verfaelscht",
            "cmd": ["scripts/patcher/patch_mirror.py", "--check"], "marker": "MIRROR_INVALID",
            "path": "docs/08-validation/patch-mirror.json", "old": '"viewsHash": "', "new": '"viewsHash": "0',
        },
        {
            "check": "mirror", "name": "Referenz veraltet",
            "cmd": ["scripts/patcher/patch_mirror.py", "--check"], "marker": "MIRROR_STALE",
            "path": "simcore/src/world_citizens.c", "old": None, "new": "\n/* Driftprobe. */\n",
        },
        {
            "check": "patch", "name": "JSON kaputt",
            "cmd": ["scripts/patcher/patch_validators.py", "--probe", "docs/08-validation/golden-register.json"],
            "marker": "Expecting", "path": "docs/08-validation/golden-register.json",
            "old": '"schemaVersion": 1,', "new": '"schemaVersion": 1,,',
        },
    ]
    faelle += _zusatzfaelle()
    faelle = [fall for fall in faelle if fall.get("path") != ".git" or gitdatei]
    if not hat_views:
        faelle = [fall for fall in faelle if fall["name"] != "ViewsHash verfaelscht"]
    if golden_baseline_stale():
        print("SKIP_BASELINE: HEAD-Register veraltet; Golden-Gegenproben laufen nach dem Commit")
        faelle = [fall for fall in faelle if fall["check"] != "golden"]
    return faelle


