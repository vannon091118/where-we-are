#!/usr/bin/env python3
"""Doc-ID-Registry und Kommentar-Syntax prüfen.

DOC-… erklärt, INV-… hält eine lokale Invariante. Eine Referenz ist genau eine
Zeile mit Kurzsatz. Bestehende Kommentare ohne Doc-ID bleiben unangetastet.
"""
from __future__ import annotations

import re
import sys
from pathlib import Path

from preflight_loc import C_SUFFIXES

REGISTRY_PATH = "docs/00-governance/doc-id-contract.md"
REGISTRY_LINK = "00-governance/doc-id-contract.md"
INVENTORY_PATH = "docs/04-architecture/system-inventory.md"
INDEX_PATH = "docs/INDEX.md"
ID_RE = re.compile(r"\b(?:DOC|INV)-\d{3}\b")
ID_PATTERN = re.compile(r"^(?:DOC|INV)-\d{3}$")
ANCHOR_PATTERN = re.compile(r"^[\w-]+$", re.UNICODE)
SYNTAX_RE = re.compile(
    r"^\s*(?P<marker>//|#|--)\s*(?P<id>(?:DOC|INV)-\d{3}):\s+(?P<short>\S.{0,119})\s*$"
)
ROW_RE = re.compile(r"^\|\s*((?:DOC|INV)-\d{3})\s*\|")
HEADING_RE = re.compile(r"^(#{1,6})\s+(.+?)\s*#*\s*$")
MARKERS = {suffix: ("//",) for suffix in C_SUFFIXES}
MARKERS.update({".py": ("#",), ".ps1": ("#",), ".lua": ("--",)})


def _slug(text: str) -> str:
    value = text.strip().lower()
    value = re.sub(r"[`*_~]", "", value)
    value = re.sub(r"[^\w\s-]", "", value, flags=re.UNICODE)
    return re.sub(r"\s+", "-", value).strip("-")


def _anchors(text: str) -> set[str]:
    anchors: set[str] = set()
    fenced = False
    for line in text.splitlines():
        if line.strip().startswith("```"):
            fenced = not fenced
            continue
        if fenced:
            continue
        match = HEADING_RE.match(line)
        if match:
            anchors.add(_slug(match.group(2)))
    return anchors


def _owners(text: str) -> set[str]:
    owners: set[str] = set()
    active = False
    for line in text.splitlines():
        if line.startswith("| Owner |"):
            active = True
            continue
        if not active:
            continue
        if not line.startswith("|"):
            break
        cells = [cell.strip() for cell in line.strip().strip("|").split("|")]
        if not cells:
            continue
        owner = cells[0]
        if owner and owner != "Owner" and not re.fullmatch(r":?-{3,}:?", owner):
            owners.add(owner)
    return owners


def _registry_rows(text: str) -> tuple[list[dict], list[str]]:
    rows: list[dict] = []
    issues: list[str] = []
    if "| ID | Pfad | Anker | Owner | Kurzsatz |" not in text:
        issues.append("Doc-ID-Registry: Tabelle mit ID, Pfad, Anker, Owner, Kurzsatz fehlt")
    for number, line in enumerate(text.splitlines(), 1):
        stripped = line.strip()
        if not ROW_RE.match(stripped):
            continue
        cells = [cell.strip() for cell in stripped.strip("|").split("|")]
        if len(cells) != 5:
            issues.append(f"Doc-ID-Registry Zeile {number}: erwartet 5 Spalten")
            continue
        rows.append(
            {"id": cells[0], "path": cells[1], "anchor": cells[2], "owner": cells[3], "short": cells[4], "line": number}
        )
    return rows, issues


def check_doc_registry(contents: dict[str, str], blocking: list[str]) -> None:
    registry = contents.get(REGISTRY_PATH)
    if registry is None:
        blocking.append(f"Doc-ID-Registry fehlt: {REGISTRY_PATH}")
        return
    index = contents.get(INDEX_PATH, "")
    if REGISTRY_LINK not in index:
        blocking.append(f"Doc-ID-Registry ist nicht im Index verlinkt: {REGISTRY_LINK}")
    rows, issues = _registry_rows(registry)
    blocking.extend(issues)
    owners = _owners(contents.get(INVENTORY_PATH, ""))
    seen: set[str] = set()
    for row in rows:
        cid, path, anchor, owner, short = row["id"], row["path"], row["anchor"], row["owner"], row["short"]
        label = f"Doc-ID {cid} (Zeile {row['line']})"
        if not ID_PATTERN.fullmatch(cid):
            blocking.append(f"{label}: ID muss DOC-000 oder INV-000 sein")
        if cid in seen:
            blocking.append(f"{label}: ID doppelt")
        seen.add(cid)
        if not path.startswith("docs/") or not path.endswith(".md") or ".." in path.split("/"):
            blocking.append(f"{label}: Pfad muss eine Markdown-Datei unter docs/ sein")
        if not ANCHOR_PATTERN.fullmatch(anchor):
            blocking.append(f"{label}: Anker ist kein Slug")
        if owner not in owners:
            blocking.append(f"{label}: Owner unbekannt: {owner}")
        if not short or len(short) > 120:
            blocking.append(f"{label}: Kurzsatz fehlt oder ist länger als 120 Zeichen")
        target = contents.get(path)
        if target is None:
            blocking.append(f"{label}: Ziel fehlt: {path}")
        elif anchor not in _anchors(target):
            blocking.append(f"{label}: Anker nicht gefunden: {path}#{anchor}")

    for rel, source in contents.items():
        markers = MARKERS.get(Path(rel).suffix.lower())
        if not markers:
            continue
        for number, line in enumerate(source.splitlines(), 1):
            stripped = line.lstrip()
            if not any(stripped.startswith(marker) for marker in markers):
                continue
            ids = ID_RE.findall(line)
            if not ids:
                continue
            if len(ids) != 1:
                blocking.append(f"Doc-ID-Syntax: {rel}:{number}: genau eine ID je Zeile")
                continue
            match = SYNTAX_RE.match(line)
            if not match:
                blocking.append(f"Doc-ID-Syntax: {rel}:{number}: // DOC-001: Kurzsatz.")
                continue
            if match.group("id") not in seen:
                blocking.append(f"Doc-ID unbekannt: {rel}:{number}: {match.group('id')}")


def _valid_contents() -> dict[str, str]:
    registry = "\n".join(
        [
            "| ID | Pfad | Anker | Owner | Kurzsatz |",
            "|---|---|---|---|---|",
            "| DOC-001 | docs/target.md | abschnitt | Kernel | Kurz. |",
            "",
        ]
    )
    return {
        REGISTRY_PATH: registry,
        INDEX_PATH: f"- [doc-id-contract]({REGISTRY_LINK})\n",
        INVENTORY_PATH: "| Owner | Wahrheit |\n|---|---|\n| Kernel | X |\n\n",
        "docs/target.md": "# Ziel\n\n## Abschnitt\n",
    }


def self_test() -> None:
    assert _slug("Ein Zustand, eine Quelle") == "ein-zustand-eine-quelle"
    assert "phasen" in _anchors("# A\n```\n# kein Heading\n```\n## Phasen\n")
    assert _owners("| Owner | Wahrheit |\n|---|---|\n| Kernel | X |\n\n") == {"Kernel"}
    rows, issues = _registry_rows(_valid_contents()[REGISTRY_PATH])
    assert not issues and rows[0]["id"] == "DOC-001"
    contents = _valid_contents()
    blocking: list[str] = []
    check_doc_registry(contents, blocking)
    assert not blocking, blocking
    contents["scripts/a.py"] = "# DOC-001: Kurz.\n"
    blocking = []
    check_doc_registry(contents, blocking)
    assert not blocking, blocking
    contents["scripts/a.py"] = "# DOC-999: Unbekannt.\n"
    blocking = []
    check_doc_registry(contents, blocking)
    assert any("unbekannt" in item for item in blocking)
    contents["scripts/a.py"] = "# DOC-001\n"
    blocking = []
    check_doc_registry(contents, blocking)
    assert any("Syntax" in item for item in blocking)
    contents["scripts/a.py"] = "# nur ein Kommentar\n"
    blocking = []
    check_doc_registry(contents, blocking)
    assert not blocking, blocking
    contents = _valid_contents()
    contents["docs/target.md"] = "# Ziel\n"
    blocking = []
    check_doc_registry(contents, blocking)
    assert any("Anker" in item for item in blocking)
    contents = _valid_contents()
    contents[INDEX_PATH] = ""
    blocking = []
    check_doc_registry(contents, blocking)
    assert any("Index" in item for item in blocking)
    print("preflight_docids: Selbsttest bestanden")


if __name__ == "__main__":
    if "--self-test" in sys.argv:
        self_test()
        raise SystemExit(0)
    print("Aufruf: python scripts/preflight_docids.py --self-test")
    raise SystemExit(2)
