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
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(Path(__file__).resolve().parent))
from redteam_cases import build_cases, sha256_von  # noqa: E402


def read(path: Path) -> str:
    return path.read_text(encoding="utf-8")


def git(*args: str) -> tuple[int, str]:
    result = subprocess.run(["git", *args], cwd=ROOT, capture_output=True, text=True)
    return result.returncode, (result.stdout + result.stderr).strip()


def _arbeitsstand(sandbox: Path) -> int:
    """Kopiert den unfertigen Arbeitsstand; liefert die Zahl der Pfade.

    Auf sauberem Baum ist die Zahl 0: dann darf der Sandbox-Stempel nicht
    laufen, weil ein Beleg ohne Arbeitsstand eine Blockade ist.
    """
    _, geaendert = git("diff", "--name-only", "HEAD")
    _, neu = git("ls-files", "--others", "--exclude-standard")
    pfade = geaendert.split() + neu.split()
    for rel in pfade:
        quelle = ROOT / rel
        ziel = sandbox / rel
        if not quelle.is_file():
            ziel.unlink(missing_ok=True)
            continue
        ziel.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(quelle, ziel)
    return len(pfade)


def make_sandbox() -> Path:
    sandbox = Path(tempfile.mkdtemp(prefix="wwa-redteam-"))
    sandbox.rmdir()
    code, output = git("worktree", "add", "--detach", str(sandbox), "HEAD")
    if code != 0:
        raise SystemExit(f"BLOCK: Worktree nicht angelegt: {output}")
    if _arbeitsstand(sandbox):
        subprocess.run([sys.executable, str(sandbox / "scripts" / "preflight_run_evidence.py"), "--stempel"],
                       cwd=sandbox, capture_output=True, text=True)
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
    for rel, inhalt in (case.get("fixture") or {}).items():
        ziel = sandbox / rel
        ziel.parent.mkdir(parents=True, exist_ok=True)
        ziel.write_text(inhalt, encoding="utf-8")
    target = sandbox / case["path"] if case.get("path") else None
    backup = target.read_bytes() if target is not None and target.is_file() else None
    stabil = {rel: sha256_von(sandbox / rel) for rel in case.get("sha_stabil") or []}
    happy_rc, happy_out = run(case["cmd"], sandbox)
    try:
        if not case.get("kein_inject"):
            inject(case, sandbox)
        fault_rc, fault_out = run(case.get("cmd_fehler") or case["cmd"], sandbox)
        nachher = {rel: sha256_von(sandbox / rel) for rel in stabil}
        fehlend = [rel for rel in case.get("nicht_da") or [] if (sandbox / rel).exists()]
    finally:
        if backup is not None:
            restore(case, sandbox, backup)
    back_rc, back_out = run(case["cmd"], sandbox)
    caught = fault_rc != 0 and case["marker"] in fault_out and case["marker"] not in happy_out
    unveraendert = stabil == nachher and not fehlend
    detail = f"happy rc={happy_rc}, Fehler rc={fault_rc}, zurueck rc={back_rc}"
    if not caught:
        detail += " | Marker fehlt oder war schon gruen da"
    if not unveraendert:
        detail += f" | Stand veraendert: {fehlend or [r for r in stabil if stabil[r] != nachher.get(r)]}"
    return caught and happy_rc == 0 and back_rc == 0 and unveraendert, detail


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


def run_mutation() -> int:
    sys.path.insert(0, str(ROOT / "scripts"))
    from verify_mutation import SANDBOX_PARTS
    fehlt = [str(part) for part in SANDBOX_PARTS if not (ROOT / part).exists()]
    if not (ROOT / "host" / "build" / "where-we-are-host").exists():
        fehlt.append("host/build/where-we-are-host")
    if fehlt:
        print(f"TOOLCHAIN_REQUIRED: Voraussetzung fuer die Mutationsmatrix fehlt: {', '.join(fehlt)}")
        return 3
    result = subprocess.run([sys.executable, str(ROOT / "scripts" / "verify_mutation.py")],
                            cwd=ROOT, capture_output=True, text=True)
    ausgabe = (result.stdout.strip().splitlines() or result.stderr.strip().splitlines() or ["keine Ausgabe"])
    print(ausgabe[-1])
    if "Sandbox-Quelle fehlt" in "\n".join(ausgabe):
        print("TOOLCHAIN_REQUIRED: Mutationsmatrix braucht den Host-Build; kein Fehlschlag der Gegenproben")
        return 3
    return result.returncode


def select(cases: list[dict], part: str | None, size: int) -> list[dict]:
    """Teilt die Gegenproben in getrennt laufbare Stuecke; jeder Lauf bleibt zeitlich beherrschbar."""
    if not part:
        return cases
    index = max(1, int(part)) - 1
    return cases[index * size:(index + 1) * size]


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--list", action="store_true", help="Faelle auflisten")
    parser.add_argument("--skip-mutation", action="store_true", help="Mutationsmatrix nicht mitfahren")
    parser.add_argument("--part", default=None, help="Nur dieses Stueck der Gegenproben fahren (1, 2, ...)")
    parser.add_argument("--size", type=int, default=3, help="Faelle je Stueck")
    parser.add_argument("--only", action="append", default=None, help="Nur Faelle mit diesem Text im Namen")
    parser.add_argument("--mutation-only", action="store_true", help="Nur die 16 Mutationsfaelle")
    args = parser.parse_args()
    if args.mutation_only:
        return run_mutation()
    cases = build_cases()
    if args.list:
        for index, case in enumerate(cases):
            print(f"{index:2}  {case['check']:10} {case['name']}")
        return 0
    if args.only:
        cases = [c for c in cases if any(t.lower() in f"{c['check']} {c['name']}".lower() for t in args.only)]
    cases = select(cases, args.part, max(1, args.size))
    if not cases:
        raise SystemExit("BLOCK: keine Gegenprobe ausgewaehlt")
    sandbox = make_sandbox()
    rows: list[tuple[str, str, bool, str]] = []
    try:
        for case in cases:
            ok, detail = run_case(case, sandbox)
            rows.append((case["check"], case["name"], ok, detail))
    finally:
        drop_sandbox(sandbox)
    code = summary(rows)
    if args.skip_mutation or args.part or args.only:
        return code
    if code != 0:
        return code
    mut = run_mutation()
    return mut if mut in (0, 3) else 1


if __name__ == "__main__":
    sys.exit(main())
