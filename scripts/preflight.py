#!/usr/bin/env python3
"""Einzige Preflight-Implementierung. Prüft den Baum und schreibt einen Bericht."""
from __future__ import annotations

import argparse
import os
import re
import sys
from datetime import date
from pathlib import Path

# Kein Bytecode im Baum: die Erwartungsliste beschreibt den gebauten Stand, und
# ein zufaellig geschriebenes .pyc macht sie sonst nach jedem Skriptlauf alt.
os.environ.setdefault("PYTHONDONTWRITEBYTECODE", "1")
sys.dont_write_bytecode = True

from preflight_budget import (
    check_budget,
    check_hard_cap,
    empty_stats,
    record_stat,
    self_test as budget_self_test,
    summary_rows,
)
import warnings_model

from preflight_config import (
    load_config,
    load_limits,
    self_test as config_self_test,
    validate_config,
)
import gitquery
import kernel_capacity
import style_check
from preflight_build import run_build_checks
from preflight_commit_chain import self_test as chain_self_test
from preflight_contracts import BANNED, check_content_contracts, check_decision_register, self_test as contracts_self_test
from preflight_docids import check_doc_registry, check_new_comment_ids, self_test as docids_self_test
from preflight_docpaths import check_host_paths, self_test as docpaths_self_test
from preflight_evidence import run as evidence_check, self_test as evidence_self_test
from preflight_hooks import run as hooks_check, self_test as hooks_self_test
from preflight_owners import run as owners_check, self_test as owners_self_test
from preflight_pipeline import run as pipeline_check, self_test as pipeline_self_test
from preflight_run_evidence import run as run_evidence_check, self_test as run_evidence_self_test
from audit_pruefen import check as audit_check, self_test as audit_self_test
from preflight_verlauf import check as verlauf_check
from verlauf_selbsttest import self_test as verlauf_self_test
from preflight_werkbank import run as werkbank_check, self_test as werkbank_self_test
from preflight_files import (
    collect_files,
    excluded,
    markdown_files,
    normalize,
    scratch_match,
    self_test as files_self_test,
)
from preflight_git import git_status; from parity import check_contract as parity_gate; from golden import check_register as golden_gate
from preflight_loc import Measure, category_for, exception_for, measure_text, read_source, self_test as loc_self_test
from preflight_syntax import resolve_local_link, self_test as syntax_self_test, validate_syntax
from toolchain import self_test as toolchain_self_test

CONFLICT_RE = re.compile(r"^<{7}")
LINK_RE = re.compile(r"\[[^\]]*\]\(([^)]+)\)")
BUNDLE = "config/patches/"  # erzeugte Patchdateien, keine Quelle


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
    files_self_test()
    syntax_self_test()
    config_self_test()
    contracts_self_test()
    loc_self_test()
    budget_self_test()
    docids_self_test()
    docpaths_self_test()
    toolchain_self_test()
    hooks_self_test()
    werkbank_self_test()
    verlauf_self_test()
    audit_self_test()
    pipeline_self_test()
    run_evidence_self_test()
    chain_self_test()
    gitquery.self_test()
    evidence_self_test()
    owners_self_test()
    kernel_capacity.self_test()
    style_check.self_test()
    warnings_model.self_test()


def repo_root() -> Path:
    here = Path(__file__).resolve().parent.parent
    if (here / "config" / "preflight.json").exists():
        return here
    raise SystemExit("BLOCK: config/preflight.json fehlt")


def main() -> int:
    self_test()
    parser = argparse.ArgumentParser()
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
    budget_issues = validate_config(cfg["hot_zone"], cfg["hot_zone"].get("extensions", []))
    if budget_issues:
        for issue in budget_issues:
            print(f"BLOCK: {issue}")
        return 1
    blocking: list[str] = []
    warnings: list[str] = []
    limits_payload, limit_issues = load_limits(root, cfg)
    hard_cap = limits_payload["hard_cap"] if limits_payload else None
    limits = limits_payload["categories"] if limits_payload else {}
    baseline_files = limits_payload["files"] if limits_payload else {}
    blocking.extend(limit_issues)
    has_git, raw_changes, git_error = git_status(root)
    changes = {rel: state for rel, state in raw_changes.items() if not excluded(rel, cfg)}
    skipped = {rel: state for rel, state in raw_changes.items() if excluded(rel, cfg)}
    if git_error:
        blocking.append(f"Git-Status nicht lesbar: {git_error}")
    elif not has_git:
        warnings.append("Bootstrap: kein Git-Repository, Dateisystem-Scan; Hotzone nur als Warnung")

    excludes = {normalize(path) for path in cfg["wip_exclude_files"]}
    markers = marker_pattern(cfg["wip_markers"])
    hot_zone = cfg["hot_zone"]
    extensions = {suffix.lower() for suffix in hot_zone["extensions"]}
    categories = hot_zone["categories"]
    exceptions = hot_zone.get("exceptions", [])
    stats = empty_stats(categories)
    today = date.today()

    files = collect_files(root, cfg)
    contents: dict[str, str] = {}
    budget_notes: list[str] = []
    for rel, path in files:
        try:
            source = read_source(path)
        except ValueError as exc:
            blocking.append(f"{rel}: {exc}")
            continue
        contents[rel] = source

        if path.suffix.lower() in extensions:
            try:
                measure = measure_text(rel, source)
            except ValueError as exc:
                blocking.append(f"LOC-Scanner: {rel}: {exc}")
                measure = None
            if measure is not None:
                if hard_cap is not None:
                    blocking.extend(check_hard_cap(rel, measure, hard_cap))
                category = category_for(rel, categories)
                if category is None:
                    blocking.append(f"Keine LOC-Kategorie für {rel}")
                else:
                    record_stat(stats, category, measure)
                    if limits_payload is not None:
                        baseline = baseline_files.get(rel)
                        previous_measure = Measure(
                            baseline["code"], baseline["comments"], baseline["nonblank"]
                        ) if baseline else None
                        blocks, notes = check_budget(
                            rel, measure, category, exception_for(rel, exceptions),
                            hot_zone, previous_measure, today, limits[category["id"]],
                        )
                        blocking.extend(blocks)
                        budget_notes.extend(notes)

        if scratch_match(rel, cfg):
            blocking.append(f"Scratch-Datei: {rel}")

        # Das Buendel ist erzeugt: es zitiert Quelltext und traegt dessen Marker
        # mit. Geprueft wird die Quelle, nicht ihre Kopie im Patch; der
        # Konfliktmarker-Test gilt trotzdem.
        wip = rel not in excludes and not rel.startswith(BUNDLE) and markers.search(source)
        if wip:
            for line_number, line in enumerate(source.splitlines(), 1):
                if markers.search(line):
                    blocking.append(f"Marker {rel}:{line_number}")
                if CONFLICT_RE.match(line):
                    blocking.append(f"Konfliktmarker {rel}:{line_number}")
        else:
            for line_number, line in enumerate(source.splitlines(), 1):
                if CONFLICT_RE.match(line):
                    blocking.append(f"Konfliktmarker {rel}:{line_number}")

        blocking.extend(validate_syntax(rel, source, cfg))

    hotzone_paths = {rel for rel, path in files if path.suffix.lower() in extensions}
    for path in sorted({normalize(item["path"]) for item in exceptions} - hotzone_paths):
        blocking.append(f"Ausnahme zeigt auf keine Hotzone-Datei: {path}")
    for category in categories:
        if stats.get(category["id"], {}).get("files", 0) == 0:
            budget_notes.append(f"Kategorie {category['label']}: keine Dateien (inaktiv)")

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
    check_doc_registry(contents, blocking)
    check_new_comment_ids(root, contents, blocking)
    check_host_paths(root, contents, blocking)
    style_check.run(blocking)
    hooks_check(root, blocking)
    werkbank_check(root, blocking)
    verlauf_check(root, blocking)
    audit_check(root, blocking)
    owners_check(root, contents, blocking)
    pipeline_check(root, contents, blocking)
    run_evidence_check(root, blocking, raw_changes)
    evidence_check(root, blocking, changes, budget_notes)

    build_summary = run_build_checks(root, blocking); parity_gate(root, blocking, budget_notes); golden_gate(root, blocking)

    if "content/kernel.json" in contents and Path(root / "content/kernel.json").stat().st_size <= 0:
        blocking.append("kernel leer")

    blocking.extend(warnings_model.validate(root))
    open_warns, released, expired = warnings_model.split(root, warnings)
    blocking.extend(expired); warnings = open_warns
    status_name = warnings_model.status(blocking, open_warns, released)
    change_rows = [f"- `{state}` {path}" for path, state in sorted(changes.items())]
    excluded_rows = [f"- `{state}` {path}" for path, state in sorted(skipped.items())]
    report_lines = [
        "# Preflight-Bericht", "", f"- Ergebnis: {status_name}",
        f"- Sprache: {cfg['language']}",
        f"- Harte Obergrenze: {hard_cap if hard_cap is not None else 'nicht verfügbar'} nichtleere Zeilen",
        "- Primärmetrik: Code-Zeilen je Kategorie; Kommentarzeilen separat",
        f"- Kategorie-Limits: {'berechnet und aktiv' if limits_payload is not None else 'nicht verfügbar'}",
        f"- Grenzquelle: {hot_zone.get('limits_file', 'config/loc-limits.json')}",
        "- Commit aus diesem Lauf: nein", "",
        "## Git-Änderungen", *(change_rows or ["- keine erkannten Änderungen"]), "",
        "## Ausgeschlossene Änderungen", *(excluded_rows or ["- keine"]), "",
        "## Dateien", f"- geprüft: {len(files)}", "",
        "## Tests",
        *([f"- {z}" for z in build_summary.splitlines() if z.strip()] if build_summary.strip() else ["- keine Testsumme gemeldet"]),
        "",
        "## Hotzone-Budgets", *summary_rows(stats, limits), "",
        "## Budget-Hinweise", *([f"- {item}" for item in budget_notes] or ["- keine"]), "",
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
    return 1 if blocking or warnings else 0


if __name__ == "__main__":
    sys.exit(main())
