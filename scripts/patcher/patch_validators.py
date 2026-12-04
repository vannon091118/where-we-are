#!/usr/bin/env python3
"""Sprachpruefungen fuer Patchinhalte. C bleibt ohne nativen Lauf NATIVE_REQUIRED."""
from __future__ import annotations

import argparse
import ast
import html.parser
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

from patch_guards import FRIST, MAX_BYTES, make_syntax
from patch_guards import laufen as _laufen
from patch_guards import pfad_ok as _pfad_ok

PASS = "PASS"
BLOCK = "BLOCK"
NATIVE = "NATIVE_REQUIRED"
TOOL = "TOOLCHAIN_REQUIRED"
UNSUP = "UNSUPPORTED"
RANG = {PASS: 0, UNSUP: 1, TOOL: 2, NATIVE: 3, BLOCK: 4}
SPRACHE = {
    ".py": "python", ".json": "json", ".md": "markdown", ".html": "html",
    ".htm": "html", ".c": "c", ".h": "c", ".js": "js", ".mjs": "js",
    ".yml": "yaml", ".yaml": "yaml", ".ps1": "powershell",
}
VOID = {"area", "base", "br", "col", "embed", "hr", "img", "input", "link",
        "meta", "param", "source", "track", "wbr"}
LINK = re.compile(r"\]\(([^)\s]+?)(?:\s+\"[^\"]*\")?\)")
KOPF = re.compile(r"^#{1,6}\s+\S", re.MULTILINE)
ANKER = re.compile(r"\]\(([^)\s]*)#([^)\s]+)\)")


def sprache(rel: str) -> str:
    name = Path(rel).name
    if Path(rel).suffix.lower() == ".sh":
        return "bash"
    if name in ("Makefile", "GNUmakefile") or rel.endswith(".mk"):
        return "make"
    return SPRACHE.get(Path(rel).suffix.lower(), "unbekannt")


def befund(rel: str, sprache_: str, status: str, code: str, meldung: str) -> dict:
    return {"path": rel, "language": sprache_, "status": status,
            "findings": [{"code": code, "message": meldung}]}


def _modul_da(basis: Path, teile: list[str]) -> bool:
    ziel = basis.joinpath(*teile)
    return ziel.with_suffix(".py").is_file() or (ziel / "__init__.py").is_file()


def _aufloesbar(root: Path, datei: Path, name: str) -> bool:
    teile = name.split(".")
    top = teile[0]
    basen = [root, root / "scripts", datei.parent, datei.parent.parent]
    lokal = [b for b in basen if (b / top).is_dir() or (b / f"{top}.py").is_file()]
    if not lokal:
        return True
    return any(_modul_da(basis, teile) for basis in lokal)


def _python(rel: str, text: str, root: Path) -> dict:
    try:
        baum = ast.parse(text)
    except SyntaxError as exc:
        return befund(rel, "python", BLOCK, "python_syntax", f"Zeile {exc.lineno}: {exc.msg}")
    fehler: list[str] = []
    for knoten in ast.walk(baum):
        namen: list[str] = []
        if isinstance(knoten, ast.Import):
            namen = [a.name for a in knoten.names]
        elif isinstance(knoten, ast.ImportFrom):
            if knoten.level:
                basis = Path(rel).parent
                for _ in range(knoten.level - 1):
                    basis = basis / ".."
                modul = knoten.module or ""
                if modul and not _modul_da(Path(os.path.normpath(root / basis)), modul.split(".")):
                    fehler.append(f"relativer Import fehlt: {modul}")
                continue
            if knoten.module:
                namen = [knoten.module]
        for name in namen:
            if not _aufloesbar(root, Path(rel), name):
                fehler.append(f"lokales Modul fehlt: {name}")
    if fehler:
        return {"path": rel, "language": "python", "status": BLOCK,
                "findings": [{"code": "python_import", "message": m} for m in sorted(set(fehler))]}
    return befund(rel, "python", PASS, "python_syntax", "Syntax und lokale Importe aufloesbar")


def _slug(text: str) -> str:
    return re.sub(r"[\s_]+", "-", re.sub(r"[^\w\s-]", "", text.strip().lower(), flags=re.UNICODE)).strip("-")


def _ueberschriften(text: str) -> set[str]:
    return {_slug(treffer.group(1)) for treffer in
            re.finditer(r"^#{1,6}\s+(.+?)\s*$", text, re.MULTILINE)}


def _makefile(rel: str, daten: bytes, root: Path) -> dict:
    if not (make := shutil.which("make")):
        return befund(rel, "make", TOOL, "toolchain", "make fehlt; keine Pruefung moeglich")
    with tempfile.TemporaryDirectory(prefix="wpatch-make-") as tmp:
        (Path(tmp) / "Makefile").write_bytes(daten)
        lauf = _laufen([make, "-f", "Makefile", "-p", "-n", "-r", "-R", "--no-print-directory"],
                       cwd=tmp, env={"PATH": os.environ.get("PATH", "")})
    if lauf is None:
        return befund(rel, "make", BLOCK, "timeout", f"make brach nach {FRIST}s ab")
    text = (lauf[2] or lauf[1]).strip()
    if make_syntax(text):
        return befund(rel, "make", BLOCK, "make_syntax", text[-300:])
    return befund(rel, "make", PASS, "make_syntax", "make parst die Datei")


def _markdown(rel: str, text: str, vorhanden: set[str]) -> dict:
    fehler: list[dict] = []
    if not KOPF.search(text):
        fehler.append({"code": "markdown_structure", "message": "keine Ueberschrift"})
    for ziel in LINK.findall(text):
        ziel = ziel.split("#", 1)[0]
        if not ziel or "://" in ziel or ziel.startswith(("mailto:", "#")):
            continue
        if ziel.startswith("/"):
            fehler.append({"code": "markdown_link", "message": f"absoluter Link: {ziel}"})
            continue
        pfad = os.path.normpath(os.path.join(os.path.dirname(rel), ziel)).replace("\\", "/")
        if pfad.startswith(".."):
            fehler.append({"code": "markdown_link", "message": f"Link verlaesst die Wurzel: {ziel}"})
        elif pfad.endswith("/") or pfad == ".":
            if not any(p.startswith(pfad.rstrip("/") + "/") for p in vorhanden):
                fehler.append({"code": "markdown_link", "message": f"Verzeichnis fehlt: {ziel}"})
        elif pfad not in vorhanden:
            fehler.append({"code": "markdown_link", "message": f"Linkziel fehlt: {ziel}"})
    hinweise: list[dict] = []
    eigene = _ueberschriften(text)
    for pfadteil, anker in ANKER.findall(text):
        if "://" in pfadteil:
            continue
        ziel_pfad = rel if not pfadteil else os.path.normpath(
            os.path.join(os.path.dirname(rel), pfadteil)).replace("\\", "/")
        if ziel_pfad != rel:
            hinweise.append({"code": "anchor_unchecked",
                             "message": f"Anker in fremder Datei nicht geprueft: {pfadteil}#{anker}"})
        elif anker not in eigene:
            fehler.append({"code": "markdown_anchor", "message": f"Anker fehlt: #{anker}"})
    status = BLOCK if fehler else PASS
    return {"path": rel, "language": "markdown", "status": status,
            "findings": fehler or hinweise or [{"code": "markdown_structure",
                                                "message": "Ueberschrift, Links und Anker geprueft"}]}


class _Baum(html.parser.HTMLParser):
    def __init__(self) -> None:
        super().__init__(convert_charrefs=True)
        self.stapel: list[str] = []
        self.fehler: list[str] = []

    def handle_starttag(self, tag: str, attrs) -> None:
        if tag not in VOID:
            self.stapel.append(tag)

    def handle_endtag(self, tag: str) -> None:
        if tag in VOID:
            return
        if not self.stapel or self.stapel[-1] != tag:
            self.fehler.append(f"Schlusstag ohne Oeffnung: {tag}")
            return
        self.stapel.pop()


def _html(rel: str, text: str) -> dict:
    parser = _Baum()
    try:
        parser.feed(text)
        parser.close()
    except Exception as exc:
        return befund(rel, "html", BLOCK, "html_syntax", f"{type(exc).__name__}: {exc}")
    fehler = list(parser.fehler)
    if parser.stapel:
        fehler.append(f"nicht geschlossen: {', '.join(parser.stapel[:4])}")
    status = BLOCK if fehler else PASS
    return {"path": rel, "language": "html", "status": status,
            "findings": [{"code": "html_syntax", "message": m} for m in fehler]
            or [{"code": "html_syntax", "message": "Tags ausgeglichen"}]}


def _javascript(rel: str, daten: bytes) -> dict:
    node = os.environ.get("NODE") or _welches("node")
    if not node:
        return befund(rel, "js", TOOL, "node_missing", "node nicht verfuegbar, node --check nicht ausfuehrbar")
    suffix = ".mjs" if rel.endswith(".mjs") else ".js"
    with tempfile.NamedTemporaryFile("wb", suffix=suffix, delete=False) as datei:
        datei.write(daten)
        pfad = Path(datei.name)
    try:
        lauf = _laufen([node, "--check", str(pfad)])
    finally:
        pfad.unlink(missing_ok=True)
    if lauf is None:
        return befund(rel, "js", BLOCK, "timeout", f"node --check brach nach {FRIST}s ab")
    if lauf[0] != 0:
        meldung = (lauf[2] or lauf[1]).strip().splitlines()[-1:] or ["node --check fehlgeschlagen"]
        return befund(rel, "js", BLOCK, "js_syntax", meldung[0])
    return befund(rel, "js", PASS, "js_syntax", "node --check bestanden")


def _welches(name: str) -> str | None:
    from shutil import which
    return which(name)


def _json(rel: str, text: str) -> dict:
    try:
        json.loads(text)
    except json.JSONDecodeError as exc:
        return befund(rel, "json", BLOCK, "json_syntax", f"Zeile {exc.lineno}: {exc.msg}")
    return befund(rel, "json", PASS, "json_syntax", "JSON parsed")


def pruefe(rel: str, daten: bytes, root: Path, vorhanden: set[str], native_c: bool = False) -> dict:
    sprache_ = sprache(rel)
    if not _pfad_ok(rel):
        return befund(rel, sprache_, BLOCK, "path_escape",
                      "Pfad ist absolut oder verlaesst die Wurzel; Inhalt nicht angefasst")
    if len(daten) > MAX_BYTES:
        return befund(rel, sprache_, BLOCK, "zu_gross",
                      f"{len(daten)} Byte ueber der Grenze von {MAX_BYTES} Byte")
    if b"\x00" in daten:
        return befund(rel, sprache_, BLOCK, "binary_content", "NUL-Byte im Inhalt; kein Textpatch")
    if sprache_ == "c":
        if native_c:
            return befund(rel, "c", PASS, "native_build", "nativer Build im Sandkasten bestanden")
        return befund(rel, "c", NATIVE, "native_build",
                      "C11 braucht den echten Compiler; hier nicht ausgefuehrt")
    if sprache_ in ("yaml", "powershell"):
        werkzeug = "PyYAML" if sprache_ == "yaml" else "pwsh"
        return befund(rel, sprache_, TOOL, "toolchain", f"{werkzeug} fehlt; keine Pruefung moeglich")
    if sprache_ == "bash":
        bash = shutil.which("bash")
        if not bash:
            return befund(rel, "bash", TOOL, "toolchain", "bash fehlt; keine Pruefung moeglich")
        with tempfile.NamedTemporaryFile("wb", suffix=".sh", delete=False) as handle:
            handle.write(daten)
            pfad = handle.name
        try:
            lauf = _laufen([bash, "-n", pfad])
        finally:
            os.unlink(pfad)
        if lauf is None:
            return befund(rel, "bash", BLOCK, "timeout", f"bash -n brach nach {FRIST}s ab")
        if lauf[0] != 0:
            return befund(rel, "bash", BLOCK, "bash_syntax", (lauf[2] or lauf[1]).strip()[-300:])
        return befund(rel, "bash", PASS, "bash_syntax", "bash -n bestanden")
    if sprache_ == "make":
        return _makefile(rel, daten, root)
    if sprache_ == "unbekannt":
        return befund(rel, "unbekannt", UNSUP, "unknown_type", "kein Validator fuer diese Endung")
    try:
        text = daten.decode("utf-8")
    except UnicodeDecodeError:
        return befund(rel, sprache_, BLOCK, "encoding", "Textdatei ist nicht UTF-8")
    if sprache_ == "python":
        return _python(rel, text, root)
    if sprache_ == "json":
        return _json(rel, text)
    if sprache_ == "markdown":
        return _markdown(rel, text, vorhanden)
    if sprache_ == "html":
        return _html(rel, text)
    return _javascript(rel, daten)


def gesamtzustand(ergebnisse: list[dict]) -> str:
    status = PASS
    for ergebnis in ergebnisse:
        if RANG[ergebnis["status"]] > RANG[status]:
            status = ergebnis["status"]
    return status


def pruefe_eintraege(eintraege: list[dict], root: Path, vorhanden: set[str], native_c: bool = False) -> list[dict]:
    ergebnisse: list[dict] = []
    for eintrag in eintraege:
        if eintrag["op"] == "DELETE":
            ergebnisse.append(befund(eintrag["path"], sprache(eintrag["path"]), PASS,
                                     "delete", "Loeschung ohne Inhalt"))
            continue
        daten = eintrag.get("daten")
        if daten is None:
            ergebnisse.append(befund(eintrag["path"], sprache(eintrag["path"]), BLOCK,
                                     "missing_content", "kein Inhalt gestaged"))
            continue
        ergebnisse.append(pruefe(eintrag["path"], daten, root, vorhanden, native_c))
    return ergebnisse


def vorhandene_dateien(root: Path) -> set[str]:
    gefunden: set[str] = set()
    for basis, verzeichnisse, dateien in os.walk(root):
        verzeichnisse[:] = [v for v in verzeichnisse if v not in (".git", "node_modules", "build", "__pycache__", ".venv")]
        for name in dateien:
            gefunden.add(Path(os.path.relpath(os.path.join(basis, name), root)).as_posix())
    return gefunden


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Sprachpruefung einzeln ausfuehren")
    parser.add_argument("--probe", required=True, help="Pfad, dessen Endung geprueft wird")
    parser.add_argument("--root", default=".")
    args = parser.parse_args(argv)
    root = Path(args.root).resolve()
    daten = b"" if not (root / args.probe).is_file() else (root / args.probe).read_bytes()
    ergebnis = pruefe(args.probe, daten, root, vorhandene_dateien(root))
    print(json.dumps(ergebnis, ensure_ascii=False, indent=2))
    return 0 if ergebnis["status"] == PASS else 1


def self_test() -> None:
    assert sprache("a/b.py") == "python" and sprache("Makefile") == "make"
    assert _pfad_ok("a/b.py") and not _pfad_ok("../evil.c") and not _pfad_ok("/abs/x.json")
    assert not _pfad_ok("C:/x.py") and not _pfad_ok("a/../../b.md")
    assert gesamtzustand([{"status": PASS}, {"status": NATIVE}]) == NATIVE
    assert _json("x.json", "{}")["status"] == PASS
    assert _json("x.json", "{")["status"] == BLOCK


if __name__ == "__main__":
    self_test()
    sys.exit(main())
