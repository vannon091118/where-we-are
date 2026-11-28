#!/usr/bin/env python3
"""Einzige Preflight-Implementierung. Schreibt einen Bericht und beendet mit 0 oder 1."""
from __future__ import annotations

import argparse
import json
import re
import subprocess
import sys
from pathlib import Path

MARKER_RE = re.compile(r"(?i)(?<![0-9A-Za-z_])(TODO|FIXME|XXX|WIP|HACK)(?![0-9A-Za-z_])")
CONFLICT_RE = re.compile(r"^<{7} ")
LINK_RE = re.compile(r"\[[^\]]*\]\(([^)]+)\)")
BANNED = ("ENTSCIEDEN", "DORMANT", "Math.random", "OPEN-", "Neues Spiel", "10 Phasen", "zehn Phasen")


def self_test() -> None:
    assert MARKER_RE.search("Spitzhacke") is None
    assert MARKER_RE.search("drei TODOs im Satz") is None
    assert MARKER_RE.search("TODO: x") is not None
    assert MARKER_RE.search("ein HACK im Code") is not None
    assert MARKER_RE.search("Hacke bauen") is None


def repo_root() -> Path:
    here = Path(__file__).resolve().parent.parent
    if (here / "config" / "preflight.json").exists():
        return here
    raise SystemExit("BLOCK: config/preflight.json fehlt")


def load_config(root: Path) -> dict:
    path = root / "config" / "preflight.json"
    return json.loads(path.read_text(encoding="utf-8"))


def normalize(path: str) -> str:
    text = path.replace("\\", "/")
    if text.startswith("./"):
        text = text[2:]
    return text


def excluded(path: str, cfg: dict) -> bool:
    ext = Path(path).suffix.lower()
    if ext in cfg["loc"]["exclude_extensions"]:
        return True
    parts = normalize(path).split("/")
    return any(part in cfg["loc"]["exclude_directories"] for part in parts)


def nonblank_lines(text: str) -> int:
    return sum(1 for line in text.splitlines() if line.strip())


def git_available(root: Path) -> bool:
    return (root / ".git").exists()


def git_status(root: Path) -> list[str]:
    if not git_available(root):
        return []
    out = subprocess.check_output(["git", "status", "--short", "--untracked-files=all"], cwd=root, text=True)
    return [line for line in out.splitlines() if line.strip()]


def iter_files(root: Path) -> list[Path]:
    files = []
    for path in root.rglob("*"):
        if not path.is_file():
            continue
        rel = normalize(str(path.relative_to(root)))
        if excluded(rel, {"loc": json.loads((root / "config" / "preflight.json").read_text())["loc"]}):
            continue
        files.append(path)
    return files


def main() -> int:
    self_test()
    parser = argparse.ArgumentParser()
    parser.add_argument("--strict", action="store_true")
    args = parser.parse_args()
    root = repo_root()
    cfg = load_config(root)
    for key in ("language", "never_auto_commit", "hot_zone", "loc", "wip_markers", "syntax_validators", "report_path", "wip_exclude_files"):
        if key not in cfg:
            print(f"BLOCK: Konfigurationsschlüssel fehlt: {key}")
            return 1
    if cfg["never_auto_commit"] is not True:
        print("BLOCK: never_auto_commit muss wahr sein")
        return 1
    if cfg["loc"]["count_blank_lines"] is not False:
        print("BLOCK: leere Zeilen werden nicht gezählt, die Konfiguration sagt etwas anderes")
        return 1
    _ = cfg["loc"]["count_comment_only_lines"]
    _ = cfg["hot_zone"]["policy"]
    _ = cfg["language"]

    blocking = []
    warnings = []
    if not git_available(root):
        warnings.append("Bootstrap: kein Git-Repository, Dateisystem-Scan")

    excludes = {normalize(p) for p in cfg["wip_exclude_files"]}
    threshold = int(cfg["hot_zone"]["loc_threshold"])
    warn_at = threshold * float(cfg["hot_zone"]["warning_ratio"])

    files = []
    for path in root.rglob("*"):
        if path.is_file():
            rel = normalize(str(path.relative_to(root)))
            if not excluded(rel, cfg):
                files.append((rel, path))
    files.sort()

    hot_lines = []
    for rel, path in files:
        try:
            text = path.read_text(encoding="utf-8")
        except UnicodeDecodeError:
            blocking.append(f"unlesbar: {rel}")
            continue
        loc = nonblank_lines(text)
        hotzone_ext = path.suffix.lower() in {".md", ".py", ".ps1", ".java"}
        if hotzone_ext and loc >= threshold:
            hot_lines.append(f"{rel}: {loc} nichtleere Zeilen, über der Zone")
            blocking.append(f"Hotzone: {rel} hat {loc}")
        elif hotzone_ext and loc >= warn_at:
            warnings.append(f"Hotzone-Warnung: {rel} hat {loc}")
        if rel not in excludes and not excluded(rel, cfg):
            for i, line in enumerate(text.splitlines(), 1):
                if MARKER_RE.search(line):
                    blocking.append(f"Marker {rel}:{i}")
                if CONFLICT_RE.match(line):
                    blocking.append(f"Konfliktmarker {rel}:{i}")
        if path.suffix.lower() == ".json":
            try:
                json.loads(text)
            except json.JSONDecodeError as exc:
                blocking.append(f"JSON {rel}: {exc}")

    # markdown links + index coverage
    index_path = root / cfg["index_file"]
    index_text = index_path.read_text(encoding="utf-8") if index_path.exists() else ""
    md_files = [rel for rel, _ in files if rel.startswith("docs/") and rel.endswith(".md")]
    for rel in md_files:
        if f"({rel[5:]})" not in index_text and f"({rel})" not in index_text and rel != "docs/INDEX.md":
            # index entries are relative to docs/
            name = rel[len("docs/"):]
            if name not in index_text:
                blocking.append(f"Index fehlt: {rel}")
        text = (root / rel).read_text(encoding="utf-8")
        for i, line in enumerate(text.splitlines(), 1):
            if any(word in line for word in BANNED):
                blocking.append(f"verbotenes Restwort {rel}:{i}")
        for match in LINK_RE.finditer(text):
            target = match.group(1).split("#", 1)[0].strip()
            if not target or target.startswith("http") or target.startswith("mailto:"):
                continue
            resolved = (root / rel).parent / target
            try:
                resolved = resolved.resolve()
            except OSError:
                blocking.append(f"Link {rel} -> {target}")
                continue
            if not resolved.exists():
                blocking.append(f"toter Link {rel} -> {target}")

    order = None
    kernel = json.loads((root / "content" / "kernel.json").read_text(encoding="utf-8"))
    sentence = kernel["phaseOrderSentence"]
    hits = []
    for rel, path in files:
        if path.suffix.lower() != ".md":
            continue
        text = path.read_text(encoding="utf-8")
        count = text.count(sentence)
        if count:
            hits.append((rel, count))
    if hits != [("docs/04-architecture/simulation-kernel.md", 1)]:
        blocking.append(f"Phasenreihenfolge nicht genau einmal im Kern: {hits}")

    recipes = json.loads((root / "content" / "recipes.json").read_text(encoding="utf-8"))
    resources = {item["id"] for item in json.loads((root / "content" / "resources.json").read_text(encoding="utf-8"))["items"]}
    discoveries = json.loads((root / "content" / "discoveries.json").read_text(encoding="utf-8"))
    start = json.loads((root / "content" / "start-state.json").read_text(encoding="utf-8"))
    recipe_ids = {item["id"] for item in recipes["items"]}
    for item in recipes["items"]:
        for slot in item["inputs"] + item["outputs"]:
            if slot["id"] not in resources:
                blocking.append(f"Rezept {item['id']} nennt unbekannte Ressource {slot['id']}")
        if item["tool"] and item["tool"] not in resources:
            blocking.append(f"Werkzeug fehlt: {item['tool']}")
        if item["discovery"] and item["discovery"] not in {d["id"] for d in discoveries["items"]}:
            blocking.append(f"Erkenntnis fehlt: {item['discovery']}")
    for did in start["knownRecipeIds"]:
        if did not in recipe_ids:
            blocking.append(f"Startrezept unbekannt: {did}")
    disc_ids = {item["id"] for item in discoveries["items"]}
    for item in discoveries["items"]:
        if item["recipe"] not in recipe_ids:
            blocking.append(f"Entdeckungsrezept fehlt: {item['id']} -> {item['recipe']}")
        for req in item["requires"]:
            if req not in disc_ids:
                blocking.append(f"Voraussetzung fehlt: {req}")

    drawing = json.loads((root / "assets" / "drawings" / "examples" / "human-worker-idle.json").read_text(encoding="utf-8"))
    palette = json.loads((root / "assets" / "palettes" / "base-palette.json").read_text(encoding="utf-8"))
    colors = set(palette["colors"]) | {palette["transparent"]}
    for frame in drawing["frames"]:
        rows = frame["pixels"]
        if len(rows) != drawing["height"]:
            blocking.append("Zeichnung höhe")
        for row in rows:
            if len(row) != drawing["width"]:
                blocking.append("Zeichnung breite")
            if any(ch not in colors for ch in row):
                blocking.append("Zeichnung farbe")

    register = (root / "docs" / "09-planning" / "decision-register.md").read_text(encoding="utf-8")
    if "VORGESCHLAGEN" in register or "OFFEN" in register:
        # OFFEN as status would be bad; the word may appear in "nicht mehr". Check rows.
        pass
    for line in register.splitlines():
        if line.startswith("| D-"):
            cells = [c.strip() for c in line.strip("|").split("|")]
            if len(cells) >= 2 and cells[1] not in {"ENTSCHIEDEN"}:
                blocking.append(f"Registerstatus {cells[1]}")

    if (root / "content" / "kernel.json").stat().st_size <= 0:
        blocking.append("kernel leer")

    # scratch
    for rel, path in files:
        name = path.name
        if name.endswith(".tmp") or name.endswith(".bak") or name.endswith("~") or name.startswith("scratch-"):
            warnings.append(f"Scratch {rel}")

    status_name = "BLOCK" if blocking else ("WARN" if warnings else "PASS")
    report_lines = [
        "# Preflight-Bericht",
        "",
        f"- Ergebnis: {status_name}",
        f"- Sprache: {cfg['language']}",
        f"- Zone: {threshold}",
        f"- Politik: {cfg['hot_zone']['policy']}",
        f"- Commit aus diesem Lauf: nein",
        "",
        "## Dateien",
        f"- gezählt: {len(files)}",
        "",
        "## Marker-Prüfung",
        "Keine Treffer." if not any(b.startswith("Marker") for b in blocking) else "Treffer stehen in der Blockliste.",
        "",
        "## Hinweise",
    ]
    report_lines += [f"- {w}" for w in warnings] or ["- keine"]
    report_lines += ["", "## Blockaden"]
    report_lines += [f"- {b}" for b in blocking] or ["- keine"]
    report = "\n".join(report_lines) + "\n"
    report_path = root / cfg["report_path"]
    report_path.parent.mkdir(parents=True, exist_ok=True)
    report_path.write_text(report, encoding="utf-8")
    sys.stdout.write(report)
    if blocking or (args.strict and warnings):
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
