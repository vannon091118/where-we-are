#!/usr/bin/env python3
"""Golden-Register des Kerns: Startzustand und Ergebnis-Hash, geprueft gegen HEAD.

Der Vergleichsmassstab ist der letzte Commit, nicht der Arbeitsbaum. Damit ist
ein Golden-Wert nicht mehr frei drehbar: ohne Aenderung am Kern darf er sich
nicht bewegen, und mit Aenderung am Kern muss der Ergebnis-Hash abweichen.
Ein gleicher Ergebnis-Hash nach einer Kernanderung belegt keine Wirkung.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import subprocess
import sys
from datetime import date
from pathlib import Path

import authorizations
import parity
import parity_core
from toolchain import finde_make, make_env

ROOT = parity.ROOT
VECTOR = parity.VECTOR
REGISTER = ROOT / "docs" / "08-validation" / "golden-register.json"
KERNEL = "simcore"
SAME_START = "goldener Startzustand veraendert"
NO_EFFECT = "Kernaenderung ohne Wirkung: gleicher Ergebnis-Hash wie die Vorgaengerversion, kein Beleg"
NO_CAUSE = "Golden geaendert ohne Kernaenderung"
DRAW_DUMP = ROOT / "cpp-core" / "build" / ("host_headless.exe" if sys.platform == "win32" else "host_headless")
STALE_DRAW = "Draw-Liste ungebaut"


def git(*args: str) -> str:
    result = subprocess.run(["git", *args], cwd=ROOT, capture_output=True, text=True)
    return result.stdout if result.returncode == 0 else ""


def head_payload(rel: Path) -> dict | None:
    raw = git("show", f"HEAD:{rel.relative_to(ROOT).as_posix()}")
    if not raw.strip():
        return None
    try:
        return json.loads(raw)
    except json.JSONDecodeError:
        return None


def _geerbt(pfad: str, elternteil: str) -> bool:
    """Inhalt im Arbeitsbaum identisch mit dem hereingemergten Elternteil."""
    result = subprocess.run(
        ["git", "diff", "--quiet", elternteil, "--", pfad],
        cwd=ROOT, capture_output=True, text=True,
    )
    return result.returncode == 0


def _hereingemergt() -> str:
    result = subprocess.run(
        ["git", "rev-parse", "--verify", "-q", "MERGE_HEAD"],
        cwd=ROOT, capture_output=True, text=True,
    )
    return result.stdout.strip() if result.returncode == 0 else ""


def kernel_changed() -> bool:
    """Kern geaendert gegen HEAD, ohne was unveraendert vom Merge kam.

    Ein Merge traegt Aenderungen des anderen Elternteils mit. Die sind in ihrem
    eigenen Commit belegt; sie hier als neue Kernänderung zu zaehlen, wuerde
    `NO_EFFECT` fuer einen Stand melden, der dort schon geprueft wurde.
    """
    tracked = git("diff", "--name-only", "HEAD", "--", KERNEL).split()
    hereingemergt = _hereingemergt()
    if hereingemergt:
        tracked = [pfad for pfad in tracked if not _geerbt(pfad, hereingemergt)]
    untracked = git("ls-files", "--others", "--exclude-standard", "--", KERNEL).split()
    return bool(tracked or untracked)


def draw_hash_once() -> str:
    result = subprocess.run([str(DRAW_DUMP), "--dump-draw"], cwd=ROOT, capture_output=True, text=True)
    if result.returncode != 0:
        raise SystemExit(f"BLOCK: --dump-draw Exit {result.returncode}")
    entries = json.loads(result.stdout.strip().splitlines()[-1])["entries"]
    return hashlib.sha256(json.dumps(entries, sort_keys=True).encode("utf-8")).hexdigest()


def draw_digest() -> str:
    """Digest der Zeichenentscheidungen: eine Kernanderung muss auch hier wirken."""
    if not DRAW_DUMP.exists():
        make_pfad, _, _, _ = finde_make(ROOT)
        if not make_pfad:
            raise SystemExit("BLOCK: Build-Toolchain nicht gefunden")
        built = subprocess.run([make_pfad, "-C", str(ROOT / "cpp-core"), "build/host_headless"],
                               capture_output=True, text=True, env=make_env(make_pfad))
        if built.returncode != 0:
            raise SystemExit(f"BLOCK: {STALE_DRAW}: {built.stderr.strip()[-200:]}")
    first = draw_hash_once()
    if first != draw_hash_once():
        raise SystemExit("BLOCK: Draw-Liste nicht deterministisch, zwei Laeufe liefern verschiedene Digests")
    return first


def measure() -> dict:
    config, commands = parity.build_commands()
    first = parity_core.run_vector(config, commands)
    second = parity_core.run_vector(config, commands)
    starts = (parity_core.start_hash(config), parity_core.start_hash(config))
    if first["coreHash"] != second["coreHash"] or starts[0] != starts[1]:
        raise SystemExit("BLOCK: Kern nicht deterministisch, zwei Laeufe liefern verschiedene Hashes")
    return {
        "drawHash": draw_digest(),
        "startHash": starts[0],
        "coreHash": first["coreHash"],
        "saveSize": first["saveSize"],
        "saveSha256": first["saveSha256"],
        "contentDigest": parity.content_digest(),
    }


def pruefe_freigaben(start_change: str | None, authorization: str | None,
                     start_authorization: str | None) -> str | None:
    """Eine Startaenderung braucht eine eigene Freigabe, keine geborgte."""
    if not start_change:
        return None
    if not start_authorization:
        return "Startaenderung braucht --start-authorization (start)"
    if start_authorization == authorization:
        return "Start- und Vertragsfreigabe muessen verschieden sein"
    return None


def write_register(start_change: str | None, authorization: str | None = None,
                   start_authorization: str | None = None) -> int:
    live = measure()
    previous = head_payload(REGISTER) or {}
    payload = {
        "schemaVersion": 1,
        "generatedAt": date.today().isoformat(),
        "note": "Erzeugt von scripts/golden.py --write. Pruefung: make golden-check.",
        "kernelPaths": KERNEL,
        **live,
    }
    fehler = pruefe_freigaben(start_change, authorization, start_authorization)
    if fehler:
        print(f"BLOCK: {fehler}")
        return 1
    if start_change:
        ident = authorizations.require(ROOT, start_authorization, "start")
        payload["startChange"] = f"{ident} {start_change}"
    if (previous.get("contentDigest")
            and previous["contentDigest"] != live["contentDigest"]
            and not authorization):
        print("BLOCK: content/ hat sich geaendert; Freigabe (contract) fehlt")
        return 1
    if previous.get("coreHash") and previous["coreHash"] != live["coreHash"]:
        payload["contractAuthorization"] = authorizations.require(ROOT, authorization, "contract")
    elif previous.get("contractAuthorization"):
        # Der Kern ist unveraendert; die bestehende Freigabe bleibt als Herkunft stehen.
        payload["contractAuthorization"] = previous["contractAuthorization"]
    REGISTER.write_text(parity.dump(payload), encoding="utf-8")
    print(f"GOLDEN geschrieben: start={live['startHash']} result={live['coreHash']} saveSize={live['saveSize']}")
    return 0


def check_register(root: Path, blocking: list[str]) -> None:
    if not finde_make(root)[0]:
        blocking.append("Golden nicht pruefbar: Build-Toolchain fehlt")
        return
    live = measure()
    vector = parity.load(VECTOR)["expected"]
    if live["coreHash"] != vector["coreHash"]:
        blocking.append(f"Vertrag und Messung widersprechen sich: Vertrag {vector['coreHash']} != heute {live['coreHash']}; 'make parity' ausfuehren")
    current = parity.load(REGISTER) if REGISTER.exists() else None
    previous = head_payload(REGISTER)
    if current is None:
        blocking.append(f"Golden-Register fehlt: {REGISTER.relative_to(ROOT).as_posix()}; 'make golden' ausfuehren")
        return
    for key in ("drawHash", "startHash", "coreHash", "saveSize", "saveSha256", "contentDigest"):
        if current.get(key) != live[key]:
            blocking.append(f"Golden-Register veraltet ({key}): {current.get(key)} != heute {live[key]}; 'make golden' ausfuehren")
    changed = kernel_changed()
    vector_head = head_payload(VECTOR) or {}
    baseline = (previous or {}).get("coreHash") or vector_head.get("expected", {}).get("coreHash")
    if changed and baseline and live["coreHash"] == baseline and live.get("drawHash") == (previous or {}).get("drawHash"):
        blocking.append(f"{NO_EFFECT}: {baseline}")
    if previous and previous.get("startHash") and previous["startHash"] != live["startHash"]:
        if current.get("startChange"):
            authorizations.check_used(root, str(current["startChange"]).split(" ", 1)[0], "start", blocking)
        else:
            blocking.append(f"{SAME_START}: {previous['startHash']} != heute {live['startHash']}")
    if previous is None and changed:
        blocking.append(f"{NO_CAUSE}: Register ist neu, Kernaenderung aber schon im Arbeitsbaum")
    if current.get("contractAuthorization"):
        authorizations.check_used(root, str(current["contractAuthorization"]).split(" ", 1)[0], "contract", blocking)
    if previous and not changed:
        moved = [key for key in ("startHash", "coreHash", "startChange") if previous.get(key) != current.get(key)]
        if moved and not current.get("contractAuthorization"):
            blocking.append(f"{NO_CAUSE}: {', '.join(moved)}")


def self_test() -> None:
    assert NO_EFFECT.split(":")[0] in NO_EFFECT
    assert SAME_START in SAME_START
    assert parity.load(VECTOR)["expected"]["coreHash"]
    assert pruefe_freigaben(None, None, None) is None
    assert pruefe_freigaben("Grund", "CHG-1", None)
    assert pruefe_freigaben("Grund", "CHG-1", "CHG-1")
    assert pruefe_freigaben("Grund", "CHG-1", "CHG-2") is None


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--write", action="store_true", help="Register aus der heutigen Messung schreiben")
    parser.add_argument("--check", action="store_true", help="Register gegen HEAD und Messung pruefen")
    parser.add_argument("--start-change", default=None, help="Grund fuer eine bewusste Aenderung des Startzustands")
    parser.add_argument("--authorization", default=None, help="Freigabe-ID (contract) aus config/change-authorizations.json (HEAD)")
    parser.add_argument("--start-authorization", default=None,
                        help="Freigabe-ID (start) aus config/change-authorizations.json (HEAD); Pflicht bei --start-change, muss von --authorization abweichen")
    args = parser.parse_args()
    self_test()
    if args.write:
        return write_register(args.start_change, args.authorization, args.start_authorization)
    blocking: list[str] = []
    check_register(ROOT, blocking)
    for item in blocking:
        print(f"BLOCK: {item}")
    if blocking:
        return 1
    live = parity.load(REGISTER)
    print(f"GOLDEN: start={live['startHash']} result={live['coreHash']} saveSize={live['saveSize']} kernGeaendert={kernel_changed()}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
