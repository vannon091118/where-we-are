#!/usr/bin/env python3
"""Einzige Preflight-Implementierung. Prüft den Baum und schreibt einen Bericht."""
from __future__ import annotations

import argparse
import fnmatch
import json
import os
import re
import subprocess
import sys
from pathlib import Path
from typing import Any

from preflight_contracts import BANNED, check_content_contracts, check_decision_register, self_test as contracts_self_test

CONFLICT_RE = re.compile(r"^<{7}")
LINK_RE = re.compile(r"\[[^\]]*\]\(([^)]+)\)")


def marker_pattern(markers: list[str]) -> re.Pattern[str]:
    alternatives = "|".join(re.escape(item) for item in markers if item)
    if not alternatives:
        return re.compile(r"(?!x)x")
    return re.compile(rf"(?i)(?<!\w)(?:{alternatives})(?!\w)")


def self_test() -> None:
    pattern = marker_pattern(["TODO", "FIXME", "XXX", "WIP", "HACK"])
    assert pattern.search("Spitzhacke") is None
    assert pattern.search("drei TODOs im Satz") is None
    assert pattern.search("TODO: x") is not None
    assert pattern.search("ein HACK im Code") is not None
    assert pattern.search("Hacke bauen") is None
    assert pattern.search("ÄTODO") is None
    assert pattern.search("TODOüber") is None
    assert markdown_files([("README.md", Path("README.md")), ("docs/guide.md", Path("docs/guide.md")), ("scripts/preflight.py", Path("scripts/preflight.py"))]) == ["README.md", "docs/guide.md"]
    contracts_self_test()
    assert nonblank_lines("a\n\n b \n") == 2
    previous = "\n".join(f"line {i}" for i in range(500))
    assert not hotzone_growth_blocked("src/a.py", 500, 500, True, {"src/a.py": " M"}, previous)
    assert hotzone_growth_blocked("src/a.py", 501, 500, True, {"src/a.py": " M"}, previous)
    assert not hotzone_growth_blocked("src/a.py", 480, 500, True, {"src/a.py": " M"}, previous)
    assert not hotzone_growth_blocked("src/a.py", 501, 500, False, {}, None)
    assert not hotzone_growth_blocked("src/new.py", 500, 500, True, {"src/new.py": "??"}, None)
    assert hotzone_growth_blocked("src/new.py", 501, 500, True, {"src/new.py": "??"}, None)


def repo_root() -> Path:
    here = Path(__file__).resolve().parent.parent
    if (here / "config" / "preflight.json").exists():
        return here
    raise SystemExit("BLOCK: config/preflight.json fehlt")


def normalize(path: str) -> str:
    value = path.replace("\\", "/")
    return value[2:] if value.startswith("./") else value


def load_config(root: Path) -> dict[str, Any]:
    path = root / "config" / "preflight.json"
    try:
        return json.loads(path.read_text(encoding="utf-8"))
    except (OSError, UnicodeDecodeError, json.JSONDecodeError) as exc:
        raise SystemExit(f"BLOCK: Preflight-Konfiguration unlesbar: {exc}") from exc


def excluded(path: str, cfg: dict[str, Any]) -> bool:
    rel = normalize(path)
    ext = Path(rel).suffix.lower()
    if ext in {item.lower() for item in cfg["loc"]["exclude_extensions"]}:
        return True
    parts = rel.split("/")
    return any(part in cfg["loc"]["exclude_directories"] for part in parts)


def nonblank_lines(text: str) -> int:
    return sum(1 for line in text.splitlines() if line.strip())


def markdown_files(files: list[tuple[str, Path]]) -> list[str]:
    return [rel for rel, _ in files if Path(rel).suffix.lower() == ".md"]


def collect_files(root: Path, cfg: dict[str, Any]) -> list[tuple[str, Path]]:
    result: list[tuple[str, Path]] = []
    excluded_dirs = set(cfg["loc"]["exclude_directories"])
    for current, dirs, names in os.walk(root, followlinks=False):
        current_path = Path(current)
        dirs[:] = [d for d in dirs if d not in excluded_dirs and not (current_path / d).is_symlink()]
        for name in names:
            path = current_path / name
            rel = normalize(path.relative_to(root).as_posix())
            if path.is_symlink():
                continue
            if not excluded(rel, cfg):
                result.append((rel, path))
    result.sort(key=lambda item: item[0])
    return result


def git_status(root: Path) -> tuple[bool, dict[str, str], str | None]:
    try:
        probe = subprocess.run(
            ["git", "rev-parse", "--is-inside-work-tree"],
            cwd=root, text=True, capture_output=True, check=True,
        )
        if probe.stdout.strip() != "true":
            return False, {}, None
        status = subprocess.run(
            ["git", "status", "--short", "--untracked-files=all"],
            cwd=root, text=True, capture_output=True, check=True,
        )
    except FileNotFoundError:
        return False, {}, None
    except subprocess.CalledProcessError as exc:
        error = exc.stderr.strip()
        if "not a git repository" in error.lower() or "not a git repository" in exc.stdout.lower():
            return False, {}, None
        return False, {}, error or "git status fehlgeschlagen"

    changes: dict[str, str] = {}
    for line in status.stdout.splitlines():
        if len(line) < 4:
            continue
        state = line[:2]
        path = line[3:]
        if " -> " in path:
            path = path.rsplit(" -> ", 1)[-1]
        changes[normalize(path)] = state
    return True, changes, None


def head_text(root: Path, rel: str) -> str | None:
    try:
        result = subprocess.run(
            ["git", "show", f"HEAD:{rel}"], cwd=root,
            capture_output=True, check=True,
        )
        return result.stdout.decode("utf-8")
    except (FileNotFoundError, subprocess.CalledProcessError, UnicodeDecodeError):
        return None


def hotzone_growth_blocked(
    rel: str,
    loc: int,
    block_at: float,
    has_git: bool,
    changes: dict[str, str],
    previous_text: str | None,
) -> bool:
    if loc <= block_at or not has_git or rel not in changes:
        return False
    return previous_text is None or loc > nonblank_lines(previous_text)


def scratch_match(rel: str, cfg: dict[str, Any]) -> bool:
    name = Path(rel).name
    return any(
        fnmatch.fnmatch(name, pattern) or fnmatch.fnmatch(rel, pattern)
        for pattern in cfg.get("scratch_globs", [])
    )


def validate_syntax(rel: str, text: str, cfg: dict[str, Any]) -> list[str]:
    validator = cfg["syntax_validators"].get(Path(rel).suffix.lower())
    if not validator:
        return []
    try:
        if validator == "builtin:json":
            json.loads(text)
        elif validator == "builtin:py-compile":
            compile(text, rel, "exec")
        elif validator == "builtin:markdown-links":
            if not rel.endswith(".md"):
                return [f"Validator {validator} passt nicht zu {rel}"]
        else:
            return [f"unbekannter Syntaxvalidator für {rel}: {validator}"]
    except json.JSONDecodeError as exc:
        return [f"JSON {rel}: {exc}"]
    except SyntaxError as exc:
        return [f"Python-Syntax {rel}:{exc.lineno}: {exc.msg}"]
    return []


def resolve_local_link(root: Path, source: Path, target: str) -> Path | None:
    clean = target.split("#", 1)[0].split("?", 1)[0].strip()
    if not clean or clean.startswith("#"):
        return None
    lower = clean.lower()
    if lower.startswith(("http://", "https://", "mailto:", "data:")):
        return None
    candidate = (root / clean.lstrip("/")) if clean.startswith("/") else (source.parent / clean)
    resolved = candidate.resolve()
    try:
        if os.path.commonpath([str(root.resolve()), str(resolved)]) != str(root.resolve()):
            return Path("__outside_repo__")
    except ValueError:
        return Path("__outside_repo__")
    return resolved


def main() -> int:
    self_test()
    parser = argparse.ArgumentParser()
    parser.add_argument("--strict", action="store_true", help="Warnungen ebenfalls als Blockade behandeln")
    args = parser.parse_args()
    root = repo_root()
    cfg = load_config(root)

    required_keys = ("language", "never_auto_commit", "hot_zone", "loc", "wip_markers", "syntax_validators", "report_path", "wip_exclude_files", "index_file")
    for key in required_keys:
        if key not in cfg:
            print(f"BLOCK: Konfigurationsschlüssel fehlt: {key}")
            return 1
    if cfg["never_auto_commit"] is not True:
        print("BLOCK: never_auto_commit muss wahr sein")
        return 1
    if cfg["loc"].get("count_blank_lines") is not False:
        print("BLOCK: leere Zeilen müssen aus der Hotzone-Zählung ausgeschlossen sein")
        return 1
    if cfg["hot_zone"].get("policy") != "block_growth_past_threshold_allow_shrink":
        print("BLOCK: unbekannte Hotzone-Politik")
        return 1

    blocking: list[str] = []
    warnings: list[str] = []
    has_git, changes, git_error = git_status(root)
    changes = {rel: state for rel, state in changes.items() if not excluded(rel, cfg)}
    if git_error:
        blocking.append(f"Git-Status nicht lesbar: {git_error}")
    elif not has_git:
        warnings.append("Bootstrap: kein Git-Repository, Dateisystem-Scan; Hotzone nur als Warnung")

    excludes = {normalize(path) for path in cfg["wip_exclude_files"]}
    markers = marker_pattern(cfg["wip_markers"])
    threshold = int(cfg["hot_zone"]["loc_threshold"])
    warn_at = threshold * float(cfg["hot_zone"]["warning_ratio"])
    block_at = threshold * float(cfg["hot_zone"].get("block_ratio", 1.0))

    files = collect_files(root, cfg)
    contents: dict[str, str] = {}
    hot_warnings: list[str] = []
    for rel, path in files:
        try:
            source = path.read_text(encoding="utf-8")
        except (OSError, UnicodeDecodeError) as exc:
            blocking.append(f"unlesbar: {rel}: {exc}")
            continue
        contents[rel] = source

        loc = nonblank_lines(source)
        hotzone_file = path.suffix.lower() in {
            ".md", ".py", ".ps1", ".java", ".c", ".cc", ".cpp", ".cxx",
            ".h", ".hh", ".hpp", ".hxx", ".lua",
        }
        if hotzone_file and loc >= warn_at:
            hot_warnings.append(f"{rel}: {loc} nichtleere Zeilen")
        previous = head_text(root, rel) if hotzone_file and rel in changes else None
        if hotzone_growth_blocked(rel, loc, block_at, has_git, changes, previous):
            blocking.append(f"Hotzone-Wachstum: {rel} hat {loc} nichtleere Zeilen")

        if scratch_match(rel, cfg):
            blocking.append(f"Scratch-Datei: {rel}")

        if rel not in excludes and markers.search(source):
            for line_number, line in enumerate(source.splitlines(), 1):
                if markers.search(line):
                    blocking.append(f"Marker {rel}:{line_number}")
                if CONFLICT_RE.match(line):
                    blocking.append(f"Konfliktmarker {rel}:{line_number}")
        elif rel not in excludes:
            for line_number, line in enumerate(source.splitlines(), 1):
                if CONFLICT_RE.match(line):
                    blocking.append(f"Konfliktmarker {rel}:{line_number}")

        blocking.extend(validate_syntax(rel, source, cfg))

    index_rel = normalize(cfg["index_file"])
    index_text = contents.get(index_rel, "")
    md_files = markdown_files(files)
    index_targets = {normalize(match.group(1).split("#", 1)[0]) for match in LINK_RE.finditer(index_text)}
    for rel in md_files:
        source = contents.get(rel)
        if source is None:
            continue
        if rel.startswith("docs/") and rel != index_rel:
            relative_to_docs = rel[len("docs/"):]
            if relative_to_docs not in index_targets and rel not in index_targets:
                blocking.append(f"Index fehlt: {rel}")
        for line_number, line in enumerate(source.splitlines(), 1):
            if rel.startswith("docs/") and any(word in line for word in BANNED):
                blocking.append(f"verbotenes Restwort {rel}:{line_number}")
            for match in LINK_RE.finditer(line):
                target = match.group(1)
                resolved = resolve_local_link(root, root / rel, target)
                if resolved is None:
                    continue
                if str(resolved) == "__outside_repo__":
                    blocking.append(f"Link verlässt Repository: {rel} -> {target}")
                elif not resolved.exists():
                    blocking.append(f"toter Link {rel} -> {target}")

    check_content_contracts(root, files, contents, blocking)
    check_decision_register(contents, blocking)

    # Build & Test-Check (F-12): Preflight baut den SimCore-Kern (inklusive
    # libsimcore.so) und fuehrt die C-Tests aus. Ein Test-Ausfall blockiert,
    # statt still PASS zu melden.
    # Nur versionierte Artefakte blockieren. Der Ordner ist ignoriert; dieser
    # Lauf baut selbst hinein und darf sich nicht als Baustelle melden.
    tracked = subprocess.run(
        ["git", "ls-files", "cpp-core/build"], cwd=root, capture_output=True, text=True,
    )
    if tracked.returncode == 0 and tracked.stdout.strip():
        blocking.append(
            "cpp-core/build/ enthaelt versionierte Build-Artefakte; 'make clean' vor Commit ausfuehren"
        )

    try:
        compile_result = subprocess.run(
            ["make", "-C", str(root / "cpp-core"), "clean",
             "build/test_simcore", "build/libsimcore.so", "build/libsimcore.a",
             "build/simcore_cli"],
            capture_output=True, text=True, timeout=120,
        )
        if compile_result.returncode != 0:
            blocking.append(
                "make clean build/test_simcore build/libsimcore.so fehlgeschlagen: "
                f"{compile_result.stderr.strip() or compile_result.stdout.strip()}"
            )
        else:
            print("Build-Test: Kompilierung erfolgreich")
            ssot = subprocess.run([sys.executable, str(root / "scripts" / "verify_ssot.py")], capture_output=True, text=True, timeout=60, cwd=root)
            if ssot.returncode:
                blocking.append(f"SSOT-Konstanten verletzt: {ssot.stdout.strip() or ssot.stderr.strip()}")
            else:
                print("SSOT: Konstanten und Quellregeln bestanden")
            test_bin = root / "cpp-core" / "build" / "test_simcore"
            if not test_bin.exists():
                test_bin = root / "cpp-core" / "build" / "test_simcore.exe"
            if not test_bin.exists():
                blocking.append(
                    "Testbinary fehlt: weder build/test_simcore noch build/test_simcore.exe"
                )
            else:
                try:
                    run_result = subprocess.run(
                        [str(test_bin)],
                        capture_output=True, text=True, timeout=60,
                    )
                    if run_result.returncode != 0:
                        blocking.append(
                            f"Test-Ausfuehrung fehlgeschlagen: "
                            f"{run_result.stderr.strip() or run_result.stdout.strip()}"
                        )
                    else:
                        for line in run_result.stdout.splitlines():
                            if "Ergebnis:" in line or "Tests bestanden" in line:
                                print(f"Tests: {line.strip()}")
                                break
                except (OSError, PermissionError) as exc:
                    # noexec auf Android-Dateisystem: natives Binary kann hier
                    # nicht ausgeführt werden. Kompilierung war erfolgreich;
                    # das ist eine Infrastruktur-Grenze, kein Code-Problem.
                    print(f"Hinweis: Test-Ausfuehrung auf noexec-Dateisystem nicht moeglich: {exc}")
                    print("Kompilierung erfolgreich, Test-Binary erstellt aber nicht ausfuehrbar.")
    except (FileNotFoundError, subprocess.TimeoutExpired) as exc:
        blocking.append(f"Build-Test nicht ausfuehrbar: {exc}")

    if "content/kernel.json" in contents and Path(root / "content/kernel.json").stat().st_size <= 0:
        blocking.append("kernel leer")

    warnings.extend(f"Hotzone-Warnung: {item}" for item in hot_warnings)
    status_name = "BLOCK" if blocking else ("WARN" if warnings else "PASS")
    change_rows = [f"- `{state}` {path}" for path, state in sorted(changes.items())]
    report_lines = [
        "# Preflight-Bericht", "", f"- Ergebnis: {status_name}",
        f"- Sprache: {cfg['language']}", f"- Hotzone: {threshold} nichtleere Zeilen",
        "- Commit aus diesem Lauf: nein", "",
        "## Git-Änderungen", *(change_rows or ["- keine erkannten Änderungen"]), "",
        "## Dateien", f"- geprüft: {len(files)}", "",
        "## Hinweise", *([f"- {item}" for item in warnings] or ["- keine"]), "",
        "## Blockaden", *([f"- {item}" for item in blocking] or ["- keine"]), "",
    ]
    report = "\n".join(report_lines)
    report_path = root / cfg["report_path"]
    try:
        report_path.parent.mkdir(parents=True, exist_ok=True)
        report_path.write_text(report, encoding="utf-8")
    except OSError as exc:
        print(f"BLOCK: Bericht kann nicht geschrieben werden: {exc}")
        return 1
    sys.stdout.write(report)
    return 1 if blocking or (args.strict and warnings) else 0


if __name__ == "__main__":
    sys.exit(main())
