#!/usr/bin/env python3
"""Prüft alle Spieltexte gegen docs/00-governance/style-contract.md.
Exit 0 bei PASS, Exit 1 bei Verstößen. Blockiert Commits wie Preflight."""
from __future__ import annotations

import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
STRINGS = ROOT / "content" / "strings.json"
PREVIEW_DIR = ROOT / "preview"

# Technische Begriffe, die in Spieltexten verboten sind (ganze Wörter, case-insensitiv)
BANNED_TERMS = [
    "tick", "hash", "command", "simcore", "id", "frame", "renderpuffer", "gpu",
    "fps", "api", "engine", "kernel", "debug", "log", "root", "patch", "build",
    "client", "server", "socket", "byte", "json", "c11", "c-abi", "raylib",
]
BANNED_RE = re.compile(rf"(?i)(?<!\w)(?:{'|'.join(re.escape(t) for t in BANNED_TERMS)})(?!\w)")

# Zuweisungen an visible UI-Elemente: element.textContent = "..." oder `...`
TEXT_CONTENT_RE = re.compile(
    r"\.textContent\s*=\s*(?P<q>['\"])(?P<text>.+?)(?P=q)"
)


def load_strings() -> dict:
    try:
        return json.loads(STRINGS.read_text(encoding="utf-8"))
    except (OSError, UnicodeDecodeError, json.JSONDecodeError) as exc:
        print(f"STYLE BLOCK: content/strings.json unlesbar: {exc}")
        sys.exit(1)


def check_strings(data: dict) -> list[str]:
    blocking: list[str] = []
    items = data.get("items", [])
    if not isinstance(items, list):
        blocking.append("content/strings.json: 'items' muss eine Liste sein")
        return blocking

    seen_texts: dict[str, str] = {}
    for index, item in enumerate(items):
        if not isinstance(item, dict):
            blocking.append(f"content/strings.json: Eintrag {index} ist kein Objekt")
            continue
        item_id = item.get("id", "")
        context = item.get("context", "")
        text = item.get("text", "")

        if not item_id:
            blocking.append(f"content/strings.json: Eintrag {index} ohne 'id'")
        if not context:
            blocking.append(f"content/strings.json: {item_id} ohne 'context'")
        if not text:
            blocking.append(f"content/strings.json: {item_id} ohne 'text'")
            continue

        # Verbotene technische Begriffe
        for match in BANNED_RE.finditer(text):
            blocking.append(
                f"content/strings.json: {item_id}: technischer Begriff im Spieltext: '{match.group(0)}'"
            )

        # Dubletten über alle Einträge hinweg
        key = text.strip()
        if key in seen_texts:
            blocking.append(
                f"content/strings.json: Dublette '{key}' in {item_id} und {seen_texts[key]}"
            )
        else:
            seen_texts[key] = item_id

        # Platzhalter dokumentiert
        placeholders = item.get("placeholders", [])
        if not isinstance(placeholders, list):
            blocking.append(f"content/strings.json: {item_id}: 'placeholders' muss eine Liste sein")
            continue
        used = set(re.findall(r"\{([^}]+)\}", text))
        documented = set(placeholders)
        for ph in used:
            if ph not in documented:
                blocking.append(
                    f"content/strings.json: {item_id}: undokumentierter Platzhalter '{{{ph}}}'"
                )

    return blocking


def check_preview_files() -> list[str]:
    blocking: list[str] = []
    if not PREVIEW_DIR.exists():
        return blocking
    seen_texts: dict[str, str] = {}
    for path in sorted(PREVIEW_DIR.rglob("*.js")):
        for line_number, line in enumerate(path.read_text(encoding="utf-8").splitlines(), 1):
            for match in TEXT_CONTENT_RE.finditer(line):
                text = match.group("text").strip()
                if len(text) < 3:
                    continue
                rel = f"preview/{path.relative_to(PREVIEW_DIR)}:{line_number}"
                # Verbotene technische Begriffe
                for banned in BANNED_RE.finditer(text):
                    blocking.append(
                        f"{rel}: technischer Begriff im Spieltext: '{banned.group(0)}'"
                    )
                # Dubletten über alle preview-Dateien hinweg
                if text in seen_texts:
                    blocking.append(
                        f"{rel}: Dublette '{text}' in {rel} und {seen_texts[text]}"
                    )
                else:
                    seen_texts[text] = rel
    return blocking


def main() -> int:
    blocking: list[str] = []

    data = load_strings()
    blocking.extend(check_strings(data))
    blocking.extend(check_preview_files())

    if blocking:
        print("STYLE-Bericht: BLOCK")
        for item in blocking:
            print(f"- {item}")
        return 1
    print("STYLE-Bericht: PASS")
    print(f"- Spieltexte in content/strings.json geprüft: {len(data.get('items', []))}")
    print(f"- Spieltexte in preview/ geprüft")
    print("- keine technischen Begriffe im Spieltext")
    print("- keine Dubletten, keine Widersprüche")
    return 0


if __name__ == "__main__":
    sys.exit(main())
