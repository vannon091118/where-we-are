#!/usr/bin/env python3
"""Prueft alle Spieltexte gegen docs/00-governance/style-contract.md.

Die einzige Wortliste steht in config/style-terms.json. content/strings.json
und preview/ teilen sich eine Dublettenpruefung: ein identischer Text in beiden
Quellen ist ein Verstoss. Exit 1 bei Verstoss, Exit 0 bei PASS.
"""
from __future__ import annotations

import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
STRINGS = ROOT / "content" / "strings.json"
PREVIEW_DIR = ROOT / "preview"
TERMS = ROOT / "config" / "style-terms.json"

TEXT_CONTENT_RE = re.compile(r"\.textContent\s*=\s*(?P<q>['\"])(?P<text>.+?)(?P=q)")
PLACEHOLDER_RE = re.compile(r"\{([^}]+)\}")


def load_terms() -> list[str]:
    try:
        data = json.loads(TERMS.read_text(encoding="utf-8"))
    except (OSError, UnicodeDecodeError, json.JSONDecodeError) as exc:
        raise ValueError(f"config/style-terms.json unlesbar: {exc}") from exc
    terms = data.get("bannedTerms") if isinstance(data, dict) else None
    if not isinstance(terms, list) or not terms:
        raise ValueError("config/style-terms.json: bannedTerms fehlt oder ist leer")
    if not all(isinstance(term, str) and term.strip() for term in terms):
        raise ValueError("config/style-terms.json: bannedTerms enthaelt einen leeren Eintrag")
    return [term.strip().lower() for term in terms]


def banned_pattern(terms: list[str]) -> re.Pattern[str]:
    return re.compile(rf"(?i)(?<!\w)(?:{'|'.join(re.escape(term) for term in terms)})(?!\w)")


def check_items(
    items: list[dict],
    seen: dict[str, str],
    blocking: list[str],
    banned: re.Pattern[str],
) -> None:
    for index, item in enumerate(items):
        if not isinstance(item, dict):
            blocking.append(f"content/strings.json: Eintrag {index} ist kein Objekt")
            continue
        item_id = str(item.get("id") or "")
        context = str(item.get("context") or "")
        text = str(item.get("text") or "")
        if not item_id:
            blocking.append(f"content/strings.json: Eintrag {index} ohne 'id'")
        if not context:
            blocking.append(f"content/strings.json: {item_id or index} ohne 'context'")
        if not text:
            blocking.append(f"content/strings.json: {item_id or index} ohne 'text'")
            continue
        label = f"content/strings.json:{item_id or index}"
        for match in banned.finditer(text):
            blocking.append(f"{label}: technischer Begriff im Spieltext: '{match.group(0)}'")
        key = text.strip()
        if key in seen:
            blocking.append(f"{label}: Dublette '{key}' in {label} und {seen[key]}")
        else:
            seen[key] = label
        placeholders = item.get("placeholders", [])
        if not isinstance(placeholders, list):
            blocking.append(f"{label}: 'placeholders' muss eine Liste sein")
            continue
        documented = {str(entry) for entry in placeholders}
        for placeholder in PLACEHOLDER_RE.findall(text):
            if placeholder not in documented:
                blocking.append(f"{label}: undokumentierter Platzhalter '{{{placeholder}}}'")


def check_texts(
    texts: list[tuple[str, str]],
    seen: dict[str, str],
    blocking: list[str],
    banned: re.Pattern[str],
) -> None:
    for label, text in texts:
        for match in banned.finditer(text):
            blocking.append(f"{label}: technischer Begriff im Spieltext: '{match.group(0)}'")
        key = text.strip()
        if key in seen:
            blocking.append(f"{label}: Dublette '{key}' in {label} und {seen[key]}")
        else:
            seen[key] = label


def collect_strings(blocking: list[str]) -> list[dict]:
    try:
        data = json.loads(STRINGS.read_text(encoding="utf-8"))
    except (OSError, UnicodeDecodeError, json.JSONDecodeError) as exc:
        blocking.append(f"content/strings.json unlesbar oder fehlt: {exc}")
        return []
    items = data.get("items") if isinstance(data, dict) else None
    if not isinstance(items, list):
        blocking.append("content/strings.json: 'items' muss eine Liste sein")
        return []
    return items


def collect_preview(blocking: list[str]) -> tuple[list[tuple[str, str]], bool]:
    texts: list[tuple[str, str]] = []
    if not PREVIEW_DIR.exists():
        return texts, False
    for path in sorted(PREVIEW_DIR.rglob("*.js")):
        rel = f"preview/{path.relative_to(PREVIEW_DIR).as_posix()}"
        try:
            source = path.read_text(encoding="utf-8")
        except (OSError, UnicodeDecodeError) as exc:
            blocking.append(f"{rel}: nicht lesbar: {exc}")
            continue
        for number, line in enumerate(source.splitlines(), 1):
            for match in TEXT_CONTENT_RE.finditer(line):
                value = match.group("text").strip()
                if len(value) >= 3:
                    texts.append((f"{rel}:{number}", value))
    return texts, True


def check_all(blocking: list[str]) -> dict:
    """Prueft beide Quellen mit einer Wortliste und einer Dublettenmenge."""
    try:
        terms = load_terms()
    except ValueError as exc:
        blocking.append(str(exc))
        return {"terms": 0, "strings": 0, "preview": 0, "previewPresent": PREVIEW_DIR.exists()}
    banned = banned_pattern(terms)
    seen: dict[str, str] = {}
    items = collect_strings(blocking)
    check_items(items, seen, blocking, banned)
    texts, present = collect_preview(blocking)
    check_texts(texts, seen, blocking, banned)
    return {"terms": len(terms), "strings": len(items), "preview": len(texts), "previewPresent": present}


def run(blocking: list[str]) -> None:
    """Einstieg fuer Preflight: sammelt Blockaden, beendet nichts."""
    check_all(blocking)


def self_test() -> None:
    banned = banned_pattern(["tick", "pixel"])
    blocking: list[str] = []
    seen: dict[str, str] = {}
    check_items(
        [{"id": "a", "context": "ui", "text": "Laden"}, {"id": "b", "context": "ui", "text": "Laden"}],
        seen, blocking, banned,
    )
    assert any("Dublette" in entry for entry in blocking), blocking
    blocking, seen = [], {}
    check_items([{"id": "a", "context": "ui", "text": "Laden"}], seen, blocking, banned)
    assert not blocking, blocking
    check_texts([("preview/a.js:1", "Laden")], seen, blocking, banned)
    assert any("Dublette" in entry and "preview/a.js:1" in entry for entry in blocking), blocking
    blocking, seen = [], {}
    check_items([{"id": "a", "context": "ui", "text": "Ein Pixelbild"}], seen, blocking, banned)
    assert not blocking, blocking
    check_items([{"id": "b", "context": "ui", "text": "Pixel"}], seen, blocking, banned)
    assert any("pixel" in entry.lower() for entry in blocking), blocking
    blocking, seen = [], {}
    check_items([{"id": "a", "context": "ui", "text": "Es fehlt {menge}"}], seen, blocking, banned)
    assert any("Platzhalter" in entry for entry in blocking), blocking
    blocking, seen = [], {}
    check_items([{"id": "a", "context": "ui", "text": "Es fehlt {menge}", "placeholders": ["menge"]}], seen, blocking, banned)
    assert not blocking, blocking
    print("style_check: Selbsttest bestanden")


def main() -> int:
    blocking: list[str] = []
    stats = check_all(blocking)
    if blocking:
        print("STYLE-Bericht: BLOCK")
        for entry in blocking:
            print(f"- {entry}")
        return 1
    print("STYLE-Bericht: PASS")
    print(f"- Spieltexte in content/strings.json: {stats['strings']}")
    if stats["previewPresent"]:
        print(f"- Spieltexte in preview/: {stats['preview']}")
    else:
        print("- preview/ fehlt: keine Texte aus der Darstellung geprueft")
    print(f"- Dublettenpruefung: eine Menge fuer content/strings.json und preview/")
    print(f"- verbotene Begriffe: {stats['terms']} Woerter aus config/style-terms.json")
    return 0


if __name__ == "__main__":
    if "--self-test" in sys.argv:
        self_test()
        raise SystemExit(0)
    sys.exit(main())
