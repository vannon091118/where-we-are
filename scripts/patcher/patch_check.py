#!/usr/bin/env python3
"""Patch-Pruefung: Schema, Basis, Hashes, Impact, Validatoren, VM, nativ."""
from __future__ import annotations

import argparse
import json
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

HIER = str(Path(__file__).resolve().parent)
SCRIPTS = str(Path(HIER).parent)
for eintrag in (HIER, SCRIPTS):
    if eintrag not in sys.path:
        sys.path.insert(0, eintrag)

import patch_impact
import patch_io
import patch_mirror
import patch_parse
import patch_stage
import patch_tx
import patch_validators

PASS = "PASS"
BLOCK = "BLOCK"
NATIVE = "NATIVE_REQUIRED"
TOOL = "TOOLCHAIN_REQUIRED"
UNSUP = "UNSUPPORTED"
WARN = "WARN"
WARN_ACCEPTED = "WARN_ACCEPTED"
MODI = ("static", "vm", "native")
RANG = {PASS: 0, "MIRROR_STALE": 1, UNSUP: 2, TOOL: 3, NATIVE: 3, "MIRROR_INVALID": 4, BLOCK: 5}
CODE = {PASS: 0, BLOCK: 1, NATIVE: 3, TOOL: 3, UNSUP: 4, "MIRROR_STALE": 5, "MIRROR_INVALID": 5}
KERN = ("simcore/", "cpp-core/", "host/", "content/")


def _schlimm(*werte: str) -> str:
    return max([w for w in werte if w], key=lambda w: RANG[w], default=PASS)


def _virtuell(root: Path, ops: list[patch_parse.Operation]) -> set[str]:
    vorhanden = patch_validators.vorhandene_dateien(root)
    for op in ops:
        if op.op in patch_parse.ANLEGEN:
            vorhanden.add(op.pfad)
        elif op.op in ("DELETE", "BINARY_DELETE"):
            vorhanden.discard(op.pfad)
    return vorhanden


def _kopie(root: Path, ziel: Path) -> None:
    shutil.copytree(root, ziel, ignore=shutil.ignore_patterns(
        ".git", "build", "__pycache__", "node_modules", ".venv"))


def _git_sandkasten(ziel: Path) -> None:
    if not shutil.which("git"):
        return
    for befehl in (["git", "init", "-q"], ["git", "add", "-A"],
                   ["git", "-c", "user.name=Sandkasten", "-c", "user.email=sandbox@example.com",
                    "commit", "-qm", "sandkasten"]):
        subprocess.run(befehl, cwd=str(ziel), capture_output=True, text=True, timeout=120)


C_FLAGS = ("-std=c11", "-Wall", "-Wextra", "-Werror", "-fsyntax-only")


def _c_include(rel: str) -> list[str]:
    if rel.startswith("host/"):
        return ["-I", "host", "-I", "host/headless", "-I", "simcore/include"]
    if rel.startswith("cpp-core/"):
        return ["-I", "cpp-core/acceptance", "-I", "simcore/include"]
    return ["-I", "simcore/include", "-I", "simcore/src"]


def _c_syntax(ziel: Path, cc: str, pfade: list[str]) -> dict:
    fehler: list[dict] = []
    for rel in pfade:
        cmd = [cc, *C_FLAGS, *_c_include(rel)]
        if rel.endswith(".h"):
            cmd += ["-include", str(ziel / rel), "-x", "c", os.devnull]
        else:
            cmd += ["-x", "c", str(ziel / rel)]
        lauf = subprocess.run(cmd, cwd=str(ziel), capture_output=True, text=True, timeout=120)
        if lauf.returncode != 0:
            fehler.append({"path": rel, "message": (lauf.stderr or lauf.stdout).strip()[-300:]})
    return {"name": "c_syntax", "status": PASS if not fehler else BLOCK,
            "detail": "alle gepatchten C-Dateien einzeln geprueft" if not fehler
            else f"{len(fehler)} Datei(en) syntaktisch fehlerhaft",
            "files": fehler}


def _nativ(root: Path, patch: dict) -> dict:
    make = shutil.which("make")
    cc = shutil.which("cc") or shutil.which("gcc")
    fehlt = [name for name, wert in (("make", make), ("cc", cc)) if not wert]
    if fehlt:
        return {"status": TOOL, "checks": [],
                "findings": [{"code": "toolchain", "message": f"fehlt: {', '.join(fehlt)}"}]}
    tmp = Path(tempfile.mkdtemp(prefix="wpatch-nativ-"))
    ziel = tmp / "repo"
    checks: list[dict] = []
    try:
        _kopie(root, ziel)
        lauf = patch_tx.wende_an(ziel, patch, journal_pfad=tmp / "journal.jsonl")
        checks.append({"name": "apply_sandbox", "status": PASS if lauf["status"] == "applied" else BLOCK,
                       "detail": lauf["status"]})
        if lauf["status"] != "applied":
            return {"status": BLOCK, "checks": checks,
                    "findings": [{"code": "sandbox_apply", "message": str(lauf["errors"])[:400]}]}
        _git_sandkasten(ziel)
        bau = subprocess.run(
            [make, "-C", str(ziel / "cpp-core"), "clean", "build/test_simcore",
             "build/libsimcore.so", "build/libsimcore.a", "build/simcore_cli"],
            capture_output=True, text=True,
            env={**os.environ, "PATH": str(Path(make).parent) + os.pathsep + (os.environ.get("PATH") or "")},
            timeout=900)
        checks.append({"name": "c11_build", "status": PASS if bau.returncode == 0 else BLOCK,
                       "detail": (bau.stderr or bau.stdout).strip()[-400:]})
        if bau.returncode != 0:
            return {"status": BLOCK, "checks": checks, "findings": [{"code": "c11_build", "message": "Build fehlgeschlagen"}]}
        c_pfade = sorted({str(op.get("path")) for op in (patch.get("operations") or [])
                          if isinstance(op, dict) and str(op.get("path", "")).endswith((".c", ".h"))})
        if c_pfade:
            syntax = _c_syntax(ziel, str(cc), c_pfade)
            checks.append({"name": syntax["name"], "status": syntax["status"], "detail": syntax["detail"]})
            if syntax["status"] != PASS:
                return {"status": BLOCK, "checks": checks,
                        "findings": [{"code": "c_syntax",
                                      "message": json.dumps(syntax["files"], ensure_ascii=False)[:600]}]}
        test = ziel / "cpp-core" / "build" / "test_simcore"
        lauf_test = subprocess.run([str(test)], cwd=str(ziel / "cpp-core"), capture_output=True, text=True, timeout=900)
        bestanden = lauf_test.returncode == 0 and "0 failed" in (lauf_test.stdout + lauf_test.stderr)
        checks.append({"name": "core_tests", "status": PASS if bestanden else BLOCK,
                       "detail": (lauf_test.stdout or lauf_test.stderr).strip()[-300:]})
        for name, befehl in (("parity_vector", ["scripts/parity.py", "--vector"]),
                             ("golden", ["scripts/golden.py", "--check"])):
            lauf_g = subprocess.run([sys.executable, *befehl], cwd=str(ziel),
                                    capture_output=True, text=True, timeout=900)
            checks.append({"name": name, "status": PASS if lauf_g.returncode == 0 else BLOCK,
                           "detail": (lauf_g.stdout + lauf_g.stderr).strip()[-400:]})
        render = subprocess.run([sys.executable, "scripts/parity.py", "--check"], cwd=str(ziel),
                                capture_output=True, text=True, timeout=900)
        render_text = (render.stdout + render.stderr).strip()
        akzeptiert = render.returncode == 0 and "OK: AUS-011" in render_text
        checks.append({"name": "parity_render",
                       "status": (WARN_ACCEPTED if akzeptiert else PASS) if render.returncode == 0 else WARN,
                       "detail": render_text[-400:]})
        beruehrt = [str(op.get("path", "")) for op in (patch.get("operations") or []) if isinstance(op, dict)]
        if any(pfad.startswith(("host/", "preview/")) for pfad in beruehrt):
            draw = subprocess.run([sys.executable, "scripts/verify_draw_parity.py"], cwd=str(ziel),
                                  capture_output=True, text=True, timeout=900)
            checks.append({"name": "draw", "status": PASS if draw.returncode == 0 else BLOCK,
                           "detail": (draw.stdout + draw.stderr).strip()[-400:]})
        findings = [{"code": c["name"], "message": f"{WARN}: {c['detail'][:300]}"}
                    for c in checks if c["status"] == WARN]
        status = PASS if all(c["status"] in (PASS, WARN_ACCEPTED) for c in checks) else BLOCK
        if status == BLOCK:
            findings.append({"code": "native", "message": "native Kette nicht bestanden"})
        return {"status": status, "checks": checks, "findings": findings}
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


def run(mode: str, root: Path, patch_pfad: str | Path, adapter: dict | None = None) -> dict:
    if mode not in MODI:
        raise SystemExit(f"BLOCK: unbekannter Modus {mode}")
    root = Path(root).resolve()
    bericht: dict = {"status": BLOCK, "mode": mode, "patch": None, "base": None,
                     "impact": None, "validators": [], "native": None, "mirror": None,
                     "apply_allowed": False, "errors": []}
    try:
        patch = patch_parse.lade(Path(patch_pfad))
    except patch_parse.PatchFehler as exc:
        bericht["errors"] = exc.fehler
        return bericht
    bericht["patch"] = {"id": patch.get("id"), "base_revision": patch.get("base_revision"),
                        "operations": len(patch.get("operations") or [])}
    trocken = patch_tx.wende_an(root, patch, dry_run=True)
    bericht["base"] = trocken.get("base_revision")
    if trocken["status"] != "validated":
        bericht["errors"] = trocken["errors"]
        bericht["status"] = BLOCK
        return bericht
    ops = patch_parse.plane(patch)
    staging = Path(tempfile.mkdtemp(prefix="wpatch-check-"))
    fehler: dict = {"errors": [], "operations": []}
    try:
        eintraege = patch_stage.plane(root, ops, staging, fehler)
    finally:
        shutil.rmtree(staging, ignore_errors=True)
    if fehler["errors"]:
        bericht["errors"] = fehler["errors"]
        bericht["status"] = BLOCK
        return bericht
    pfade = [op.pfad for op in ops]
    impact = patch_impact.report(root, pfade)
    bericht["impact"] = impact
    if impact["errors"]:
        bericht["errors"] = impact["errors"]
        bericht["status"] = BLOCK
        return bericht
    native = _nativ(root, patch) if mode == "native" else None
    bericht["native"] = native
    native_c = bool(native and native["status"] == PASS)
    ergebnisse = patch_validators.pruefe_eintraege(eintraege, root, _virtuell(root, ops), native_c)
    bericht["validators"] = ergebnisse
    validatoren = patch_validators.gesamtzustand(ergebnisse)
    c_anteil = any(patch_validators.sprache(op.pfad) == "c" for op in ops)
    kern = any(op.pfad.startswith(KERN) for op in ops)
    mirror = patch_mirror.pruefe(root, adapter) if mode in ("vm", "native") else None
    bericht["mirror"] = mirror
    teile = [validatoren]
    if native:
        teile.append(native["status"])
    if mirror and (mirror["status"] == "MIRROR_INVALID" or (mirror["status"] == "MIRROR_STALE" and not kern)):
        teile.append(mirror["status"])
    status = _schlimm(*teile)
    bericht["status"] = status
    bericht["mirror_expected_stale"] = bool(mirror and mirror["status"] == "MIRROR_STALE" and kern)
    bericht["apply_allowed"] = status == PASS and (not c_anteil or (mode == "native" and native_c))
    if c_anteil and mode != "native":
        bericht["apply_allowed"] = False
        bericht["errors"].append(patch_io.fehler(
            "native_required", "C11-Aenderung braucht --mode native mit bestandenem Build", None))
    return bericht


def exit_code(bericht: dict) -> int:
    return CODE.get(bericht.get("status"), 1)


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Patch gegen Arbeitsbaum pruefen (ohne Aenderung)")
    parser.add_argument("--patch", required=True)
    parser.add_argument("--root", default=".")
    parser.add_argument("--mode", choices=MODI, default="static")
    parser.add_argument("--adapter", default=None)
    args = parser.parse_args(argv)
    adapter = json.loads(Path(args.adapter).read_text(encoding="utf-8")) if args.adapter else None
    bericht = run(args.mode, Path(args.root), args.patch, adapter)
    print(json.dumps(bericht, ensure_ascii=False, indent=2))
    return exit_code(bericht)


def self_test() -> None:
    assert _schlimm(PASS, NATIVE) == NATIVE and _schlimm(PASS, BLOCK, "MIRROR_STALE") == BLOCK
    assert exit_code({"status": PASS}) == 0 and exit_code({"status": NATIVE}) == 3


if __name__ == "__main__":
    self_test()
    sys.exit(main())
