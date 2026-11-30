#!/usr/bin/env python3
"""Berechnet harte Grenzen und Hotzones aus den gemessenen Dateiwerten.

Die Werte werden als `config/loc-limits.json` eingefroren. Preflight liest
diese Datei; eine normale Codeänderung verschiebt die Grenze nicht. Nur ein
bewusster Lauf dieses Skripts kalibriert neu.
"""
from __future__ import annotations

import json
import math
import sys
from datetime import date
from pathlib import Path

from preflight_config import load_config, validate_config
from preflight_files import collect_hotzone_files
from preflight_loc import Measure, category_for, measure_text, read_source

ROOT = Path(__file__).resolve().parent.parent
DEFAULT_HARD_CAP = 500


def read_hard_cap(path: Path) -> int:
    if not path.exists():
        return DEFAULT_HARD_CAP
    try:
        payload = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        raise ValueError(f"Grenzdatei unlesbar: {exc}") from exc
    value = payload.get("hard_cap") if isinstance(payload, dict) else None
    if not isinstance(value, int) or value <= 0:
        raise ValueError("Grenzdatei ohne gültiges hard_cap")
    return value


def calculate_limits(
    selected: list[Measure],
    category: dict,
    value_ratio: float,
    comment_ratio: float,
) -> dict:
    metric = category["metric"]
    values = [measure.code if metric == "code" else measure.nonblank for measure in selected]
    comments = [measure.comments for measure in selected]
    if selected:
        value_min = min(values)
        value_max = max(values)
        value_hard = value_max
        if isinstance(category.get("cap"), int):
            value_hard = min(value_hard, category["cap"])
        value_hot = min(value_hard, math.ceil(value_min + (value_max - value_min) * value_ratio))
        comment_min = min(comments)
        comment_max = max(comments)
        comment_hard = comment_max
        if isinstance(category.get("comment_cap"), int):
            comment_hard = min(comment_hard, category["comment_cap"])
        comment_hot = min(comment_hard, math.ceil(comment_min + (comment_max - comment_min) * comment_ratio))
    else:
        value_min = value_max = 0
        value_hard = int(category.get("cap", category["limit"]))
        value_hot = value_hard
        comment_min = comment_max = 0
        comment_hard = int(category.get("comment_cap", category["comment_limit"]))
        comment_hot = comment_hard
    return {
        "metric": metric,
        "files": len(selected),
        "min": value_min,
        "max": value_max,
        "hard": value_hard,
        "hot": value_hot,
        "comment_min": comment_min,
        "comment_max": comment_max,
        "comment_hard": comment_hard,
        "comment_hot": comment_hot,
    }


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
    target = ROOT / hot_zone.get("limits_file", "config/loc-limits.json")
    try:
        hard_cap = read_hard_cap(target)
    except ValueError as exc:
        print(f"BLOCK: {exc}")
        return 1
    value_ratio = float(hot_zone["warning_ratio"])
    comment_ratio = float(hot_zone["comment_warning_ratio"])

    rows: list[tuple[str, dict, Measure]] = []
    blocked: list[str] = []
    for rel, path in collect_hotzone_files(ROOT, hot_zone, set(config.get("loc", {}).get("exclude_directories", []))):
        try:
            measure = measure_text(rel, read_source(path))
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

    limits: dict[str, dict] = {}
    for category in categories:
        selected = [measure for _rel, cat, measure in rows if cat["id"] == category["id"]]
        row = calculate_limits(selected, category, value_ratio, comment_ratio)
        if isinstance(category.get("cap"), int) and category["cap"] > hard_cap:
            blocked.append(f"{category['label']}: cap über {hard_cap}")
        if isinstance(category.get("comment_cap"), int) and category["comment_cap"] > hard_cap:
            blocked.append(f"{category['label']}: comment_cap über {hard_cap}")
        if row["hard"] > hard_cap or row["comment_hard"] > hard_cap:
            blocked.append(f"{category['label']}: berechnete Grenze über {hard_cap}")
        if row["max"] > row["hard"] or row["comment_max"] > row["comment_hard"]:
            blocked.append(f"{category['label']}: gemessener Wert über Cap")
        limits[category["id"]] = row

    files = {
        rel: {"code": measure.code, "comments": measure.comments, "nonblank": measure.nonblank}
        for rel, _category, measure in rows
    }
    output = {
        "generated": date.today().isoformat(),
        "source": "config/preflight.json, hard_cap und gemessene Hotzone",
        "hard_cap": hard_cap,
        "value_ratio": value_ratio,
        "comment_ratio": comment_ratio,
        "categories": limits,
        "files": files,
    }
    if not blocked:
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_text(json.dumps(output, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")

    print(f"LOC-Limits: {target.relative_to(ROOT).as_posix()}")
    print("| Kategorie | Dateien | min | max | hart | hotzone | Kommentar min | Kommentar max | Kommentar hart | Kommentar hotzone |")
    print("|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|")
    for category in categories:
        row = limits[category["id"]]
        print(
            f"| {category['label']} | {row['files']} | {row['min']} | {row['max']} | {row['hard']} | "
            f"{row['hot']} | {row['comment_min']} | {row['comment_max']} | {row['comment_hard']} | {row['comment_hot']} |"
        )
    for item in blocked:
        print(f"BLOCK: {item}")
    return 1 if blocked else 0


def self_test() -> None:
    category = {"id": "core", "label": "Kern", "metric": "code", "limit": 100, "comment_limit": 10}
    selected = [Measure(10, 2, 12), Measure(20, 5, 25)]
    row = calculate_limits(selected, category, 0.85, 0.95)
    assert row["min"] == 10 and row["max"] == 20 and row["hard"] == 20
    assert row["hot"] == 19
    assert row["comment_min"] == 2 and row["comment_max"] == 5 and row["comment_hard"] == 5
    assert row["comment_hot"] == 5
    capped = {**category, "cap": 15, "comment_cap": 3}
    capped_row = calculate_limits(selected, capped, 0.85, 0.95)
    assert capped_row["max"] == 20 and capped_row["hard"] == 15 and capped_row["hot"] == 15
    assert capped_row["comment_max"] == 5 and capped_row["comment_hard"] == 3 and capped_row["comment_hot"] == 3
    empty = calculate_limits([], category, 0.85, 0.95)
    assert empty["hard"] == 100 and empty["hot"] == 100
    assert empty["comment_hard"] == 10 and empty["comment_hot"] == 10
    docs = {"id": "docs", "label": "Doku", "metric": "lines", "limit": 500, "comment_limit": 0}
    line_row = calculate_limits([Measure(40, 0, 50)], docs, 0.85, 0.95)
    assert line_row["max"] == 50 and line_row["hard"] == 50 and line_row["hot"] == 50
    print("loc_limits: Selbsttest bestanden")


if __name__ == "__main__":
    if "--self-test" in sys.argv:
        self_test()
        raise SystemExit(0)
    raise SystemExit(main())
