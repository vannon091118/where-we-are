#!/usr/bin/env python3
"""Preflight-Konfiguration und eingefrorene LOC-Grenzen lesen und prüfen."""
from __future__ import annotations

import json
import tempfile
from datetime import date
from pathlib import Path
from typing import Any

from preflight_loc import SUPPORTED_SUFFIXES


def load_config(root: Path) -> dict[str, Any]:
    path = root / "config" / "preflight.json"
    try:
        return json.loads(path.read_text(encoding="utf-8"))
    except (OSError, UnicodeDecodeError, json.JSONDecodeError) as exc:
        raise SystemExit(f"BLOCK: Preflight-Konfiguration unlesbar: {exc}") from exc


def load_validated_config(root: Path) -> tuple[dict[str, Any], dict[str, Any], list[str]]:
    config = load_config(root)
    hot_zone = config.get("hot_zone") if isinstance(config, dict) else None
    if not isinstance(hot_zone, dict):
        return config, {}, ["hot_zone muss ein Objekt sein"]
    return config, hot_zone, validate_config(hot_zone, hot_zone.get("extensions", []))


def load_limits(root: Path, cfg: dict[str, Any]) -> tuple[dict[str, Any] | None, list[str]]:
    rel = str(cfg["hot_zone"].get("limits_file", "config/loc-limits.json"))
    path = root / rel
    try:
        payload = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, UnicodeDecodeError, json.JSONDecodeError) as exc:
        return None, [f"Grenzdatei fehlt oder ist unlesbar: {rel} ({exc}); python scripts/loc_limits.py ausführen"]
    raw = payload.get("categories")
    if not isinstance(raw, dict):
        return None, [f"Grenzdatei ohne Kategorien: {rel}"]
    configured = {str(item["id"]): item for item in cfg["hot_zone"]["categories"]}
    issues: list[str] = []
    hard_cap = payload.get("hard_cap")
    if not isinstance(hard_cap, int) or hard_cap <= 0:
        issues.append(f"Grenzdatei {rel}: hard_cap muss eine positive Ganzzahl sein")
        hard_cap = None
    if set(raw) != set(configured):
        issues.append(f"Grenzdatei {rel}: Kategorien passen nicht zur Konfiguration")
    for cid, category in configured.items():
        row = raw.get(cid)
        if not isinstance(row, dict):
            issues.append(f"Grenzdatei {rel}: Kategorie fehlt: {cid}")
            continue
        if row.get("metric") != category["metric"]:
            issues.append(f"Grenzdatei {rel}: Metrik falsch für {cid}")
        for key in ("hard", "hot", "comment_hard", "comment_hot"):
            value = row.get(key)
            if not isinstance(value, int) or value < 0:
                issues.append(f"Grenzdatei {rel}: {cid}.{key} muss >= 0 sein")
        for hard_key, hot_key in (("hard", "hot"), ("comment_hard", "comment_hot")):
            hard = row.get(hard_key)
            hot = row.get(hot_key)
            if isinstance(hard, int) and isinstance(hot, int) and hot > hard:
                issues.append(f"Grenzdatei {rel}: {cid}.{hot_key} über {hard_key}")
            if isinstance(hard, int) and isinstance(hard_cap, int) and hard > hard_cap:
                issues.append(f"Grenzdatei {rel}: {cid}.{hard_key} über hard_cap {hard_cap}")
    files = payload.get("files")
    if not isinstance(files, dict):
        issues.append(f"Grenzdatei {rel}: Dateibaseline fehlt")
    elif not files:
        issues.append(f"Grenzdatei {rel}: Dateibaseline ist leer")
    else:
        for file_rel, values in files.items():
            if not isinstance(file_rel, str) or not file_rel:
                issues.append(f"Grenzdatei {rel}: leerer Dateipfad")
            elif not isinstance(values, dict) or not all(
                isinstance(values.get(key), int) and values[key] >= 0
                for key in ("code", "comments", "nonblank")
            ):
                issues.append(f"Grenzdatei {rel}: Messwerte fehlen für {file_rel}")
            elif isinstance(hard_cap, int) and values["nonblank"] > hard_cap:
                issues.append(f"Grenzdatei {rel}: {file_rel} über hard_cap {hard_cap}")
    for cid, category in configured.items():
        for key in ("cap", "comment_cap"):
            value = category.get(key)
            if isinstance(value, int) and isinstance(hard_cap, int) and value > hard_cap:
                issues.append(f"Hotzone-Kategorie {cid}: {key} über hard_cap {hard_cap}")
    for exception in cfg["hot_zone"].get("exceptions", []):
        value = exception.get("limit")
        if isinstance(value, int) and isinstance(hard_cap, int) and value > hard_cap:
            issues.append(f"Hotzone-Ausnahme {exception.get('path', '?')}: limit über hard_cap {hard_cap}")
    if issues:
        return None, issues
    return payload, []


def validate_config(hot_zone: dict[str, Any], extensions: list[str]) -> list[str]:
    if not isinstance(hot_zone, dict):
        return ["hot_zone muss ein Objekt sein"]
    issues: list[str] = []
    for key in ("warning_ratio", "comment_warning_ratio"):
        value = hot_zone.get(key)
        if not isinstance(value, (int, float)) or not 0 < float(value) <= 1:
            issues.append(f"hot_zone.{key} muss zwischen 0 und 1 liegen")
    if not isinstance(hot_zone.get("allow_shrink"), bool):
        issues.append("hot_zone.allow_shrink muss wahr oder falsch sein")
    if hot_zone.get("enforce_limits") is not True:
        issues.append("hot_zone.enforce_limits muss aktiv sein")
    limits_file = hot_zone.get("limits_file")
    if not isinstance(limits_file, str) or not limits_file.strip():
        issues.append("hot_zone.limits_file fehlt")

    categories = hot_zone.get("categories")
    if not isinstance(categories, list) or not categories:
        issues.append("hot_zone.categories muss eine nichtleere Liste sein")
        categories = []
    seen_ids: set[str] = set()
    required = ("id", "label", "owner", "purpose", "include", "metric", "limit", "comment_limit")
    for category in categories:
        if not isinstance(category, dict):
            issues.append("Hotzone-Kategorie muss ein Objekt sein")
            continue
        missing = [key for key in required if key not in category]
        if missing:
            issues.append(f"Hotzone-Kategorie ohne Pflichtfeld: {', '.join(missing)}")
            continue
        cid = str(category["id"])
        if cid in seen_ids:
            issues.append(f"Hotzone-Kategorie doppelt: {cid}")
        seen_ids.add(cid)
        if category["metric"] not in {"code", "lines"}:
            issues.append(f"Hotzone-Kategorie {cid}: metric muss code oder lines sein")
        if not isinstance(category["limit"], int) or category["limit"] <= 0:
            issues.append(f"Hotzone-Kategorie {cid}: limit muss positiv sein")
        if not isinstance(category["comment_limit"], int) or category["comment_limit"] < 0:
            issues.append(f"Hotzone-Kategorie {cid}: comment_limit muss >= 0 sein")
        if "cap" in category and (not isinstance(category["cap"], int) or category["cap"] <= 0):
            issues.append(f"Hotzone-Kategorie {cid}: cap muss positiv sein")
        if "comment_cap" in category and (not isinstance(category["comment_cap"], int) or category["comment_cap"] < 0):
            issues.append(f"Hotzone-Kategorie {cid}: comment_cap muss >= 0 sein")
        if not isinstance(category["include"], list) or not category["include"]:
            issues.append(f"Hotzone-Kategorie {cid}: include fehlt")
        else:
            for pattern in category["include"]:
                if not isinstance(pattern, str) or not pattern:
                    issues.append(f"Hotzone-Kategorie {cid}: leerer include-Pfad")
                elif pattern.startswith("/") or ".." in pattern.split("/"):
                    issues.append(f"Hotzone-Kategorie {cid}: unsicherer Pfad {pattern}")
        for key in ("label", "owner", "purpose"):
            if not isinstance(category[key], str) or not category[key].strip():
                issues.append(f"Hotzone-Kategorie {cid}: {key} fehlt")

    exceptions = hot_zone.get("exceptions", [])
    if not isinstance(exceptions, list):
        issues.append("hot_zone.exceptions muss eine Liste sein")
        exceptions = []
    seen_paths: set[str] = set()
    for exception in exceptions:
        if not isinstance(exception, dict):
            issues.append("Hotzone-Ausnahme muss ein Objekt sein")
            continue
        missing = [key for key in ("path", "owner", "reason", "expires") if key not in exception]
        if missing:
            issues.append(f"Hotzone-Ausnahme ohne Pflichtfeld: {', '.join(missing)}")
            continue
        path = str(exception["path"]).replace("\\", "/")
        if path.startswith("/") or ".." in path.split("/"):
            issues.append(f"Hotzone-Ausnahme mit unsicherem Pfad: {path}")
        if path in seen_paths:
            issues.append(f"Hotzone-Ausnahme doppelt: {path}")
        seen_paths.add(path)
        if not any(key in exception for key in ("limit", "comment_limit")):
            issues.append(f"Hotzone-Ausnahme ohne Limit: {path}")
        for key in ("limit", "comment_limit"):
            if key in exception and (not isinstance(exception[key], int) or exception[key] < 0):
                issues.append(f"Hotzone-Ausnahme {path}: {key} muss >= 0 sein")
        for key in ("owner", "reason"):
            if not isinstance(exception[key], str) or not exception[key].strip():
                issues.append(f"Hotzone-Ausnahme {path}: {key} fehlt")
        try:
            date.fromisoformat(str(exception["expires"]))
        except ValueError:
            issues.append(f"Hotzone-Ausnahme {path}: Ablaufdatum ist nicht YYYY-MM-DD")

    if not isinstance(extensions, list) or not extensions:
        issues.append("hot_zone.extensions muss eine nichtleere Liste sein")
    else:
        for suffix in extensions:
            if suffix.lower() not in SUPPORTED_SUFFIXES:
                issues.append(f"hot_zone.extensions: kein Scanner für {suffix}")
    return issues


def self_test() -> None:
    config = {
        "warning_ratio": 0.85,
        "comment_warning_ratio": 0.95,
        "allow_shrink": True,
        "enforce_limits": True,
        "limits_file": "config/loc-limits.json",
        "categories": [
            {
                "id": "core", "label": "Kern", "owner": "Kernel", "purpose": "Test",
                "include": ["simcore/**"], "metric": "code", "limit": 400, "comment_limit": 80,
            }
        ],
        "exceptions": [],
    }
    assert validate_config(config, [".c", ".md"]) == []
    active = {"path": "a.c", "owner": "Kernel", "reason": "Test", "expires": "2027-01-01", "limit": 500}
    assert validate_config({**config, "exceptions": [active]}, [".c"]) == []
    assert any("Pflichtfeld" in issue for issue in validate_config({**config, "categories": [{}]}, [".c"]))
    assert any("kein Scanner" in issue for issue in validate_config(config, [".xyz"]))
    assert any("limits_file" in issue for issue in validate_config({**config, "limits_file": ""}, [".c"]))
    assert any("aktiv" in issue for issue in validate_config({**config, "enforce_limits": False}, [".c"]))

    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        (root / "config").mkdir()
        limits_cfg = {
            "hot_zone": {
                "limits_file": "config/loc-limits.json",
                "categories": [{"id": "core", "metric": "code"}],
            }
        }
        valid = {
            "hard_cap": 500,
            "categories": {
                "core": {"metric": "code", "hard": 100, "hot": 85, "comment_hard": 10, "comment_hot": 9}
            },
            "files": {"a.c": {"code": 10, "comments": 1, "nonblank": 11}},
        }

        def write_limits(payload: dict[str, Any]) -> None:
            (root / "config" / "loc-limits.json").write_text(json.dumps(payload), encoding="utf-8")

        loaded, missing_issues = load_limits(root, limits_cfg)
        assert loaded is None and missing_issues
        write_limits(valid)
        loaded, valid_issues = load_limits(root, limits_cfg)
        assert loaded is not None and not valid_issues
        for payload, needle in (
            ({"categories": {}, "files": valid["files"]}, "hard_cap"),
            ({"hard_cap": 500, "categories": {}, "files": valid["files"]}, "Kategorien passen nicht"),
            ({"hard_cap": 500, "categories": valid["categories"]}, "Dateibaseline fehlt"),
            ({"hard_cap": 500, "categories": valid["categories"], "files": {}}, "Dateibaseline ist leer"),
            ({"hard_cap": 500, "categories": valid["categories"], "files": []}, "Dateibaseline fehlt"),
            ({"hard_cap": 500, "categories": valid["categories"], "files": {"a.c": {"code": 1}}}, "Messwerte fehlen"),
            ({"hard_cap": 500, "categories": valid["categories"], "files": {"a.c": {"code": 1, "comments": 0, "nonblank": 501}}}, "hard_cap"),
        ):
            write_limits(payload)
            loaded, issues = load_limits(root, limits_cfg)
            assert loaded is None and any(needle in issue for issue in issues), (payload, issues)

        (root / "config" / "preflight.json").write_text(
            json.dumps({"hot_zone": {**config, "extensions": [".c"]}}), encoding="utf-8"
        )
        loaded_config, loaded_hot_zone, config_issues = load_validated_config(root)
        assert loaded_config and loaded_hot_zone and not config_issues

    print("preflight_config: Selbsttest bestanden")


if __name__ == "__main__":
    self_test()
