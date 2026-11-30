#!/usr/bin/env python3
"""LOC-Baseline: Code, Kommentar und Kommentaranteil je Hotzone-Datei.

Die harten Grenzen, Hotzones und die globale Obergrenze stehen berechnet in
`config/loc-limits.json`. Unlesbare Dateien und Dateien ohne Kategorie
blockieren den Lauf.
"""
from __future__ import annotations

import sys
from datetime import date
from pathlib import Path

from preflight_config import load_config, load_limits, validate_config
from preflight_files import collect_hotzone_files
from preflight_loc import category_for, measure_text, read_source

ROOT = Path(__file__).resolve().parent.parent
OUTPUT = ROOT / "artifacts" / "loc-baseline.md"


def _pct(comments: int, nonblank: int) -> str:
    value = comments / nonblank * 100 if nonblank else 0
    return f"{value:.1f}".replace(".", ",") + " %"


def main() -> int:
    try:
        config = load_config(ROOT)
    except SystemExit as exc:
        print(exc)
        return 1
    hot_zone = config.get("hot_zone") if isinstance(config, dict) else None
    if not isinstance(hot_zone, dict):
        print("BLOCK: hot_zone muss ein Objekt sein")
        return 1
    issues = validate_config(hot_zone, hot_zone.get("extensions", []))
    if issues:
        for issue in issues:
            print(f"BLOCK: {issue}")
        return 1
    categories = hot_zone["categories"]
    limits_payload, limit_issues = load_limits(ROOT, config)
    if limits_payload is None:
        for issue in limit_issues:
            print(f"BLOCK: {issue}")
        return 1
    limits = limits_payload["categories"]
    hard_cap = limits_payload["hard_cap"]
    enforced = bool(hot_zone.get("enforce_limits", True))
    limits_path = ROOT / str(hot_zone.get("limits_file", "config/loc-limits.json"))
    blocked: list[str] = []
    rows: list[tuple[str, dict, object]] = []
    for rel, path in collect_hotzone_files(ROOT, hot_zone, set(config.get("loc", {}).get("exclude_directories", []))):
        try:
            source = read_source(path)
            measure = measure_text(rel, source)
        except ValueError as exc:
            blocked.append(f"{rel}: {exc}")
            continue
        category = category_for(rel, categories)
        if category is None:
            blocked.append(f"{rel}: keine LOC-Kategorie")
            continue
        if measure.nonblank > hard_cap:
            blocked.append(f"{rel}: {measure.nonblank} nichtleere Zeilen über der harten Grenze {hard_cap}")
        rows.append((rel, category, measure))

    lines = [
        "# LOC-Baseline",
        "",
        f"- Stand: {date.today().isoformat()}",
        f"- Hotzone-Dateien: {len(rows)}",
        f"- Harte Obergrenze: {hard_cap} nichtleere Zeilen (aktiv)",
        f"- Kategorie-Limits: {'berechnet und aktiv' if enforced else 'nicht aktiv'}",
        f"- Grenzquelle: {limits_path.relative_to(ROOT).as_posix()}",
        "- Primärmetrik: Code-Zeilen ohne Kommentare; Kommentarzeilen separat",
        "",
        "## Kategorien",
        "",
        "| Kategorie | Owner | Dateien | Primär gesamt | Kommentar gesamt | Kommentaranteil | min | max | hart | hotzone | Kommentar min | Kommentar max | Kommentar hart | Kommentar hotzone |",
        "|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|",
    ]
    total_code = total_comments = total_nonblank = 0
    for category in categories:
        selected = [(rel, measure) for rel, cat, measure in rows if cat["id"] == category["id"]]
        code = sum(measure.code for _rel, measure in selected)
        comments = sum(measure.comments for _rel, measure in selected)
        nonblank = sum(measure.nonblank for _rel, measure in selected)
        total_code += code
        total_comments += comments
        total_nonblank += nonblank
        limit = limits.get(category["id"], {})
        values = [measure.code if category["metric"] == "code" else measure.nonblank for _rel, measure in selected]
        comment_values = [measure.comments for _rel, measure in selected]
        hard = limit.get("hard", category["limit"])
        hot = limit.get("hot", hard)
        comment_hard = limit.get("comment_hard", category["comment_limit"])
        comment_hot = limit.get("comment_hot", comment_hard)
        lines.append(
            f"| {category['label']} | {category['owner']} | {len(selected)} | {code} | {comments} | "
            f"{_pct(comments, nonblank)} | {min(values, default=0)} | {max(values, default=0)} | "
            f"{hard} | {hot} | {min(comment_values, default=0)} | {max(comment_values, default=0)} | "
            f"{comment_hard} | {comment_hot} |"
        )
    lines.extend(
        [
            "",
            f"Gesamt: **{total_code} Primärzeilen** (Code bzw. Doku), **{total_comments} Kommentarzeilen** "
            f"({_pct(total_comments, total_nonblank)} von {total_nonblank} nichtleeren Zeilen).",
            "",
            "## Dateien",
            "",
            "| Datei | Kategorie | Metrik | Code | Kommentar | Nichtleer | Kommentaranteil | hart | hotzone | Abweichung |",
            "|---|---|---|---:|---:|---:|---:|---:|---:|---:|",
        ]
    )
    for category in categories:
        selected = sorted(
            [(rel, measure) for rel, cat, measure in rows if cat["id"] == category["id"]],
            key=lambda item: (-item[1].code, item[0]),
        )
        for rel, measure in selected:
            value = measure.code if category["metric"] == "code" else measure.nonblank
            metric = "Code" if category["metric"] == "code" else "Zeilen"
            limit = limits.get(category["id"], {})
            hard = limit.get("hard", category["limit"])
            hot = limit.get("hot", hard)
            if value > hard:
                blocked.append(f"{rel}: {value} über hart {hard}")
            comment_hard = limit.get("comment_hard", category["comment_limit"])
            if measure.comments > comment_hard:
                blocked.append(f"{rel}: {measure.comments} Kommentarzeilen über hart {comment_hard}")
            delta = value - hard
            lines.append(
                f"| {rel} | {category['label']} | {metric} | {measure.code} | {measure.comments} | "
                f"{measure.nonblank} | {_pct(measure.comments, measure.nonblank)} | {hard} | "
                f"{'ja' if value > hot else 'nein'} | {delta:+d} |"
            )
    lines.extend(["", "## Blockaden", ""])
    if blocked:
        lines.extend(f"- {item}" for item in blocked)
    else:
        lines.append("- keine")
    OUTPUT.parent.mkdir(parents=True, exist_ok=True)
    OUTPUT.write_text("\n".join(lines) + "\n", encoding="utf-8")
    print(f"LOC-Baseline: {OUTPUT.relative_to(ROOT).as_posix()}")
    print(f"Dateien: {len(rows)}; Code: {total_code}; Kommentar: {total_comments} ({_pct(total_comments, total_nonblank)})")
    for item in blocked:
        print(f"BLOCK: {item}")
    return 1 if blocked else 0


if __name__ == "__main__":
    sys.exit(main())
