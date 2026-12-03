#!/usr/bin/env python3
"""Doc-ID-Registry und Kommentar-Syntax prüfen.

DOC-… erklärt, INV-… hält eine lokale Invariante. Bestehende Kommentare ohne
Doc-ID bleiben unangetastet; neue Regelzitate brauchen eine registrierte ID.
"""
from __future__ import annotations

import os
import re
import shutil
import subprocess
import sys
import tempfile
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
# Blockkommentare gelten fuer den Regelzwang, nicht fuer die Syntaxzeile.
BLOCK = ("/*", "*")
MARKERS.update({".py": ("#",), ".ps1": ("#",), ".lua": ("--",)})
# Ein Regelzitat nennt die Langfassung. Reine Implementierungskommentare nicht.
# Wortgrenzen: die Mehrzahl trifft, 'kanonisch' nicht. Docstrings zaehlen mit.
REGEL_RE = re.compile(r"(?i)\b(regel|regeln|vertrag|vertrags|vertraege|invariante|invarianten|kanon)\b")
DOCSTRING = ('"""', "'''")
HEADER = ("#!", "# -*-", "# coding")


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


def _added_lines(root: Path) -> list[tuple[str, int, str]]:
    """Hinzugefügte Zeilen aus dem Arbeitsbaum-Diff gegen HEAD. Ohne Git leer."""
    if not (root / ".git").exists():
        return []
    diff = subprocess.run(["git", "-C", str(root), "diff", "-U0", "--no-color", "HEAD"],
                          capture_output=True, text=True, encoding="utf-8", errors="replace",
                          env=_git_env())
    if diff.returncode != 0:
        return []
    result: list[tuple[str, int, str]] = []
    rel, number = "", 0
    for line in diff.stdout.splitlines():
        if line.startswith("+++ "):
            rel = line[4:].strip().removeprefix("b/")
        elif line.startswith("@@"):
            match = re.search(r"\+(\d+)", line)
            number = int(match.group(1)) if match else 0
        elif line.startswith("+") and not line.startswith("+++"):
            result.append((rel, number, line[1:]))
            number += 1
    return result


def check_new_comment_ids(root: Path, contents: dict[str, str], blocking: list[str]) -> None:
    """Neue Regelzitate in Kommentaren brauchen genau eine registrierte ID."""
    registry = contents.get(REGISTRY_PATH)
    if registry is None:
        return
    known = {row["id"] for row in _registry_rows(registry)[0]}
    for rel, number, line in _added_lines(root):
        markers = MARKERS.get(Path(rel).suffix.lower())
        text = line.lstrip()
        kommentar = bool(markers) and (
            text.startswith(markers) or text.startswith(DOCSTRING) or text.startswith(BLOCK)
        ) and not text.startswith(HEADER)
        if not kommentar or not REGEL_RE.search(line):
            continue
        ids = ID_RE.findall(line)
        if len(ids) != 1:
            blocking.append(f"Regelzitat ohne genau eine Doc-ID: {rel}:{number}: {line.strip()[:90]}")
        elif ids[0] not in known:
            blocking.append(f"Regelzitat mit unbekannter Doc-ID: {rel}:{number}: {ids[0]}")
        elif not SYNTAX_RE.match(line):
            blocking.append(f"Regelzitat nicht im Format '// DOC-001: Kurzsatz.': {rel}:{number}")


def _valid_contents() -> dict[str, str]:
    registry = (
        "| ID | Pfad | Anker | Owner | Kurzsatz |\n|---|---|---|---|---|\n"
        "| DOC-001 | docs/target.md | abschnitt | Kernel | Kurz. |\n"
    )
    return {
        REGISTRY_PATH: registry,
        INDEX_PATH: f"- [doc-id-contract]({REGISTRY_LINK})\n",
        INVENTORY_PATH: "| Owner | Wahrheit |\n|---|---|\n| Kernel | X |\n\n",
        "docs/target.md": "# Ziel\n\n## Abschnitt\n",
    }


def _git_env() -> dict[str, str]:
    """Git-Umgebung ohne geerbte Zeiger auf ein fremdes Repository."""
    return {key: value for key, value in os.environ.items() if not key.startswith("GIT_")}


def _selftest_diff() -> None:
    if shutil.which("git") is None:
        return
    env = _git_env()
    env["GIT_CEILING_DIRECTORIES"] = str(Path(tempfile.gettempdir()).resolve())
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp).resolve()

        def git(*args: str) -> bool:
            lauf = subprocess.run(
                ["git", "-C", str(root), *args], capture_output=True, text=True, env=env
            )
            return lauf.returncode == 0

        def toplevel() -> Path | None:
            lauf = subprocess.run(
                ["git", "-C", str(root), "rev-parse", "--show-toplevel"],
                capture_output=True, text=True, env=env,
            )
            wert = lauf.stdout.strip()
            return Path(wert).resolve() if lauf.returncode == 0 and wert else None

        for befehl in (("init", "-q"), ("config", "user.name", "Test"), ("config", "user.email", "t@example.org")):
            if not git(*befehl):
                return
        if toplevel() != root:
            return
        (root / "a.py").write_text("# Basis.\n", encoding="utf-8")
        if not git("add", "a.py") or not git("commit", "-qm", "Basis"):
            return
        if toplevel() != root:
            return
        faelle = (
            ("# Basis.\n# Regel 7 gilt.\n", True),
            ("# Basis.\n# DOC-001: Vertrag gilt.\n", False),
            ("# Basis.\n# Zaehler erhoehen.\n", False),
            ("# Basis.\n# DOC-999: Vertrag gilt.\n", True),
            ("# Basis.\n# DOC-001 und INV-001 gelten im Vertrag.\n", True),
            ("# Basis.\n# siehe DOC-001 fuer den Vertrag.\n", True),
        )
        for text, erwartet in faelle:
            (root / "a.py").write_text(text, encoding="utf-8")
            blocking: list[str] = []
            check_new_comment_ids(root, _valid_contents(), blocking)
            assert bool(blocking) is erwartet, (text, blocking)


def self_test() -> None:
    assert _slug("Ein Zustand, eine Quelle") == "ein-zustand-eine-quelle"
    assert "phasen" in _anchors("# A\n```\n# kein Heading\n```\n## Phasen\n")
    assert _owners("| Owner | Wahrheit |\n|---|---|\n| Kernel | X |\n\n") == {"Kernel"}
    rows, issues = _registry_rows(_valid_contents()[REGISTRY_PATH])
    assert not issues and rows[0]["id"] == "DOC-001"
    for text, needle in (("# DOC-001: Kurz.", ""), ("# DOC-999: Unbekannt.", "unbekannt"),
                         ("# DOC-001", "Syntax"), ("# nur ein Kommentar", "")):
        contents = _valid_contents()
        contents["scripts/a.py"] = text
        blocking: list[str] = []
        check_doc_registry(contents, blocking)
        assert (any(needle in item for item in blocking) if needle else not blocking), (text, blocking)
    for path, text, needle in (("docs/target.md", "# Ziel\n", "Anker"), (INDEX_PATH, "", "Index")):
        contents = _valid_contents()
        contents[path] = text
        blocking = []
        check_doc_registry(contents, blocking)
        assert any(needle in item for item in blocking)
    _selftest_diff()
    print("preflight_docids: Selbsttest bestanden")


if __name__ == "__main__":
    if "--self-test" in sys.argv:
        self_test()
        raise SystemExit(0)
    print("Aufruf: python scripts/preflight_docids.py --self-test")
    raise SystemExit(2)
