#!/usr/bin/env python3
"""LOC-Budgets: Konfiguration, Kategorien, Ausnahmen und Bewertung."""
from __future__ import annotations

import sys
from datetime import date
from typing import Any

from preflight_loc import Measure


def _iso(value: str) -> date:
    return date.fromisoformat(value)


def check_hard_cap(rel: str, measure: Measure, hard_cap: int) -> list[str]:
    if measure.nonblank <= hard_cap:
        return []
    return [f"Harte Obergrenze: {rel} hat {measure.nonblank} nichtleere Zeilen (max {hard_cap})"]


def check_budget(
    rel: str,
    measure: Measure,
    category: dict[str, Any],
    exception: dict[str, Any] | None,
    hot_zone: dict[str, Any],
    previous: Measure | None,
    today: date,
    limits: dict[str, Any],
) -> tuple[list[str], list[str]]:
    blocks: list[str] = []
    notes: list[str] = []
    if exception is not None:
        try:
            expired = _iso(str(exception["expires"])) < today
        except ValueError:
            expired = True
        if expired:
            blocks.append(
                f"Ausnahme abgelaufen: {rel} (Owner {exception['owner']}, Ablauf {exception['expires']})"
            )
        else:
            notes.append(f"Ausnahme aktiv: {rel} (Owner {exception['owner']}, bis {exception['expires']})")
    limit = int(limits["hard"])
    hot = int(limits["hot"])
    comment_limit = int(limits["comment_hard"])
    comment_hot = int(limits["comment_hot"])
    if exception is not None:
        if "limit" in exception:
            limit = int(exception["limit"])
            hot = limit
        if "comment_limit" in exception:
            comment_limit = int(exception["comment_limit"])
            comment_hot = comment_limit
    metric = category["metric"]
    value = measure.code if metric == "code" else measure.nonblank
    previous_value = (previous.code if metric == "code" else previous.nonblank) if previous else None
    label = "Code-Zeilen" if metric == "code" else "nichtleere Zeilen"
    shrink = bool(hot_zone.get("allow_shrink")) and previous_value is not None and value < previous_value
    if value > limit:
        if shrink:
            notes.append(f"{rel}: {value} {label} über hart {limit}, aber geschrumpft")
        else:
            blocks.append(f"Harte Grenze {category['label']}: {rel} hat {value} {label} (hart {limit})")
    elif value > hot:
        if previous_value is None:
            blocks.append(
                f"Hotzone {category['label']}: neue Datei {rel} startet mit {value} {label} "
                f"(hot {hot}, hart {limit})"
            )
        elif value > previous_value:
            blocks.append(
                f"Hotzone {category['label']}: {rel} wächst von {previous_value} auf {value} {label} "
                f"(hot {hot}, hart {limit})"
            )
        else:
            notes.append(f"Hotzone {category['label']}: {rel} bei {value} {label} (hot {hot}, hart {limit})")

    previous_comments = previous.comments if previous else None
    comment_shrink = (
        bool(hot_zone.get("allow_shrink"))
        and previous_comments is not None
        and measure.comments < previous_comments
    )
    if measure.comments > comment_limit:
        if comment_shrink:
            notes.append(
                f"{rel}: {measure.comments} Kommentarzeilen über hart {comment_limit}, aber geschrumpft"
            )
        else:
            blocks.append(
                f"Kommentar-Grenze {category['label']}: {rel} hat {measure.comments} "
                f"Kommentarzeilen (hart {comment_limit})"
            )
    elif measure.comments > comment_hot:
        if previous_comments is None:
            blocks.append(
                f"Kommentar-Hotzone {category['label']}: neue Datei {rel} startet mit "
                f"{measure.comments} Zeilen (hot {comment_hot}, hart {comment_limit})"
            )
        elif measure.comments > previous_comments:
            blocks.append(
                f"Kommentar-Hotzone {category['label']}: {rel} wächst von {previous_comments} "
                f"auf {measure.comments} Zeilen (hot {comment_hot}, hart {comment_limit})"
            )
        else:
            notes.append(
                f"Kommentar-Hotzone {category['label']}: {rel} bei {measure.comments} Zeilen "
                f"(hot {comment_hot}, hart {comment_limit})"
            )
    return blocks, notes


def empty_stats(categories: list[dict[str, Any]]) -> dict[str, dict[str, Any]]:
    return {
        category["id"]: {
            "category": category,
            "files": 0,
            "min_code": None,
            "max_code": 0,
            "min_comments": None,
            "max_comments": 0,
            "min_nonblank": None,
            "max_nonblank": 0,
        }
        for category in categories
    }


def record_stat(stats: dict[str, dict[str, Any]], category: dict[str, Any], measure: Measure) -> None:
    row = stats[category["id"]]
    row["files"] += 1
    row["min_code"] = measure.code if row["min_code"] is None else min(row["min_code"], measure.code)
    row["max_code"] = max(row["max_code"], measure.code)
    row["min_comments"] = (
        measure.comments if row["min_comments"] is None else min(row["min_comments"], measure.comments)
    )
    row["max_comments"] = max(row["max_comments"], measure.comments)
    row["min_nonblank"] = (
        measure.nonblank if row["min_nonblank"] is None else min(row["min_nonblank"], measure.nonblank)
    )
    row["max_nonblank"] = max(row["max_nonblank"], measure.nonblank)


def summary_rows(
    stats: dict[str, dict[str, Any]],
    limits: dict[str, dict[str, Any]] | None = None,
) -> list[str]:
    rows = [
        "| Kategorie | Owner | Metrik | Dateien | min | max | hart | hotzone | "
        "Kommentar min | Kommentar max | Kommentar hart | Kommentar hotzone |",
        "|---|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|",
    ]
    for row in stats.values():
        category = row["category"]
        metric = "Code" if category["metric"] == "code" else "Zeilen"
        value_min = row["min_code"] if category["metric"] == "code" else row["min_nonblank"]
        value_max = row["max_code"] if category["metric"] == "code" else row["max_nonblank"]
        limit = (limits or {}).get(category["id"], {})
        hard = limit.get("hard", category["limit"])
        hot = limit.get("hot", hard)
        comment_hard = limit.get("comment_hard", category["comment_limit"])
        comment_hot = limit.get("comment_hot", comment_hard)
        rows.append(
            f"| {category['label']} | {category['owner']} | {metric} | {row['files']} | "
            f"{0 if value_min is None else value_min} | {value_max} | {hard} | {hot} | "
            f"{0 if row['min_comments'] is None else row['min_comments']} | {row['max_comments']} | "
            f"{comment_hard} | {comment_hot} |"
        )
    return rows


def self_test() -> None:
    category = {"id": "core", "label": "Kern", "metric": "code", "limit": 100, "comment_limit": 10}
    hot_zone = {"warning_ratio": 0.85, "comment_warning_ratio": 0.95, "allow_shrink": True}
    limits = {"hard": 100, "hot": 85, "comment_hard": 10, "comment_hot": 9}
    today = date(2026, 11, 29)
    assert check_hard_cap("a.c", Measure(1, 0, 500), 500) == []
    assert check_hard_cap("a.c", Measure(1, 0, 501), 500)
    blocks, notes = check_budget(
        "a.c", Measure(101, 0, 101), category, None, hot_zone, None, today, limits=limits
    )
    assert blocks and not notes
    blocks, notes = check_budget(
        "a.c", Measure(90, 0, 90), category, None, hot_zone, None, today, limits=limits
    )
    assert blocks and not notes
    blocks, notes = check_budget(
        "a.c", Measure(90, 0, 90), category, None, hot_zone, Measure(89, 0, 89), today, limits=limits
    )
    assert blocks and not notes
    blocks, notes = check_budget(
        "a.c", Measure(90, 0, 90), category, None, hot_zone, Measure(90, 0, 90), today, limits=limits
    )
    assert not blocks and notes
    blocks, notes = check_budget(
        "a.c", Measure(80, 0, 80), category, None, hot_zone, None, today, limits=limits
    )
    assert not blocks and not notes
    blocks, _notes = check_budget(
        "a.c", Measure(0, 11, 11), category, None, hot_zone, None, today, limits=limits
    )
    assert blocks
    blocks, notes = check_budget(
        "a.c", Measure(101, 0, 101), category, None, hot_zone, Measure(120, 0, 120), today, limits=limits
    )
    assert not blocks and notes
    active = {"path": "a.c", "owner": "Kernel", "reason": "Test", "expires": "2027-01-01", "limit": 500}
    blocks, notes = check_budget(
        "a.c", Measure(101, 0, 101), category, active, hot_zone, None, today, limits=limits
    )
    assert not blocks and notes
    narrowed = {"path": "a.c", "owner": "Kernel", "reason": "Test", "expires": "2027-01-01", "limit": 90}
    blocks, notes = check_budget(
        "a.c", Measure(101, 0, 101), category, narrowed, hot_zone, Measure(120, 0, 120), today, limits=limits
    )
    assert not blocks and any("geschrumpft" in note for note in notes)
    blocks, notes = check_budget(
        "a.c", Measure(101, 0, 101), category, narrowed, hot_zone, Measure(101, 0, 101), today, limits=limits
    )
    assert blocks and not any("geschrumpft" in note for note in notes)
    narrowed_comments = {**narrowed, "comment_limit": 2}
    blocks, notes = check_budget(
        "a.c", Measure(50, 3, 50), category, narrowed_comments, hot_zone, Measure(50, 5, 50), today, limits=limits
    )
    assert not blocks and any("Kommentarzeilen" in note and "geschrumpft" in note for note in notes)
    blocks, notes = check_budget(
        "a.c", Measure(50, 3, 50), category, narrowed_comments, hot_zone, Measure(50, 3, 50), today, limits=limits
    )
    assert blocks and not any("geschrumpft" in note for note in notes)
    expired = {"path": "a.c", "owner": "Kernel", "reason": "Test", "expires": "2026-01-01", "limit": 500}
    blocks, notes = check_budget(
        "a.c", Measure(101, 0, 101), category, expired, hot_zone, None, today, limits=limits
    )
    assert blocks and not notes
    print("preflight_budget: Selbsttest bestanden")


if __name__ == "__main__":
    if "--self-test" in sys.argv:
        self_test()
        raise SystemExit(0)
    print("Aufruf: python scripts/preflight_budget.py --self-test")
    raise SystemExit(2)
