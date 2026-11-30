#!/usr/bin/env python3
"""Red-Team-Lauf: jede Pruefung muss gruen fahren UND einen Fehler fangen.

Ein gruener Happy Path beweist nur, dass etwas laeuft. Der Gegenbeweis ist
Pflicht: derselbe Aufruf mit einem injizierten Fehler muss rot werden und
nach der Ruecknahme wieder gruen sein. Alle Faelle laufen in einem eigenen
git-Worktree auf HEAD; der Arbeitsbaum wird nie veraendert.
"""
from __future__ import annotations

import argparse
import json
import re
import subprocess
import sys
import tempfile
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


def build_cases() -> list[dict]:
    image, sha = pixel_sha()
    start = start_hash()
    return [
        {
            "check": "preflight", "name": "Warnung ist Blockade",
            "cmd": ["scripts/preflight.py"], "marker": "WARN ist BLOCK",
            "path": ".git", "old": None, "new": None, "remove": True,
        },
        {
            "check": "parity", "name": "Content-Drift",
            "cmd": ["scripts/parity.py", "--check"], "marker": "Paritaet contentDigest",
            "path": "content/site-instances.json", "old": '"berry": 42000', "new": '"berry": 42001',
        },
        {
            "check": "golden", "name": "Kernaenderung ohne Wirkung",
            "cmd": ["scripts/golden.py", "--check"], "marker": "Kernaenderung ohne Wirkung",
            "path": "simcore/src/world_citizens.c", "old": None, "new": "\n/* Red-Team-Probelauf ohne Wirkung. */\n",
        },
        {
            "check": "m4", "name": "Pixel-SHA verfaelscht",
            "cmd": ["scripts/verify_m4.py"], "marker": "Pixel-SHA weicht ab",
            "path": "scripts/verify_m4.py", "old": sha, "new": flip(sha),
        },
        {
            "check": "sequence", "name": "StartHash verfaelscht",
            "cmd": ["scripts/verify_sequence.py"], "marker": "StartHash weicht ab",
            "path": "scripts/verify_sequence.py", "old": f'START_HASH = "{start}"', "new": f'START_HASH = "{flip(start)}"',
        },
    ]


def git(*args: str) -> tuple[int, str]:
    result = subprocess.run(["git", *args], cwd=ROOT, capture_output=True, text=True)
    return result.returncode, (result.stdout + result.stderr).strip()


def make_sandbox() -> Path:
    sandbox = Path(tempfile.mkdtemp(prefix="wwa-redteam-"))
    sandbox.rmdir()
    code, output = git("worktree", "add", "--detach", str(sandbox), "HEAD")
    if code != 0:
        raise SystemExit(f"BLOCK: Worktree nicht angelegt: {output}")
    build = subprocess.run(["make", "-C", str(sandbox / "cpp-core"), "build/libsimcore.so"],
                           capture_output=True, text=True)
    if build.returncode != 0:
        raise SystemExit("BLOCK: Kernbibliothek im Worktree nicht gebaut")
    return sandbox


def drop_sandbox(sandbox: Path) -> None:
    git("worktree", "remove", "--force", str(sandbox))
    git("worktree", "prune")


def run(cmd: list[str], sandbox: Path) -> tuple[int, str]:
    result = subprocess.run([sys.executable, str(sandbox / cmd[0]), *cmd[1:]],
                            cwd=sandbox, capture_output=True, text=True)
    return result.returncode, (result.stdout + result.stderr)


def inject(case: dict, sandbox: Path) -> Path:
    path = sandbox / case["path"]
    if case.get("remove"):
        path.unlink()
        return path
    text = read(path)
    if case["old"] is None:
        path.write_text(text + case["new"], encoding="utf-8")
    else:
        if case["old"] not in text:
            raise SystemExit(f"BLOCK: Anker fehlt in {case['path']}")
        path.write_text(text.replace(case["old"], case["new"], 1), encoding="utf-8")
    return path


def restore(case: dict, sandbox: Path, backup: bytes | None) -> None:
    path = sandbox / case["path"]
    if case.get("remove"):
        path.write_bytes(backup if backup is not None else b"")
        return
    path.write_bytes(backup)


def run_case(case: dict, sandbox: Path) -> tuple[bool, str]:
    target = sandbox / case["path"]
    backup = None if case.get("remove") else target.read_bytes()
    if case.get("remove"):
        backup = target.read_bytes()
    happy_rc, happy_out = run(case["cmd"], sandbox)
    try:
        inject(case, sandbox)
        fault_rc, fault_out = run(case["cmd"], sandbox)
    finally:
        restore(case, sandbox, backup)
    back_rc, back_out = run(case["cmd"], sandbox)
    caught = fault_rc != 0 and case["marker"] in fault_out and case["marker"] not in happy_out
    clean = happy_rc == 0 and back_rc == 0
    detail = f"happy rc={happy_rc}, Fehler rc={fault_rc}, zurueck rc={back_rc}"
    if not caught:
        detail += " | Marker fehlt oder war schon gruen da"
    return caught and clean, detail


def summary(rows: list[tuple[str, str, bool, str]], extra: str = "") -> int:
    print(f"{'Pruefung':10} {'Fall':28} Ergebnis")
    failed = 0
    for check, name, ok, detail in rows:
        if not ok:
            failed += 1
        print(f"{check:10} {name:28} {'OK  ' if ok else 'BAD '} {detail}")
    total = len(rows)
    print(f"GESAMT: {'PASS' if not failed else 'BLOCK'} ({total - failed}/{total} Gegenproben){extra}")
    return 0 if not failed else 1


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--list", action="store_true", help="Faelle auflisten")
    parser.add_argument("--skip-mutation", action="store_true", help="Mutationsmatrix nicht mitfahren")
    args = parser.parse_args()
    cases = build_cases()
    if args.list:
        for index, case in enumerate(cases):
            print(f"{index:2}  {case['check']:10} {case['name']}")
        return 0
    sandbox = make_sandbox()
    rows: list[tuple[str, str, bool, str]] = []
    try:
        for case in cases:
            ok, detail = run_case(case, sandbox)
            rows.append((case["check"], case["name"], ok, detail))
    finally:
        drop_sandbox(sandbox)
    code = summary(rows)
    if args.skip_mutation:
        return code
    result = subprocess.run([sys.executable, str(ROOT / "scripts" / "verify_mutation.py")],
                            cwd=ROOT, capture_output=True, text=True)
    tail = result.stdout.strip().splitlines()[-1] if result.stdout.strip() else "keine Ausgabe"
    print(tail)
    return code if result.returncode == 0 else 1


if __name__ == "__main__":
    sys.exit(main())
