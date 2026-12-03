#!/usr/bin/env python3
"""Hook-Pflicht: installierte Git-Hooks und die eine Commit-Identitaet.

Ohne gesetzten `core.hooksPath`, ohne ausfuehrbare Hook-Dateien oder mit
fremder Identitaet ist Preflight eine Blockade, kein Hinweis.
"""
from __future__ import annotations

import os
import shutil
import stat
import subprocess
import sys
import tempfile
from pathlib import Path

HOOKS = ("commit-msg", "pre-commit", "post-merge", "pre-merge-commit", "pre-push")
SOLL_NAME = "VANNON091118"
SOLL_MAIL = "vannon091118@users.noreply.github.com"


def _git(root: Path, *args: str, env: dict[str, str] | None = None) -> tuple[int, str]:
    try:
        lauf = subprocess.run(
            ["git", *args], cwd=root, capture_output=True, text=True, env=env
        )
    except OSError as exc:
        return 127, str(exc)
    return lauf.returncode, (lauf.stdout or "").strip()


def _hook_ausfuehrbar(pfad: Path) -> bool:
    if not pfad.is_file():
        return False
    if os.name == "nt":
        return True
    return bool(pfad.stat().st_mode & (stat.S_IXUSR | stat.S_IXGRP | stat.S_IXOTH))


def run(root: Path, blocking: list[str]) -> None:
    """Prueft Hooks und Identitaet; ohne Git bleibt nur der Bootstrap-Hinweis."""
    if not (root / ".git").exists():
        return
    _, hooks_path = _git(root, "config", "--get", "core.hooksPath")
    if hooks_path != ".agents_factory/hooks":
        blocking.append(
            f"Hooks nicht aktiv: core.hooksPath={hooks_path or 'nicht gesetzt'}; "
            "'make hooks' ausfuehren"
        )
    for name in HOOKS:
        pfad = root / ".agents_factory" / "hooks" / name
        if not pfad.is_file():
            blocking.append(f"Hook fehlt: .agents_factory/hooks/{name}")
        elif not _hook_ausfuehrbar(pfad):
            blocking.append(
                f"Hook nicht ausfuehrbar: .agents_factory/hooks/{name} (chmod +x, Modus committen)"
            )
    for schluessel, soll in (("user.name", SOLL_NAME), ("user.email", SOLL_MAIL)):
        _, ist = _git(root, "config", "--get", schluessel)
        if ist != soll:
            blocking.append(
                f"Commit-Identitaet {schluessel}={ist or 'leer'} statt {soll}"
            )
    for name, soll in (
        ("GIT_AUTHOR_NAME", SOLL_NAME),
        ("GIT_COMMITTER_NAME", SOLL_NAME),
        ("GIT_AUTHOR_EMAIL", SOLL_MAIL),
        ("GIT_COMMITTER_EMAIL", SOLL_MAIL),
    ):
        wert = os.environ.get(name)
        if wert and wert != soll:
            blocking.append(f"Umgebungsvariable {name}={wert} weicht von {soll} ab")


def _test_env(home: Path) -> dict[str, str]:
    env = {key: value for key, value in os.environ.items() if not key.startswith("GIT_")}
    env.update(
        {
            "HOME": str(home),
            "GIT_CONFIG_GLOBAL": os.devnull,
            "GIT_CONFIG_SYSTEM": os.devnull,
        }
    )
    return env


def _hook_quelle() -> Path:
    return Path(__file__).resolve().parent.parent / ".agents_factory" / "hooks" / "commit-msg"


def _repo(tmp: Path, name: str = SOLL_NAME, mail: str = SOLL_MAIL) -> dict[str, str]:
    env = _test_env(tmp)
    subprocess.run(["git", "init", "-q", str(tmp)], check=True, env=env)
    for schluessel, wert in (("user.name", name), ("user.email", mail)):
        subprocess.run(["git", "-C", str(tmp), "config", schluessel, wert], check=True, env=env)
    ziel = tmp / ".agents_factory" / "hooks"
    ziel.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(_hook_quelle(), ziel / "commit-msg")
    (ziel / "commit-msg").chmod(0o755)
    return env


def _ruf(tmp: Path, env: dict[str, str], text: str, extra: dict[str, str] | None = None) -> int:
    datei = tmp / "message.txt"
    datei.write_text(text, encoding="utf-8")
    umgebung = dict(env)
    umgebung.update(extra or {})
    return subprocess.run(
        ["sh", str(tmp / ".agents_factory" / "hooks" / "commit-msg"), str(datei)],
        cwd=tmp,
        env=umgebung,
        capture_output=True,
        text=True,
    ).returncode


def self_test() -> None:
    gueltig = "Betreff\n\nWas geaendert wurde.\nWarum es geaendert wurde.\n"
    with tempfile.TemporaryDirectory() as ordner:
        tmp = Path(ordner)
        env = _repo(tmp)
        assert _ruf(tmp, env, gueltig) == 0
        assert _ruf(tmp, env, "Betreff\n\nnur eine Body-Zeile\n") == 1
        assert _ruf(tmp, env, "Betreff\n") == 1
        assert _ruf(tmp, env, gueltig + "Co-Authored-By: X <x@example.org>\n") == 1
        assert _ruf(tmp, env, "Merge branch 'main' into feature\n") == 0
        assert _ruf(tmp, env, gueltig, {"GIT_AUTHOR_NAME": "Claude Code"}) == 1
    with tempfile.TemporaryDirectory() as ordner:
        tmp = Path(ordner)
        env = _repo(tmp, name="Claude Code")
        assert _ruf(tmp, env, gueltig) == 1
    print("preflight_hooks: Selbsttest bestanden")


if __name__ == "__main__":
    if "--self-test" in sys.argv:
        self_test()
        raise SystemExit(0)
    print("Aufruf: python scripts/preflight_hooks.py --self-test")
    raise SystemExit(2)
