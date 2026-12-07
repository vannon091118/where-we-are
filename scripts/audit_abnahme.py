#!/usr/bin/env python3
"""Abnahme: die Schwellen des Auditvertrags als Exit-Code.

Ein Bericht zaehlt nur, wenn er zu `HEAD` passt (seit seinem `Stand:` wurden
hoechstens Bericht, Belege und Stempel geaendert), die Kette zum Vorgaenger
steht und alle Belege im Protokoll belegt sind. Danach entscheidet die
Schwelle: PR und Merge 8.00/7.00, ohne offenen Vorgaengerpunkt.
"""
from __future__ import annotations

import contextlib
import io
import json
import re
import shlex
import subprocess
import sys
from datetime import date
from pathlib import Path

from audit_bericht import (
    AUFTRAG, GIT_ENV, LETZTES, MERGE_SCHWELLE, PR_SCHWELLE, STAND, auswertung,
    berichte, kein_ci, protokoll, stand_aktuell, vorige,
)
from audit_pruefen import pruefen

AUSNAHMEN = "config/audit-ausnahmen.json"
INHABER = "VANNON091118"
MAX_AUSNAHMEN = 5

WHITELIST_ARGV = (
    ("python3", "scripts/preflight.py"),
    ("make", "audit"),
    ("python3", "scripts/preflight_verlauf.py", "--self-test"),
    ("python3", "scripts/audit_pruefen.py", "--self-test"),
    ("python3", "scripts/audit_abnahme.py", "--self-test"),
    ("bash", "-n", "scripts/abnahme_merge.sh"),
    ("bash", "-n", "scripts/key-eintragen.sh"),
    ("git", "ls-files"),
    ("git", "status"),
    ("git", "status", "--porcelain"),
    ("git", "status", "--short"),
)
SHELL_META = (";", "|", "&", ">", "<", "$", "`", "\n", "\\\\")
MAX_BELEGE = 40


def _beleg_token(token: str) -> bool:
    """Ein Argument ohne Option, Zuweisung oder Metazeichen."""
    return bool(token) and not token.startswith("-") and "=" not in token


def beleg_argv(cmd: str) -> tuple[list[str] | None, str | None]:
    """Zerlegt eine Belegzeile in Argumente; alles andere ist keine Belegzeile."""
    if any(zeichen in cmd for zeichen in SHELL_META):
        return None, f"Beleg '{cmd}' enthaelt Shell-Metazeichen"
    try:
        argv = shlex.split(cmd)
    except ValueError as exc:
        return None, f"Beleg '{cmd}' nicht zerlegbar ({exc})"
    if not argv:
        return None, "leere Belegzeile"
    if tuple(argv) in WHITELIST_ARGV:
        return argv, None
    if argv[0] == "git" and len(argv) >= 2:
        rest = argv[2:]
        if argv[1] == "show" and rest[:1] == ["--stat"] and all(_beleg_token(t) for t in rest[1:]):
            return argv, None
        if argv[1] == "rev-parse" and rest and all(
            t in ("--short", "--verify") or _beleg_token(t) for t in rest
        ):
            return argv, None
        if argv[1] == "log" and all(
            t == "--oneline" or re.fullmatch(r"-\d+", t) for t in rest
        ):
            return argv, None
        if argv[1] == "config" and len(rest) >= 2 and rest[0] in ("--get", "--get-regexp"):
            return argv, None
        if argv[1] == "config" and rest[:1] == ["--list"]:
            return argv, None
    if argv[0] == "grep":
        return argv, None
    return None, f"Beleg '{cmd}' steht nicht auf der Whitelist"


def belege_ausfuehren(wurzel: Path, eintraege: dict[str, int]) -> list[str]:
    """Fuehrt jede Protokollzeile als Argumentvektor aus und vergleicht den Exit."""
    fehler: list[str] = []
    if len(eintraege) > MAX_BELEGE:
        fehler.append(f"Protokoll hat {len(eintraege)} Zeilen (max {MAX_BELEGE})")
    for cmd, soll in eintraege.items():
        argv, problem = beleg_argv(cmd)
        if problem:
            fehler.append(problem)
            continue
        try:
            ist = subprocess.run(
                argv, cwd=wurzel, capture_output=True, text=True,
                env=GIT_ENV, timeout=300,
            ).returncode
        except (OSError, subprocess.SubprocessError) as exc:
            fehler.append(f"Beleg '{cmd}' nicht ausfuehrbar ({exc.__class__.__name__})")
            continue
        if ist != soll:
            fehler.append(f"Beleg '{cmd}' Exit {ist} != Protokoll {soll}")
    return fehler


def offene_ids(teile: dict[str, str], wurzel: Path) -> set[str]:
    """Die offenen Auftraege des Vorgaengerberichts, namentlich."""
    ergebnis = teile.get("Ergebnis letztes Audit", "")
    treffer = LETZTES.search(ergebnis)
    if not treffer or treffer.group(1) == "keins":
        return set()
    alt = wurzel / treffer.group(1)
    if not alt.is_file():
        return set()
    offen: set[str] = set()
    for id_, _ in AUFTRAG.findall(alt.read_text(encoding="utf-8")):
        zeile = next((z for z in ergebnis.splitlines() if z.startswith(f"- {id_}:")), "")
        if re.search(r"\boffen\b", zeile):
            offen.add(id_)
    return offen


def _datum(text: object) -> date | None:
    try:
        return date.fromisoformat(str(text or ""))
    except ValueError:
        return None


def lade_ausnahmen(wurzel: Path, offen: set[str]) -> tuple[dict[str, str], list[str]]:
    """Ausnahmen des Inhabers: nur wirklich offene Punkte, mit Grund und Datum."""
    pfad = wurzel / AUSNAHMEN
    if not pfad.is_file():
        return {}, []
    try:
        daten = json.loads(pfad.read_text(encoding="utf-8"))
    except (OSError, UnicodeDecodeError, json.JSONDecodeError):
        return {}, [f"{AUSNAHMEN}: nicht lesbar"]
    fehler: list[str] = []
    if daten.get("von") != INHABER:
        fehler.append(f"{AUSNAHMEN}: 'von' muss {INHABER} sein")
    if not re.fullmatch(r"\d{4}-\d{2}-\d{2}", str(daten.get("am") or "")):
        fehler.append(f"{AUSNAHMEN}: 'am' muss JJJJ-MM-TT sein")
    punkte = daten.get("punkte")
    if not isinstance(punkte, dict) or not punkte:
        return {}, fehler + [f"{AUSNAHMEN}: 'punkte' fehlt oder ist leer"]
    if len(punkte) > MAX_AUSNAHMEN:
        fehler.append(f"{AUSNAHMEN}: hoechstens {MAX_AUSNAHMEN} Punkte")
    ergebnis: dict[str, str] = {}
    for id_, eintrag in punkte.items():
        if not re.fullmatch(r"A-\d{2,}", str(id_)):
            fehler.append(f"{AUSNAHMEN}: '{id_}' ist keine Auftrags-ID")
        elif id_ not in offen:
            fehler.append(f"{AUSNAHMEN}: {id_} ist im Vorgaengerbericht nicht offen")
        if not isinstance(eintrag, dict):
            fehler.append(f"{AUSNAHMEN}: {id_} braucht 'grund' und 'bis'")
            continue
        grund = str(eintrag.get("grund") or "").strip()
        if len(grund) < 20:
            fehler.append(f"{AUSNAHMEN}: {id_} braucht einen Grund (mindestens 20 Zeichen)")
        bis = _datum(eintrag.get("bis"))
        if bis is None:
            fehler.append(f"{AUSNAHMEN}: {id_} braucht 'bis' als JJJJ-MM-TT")
        elif bis < date.today():
            fehler.append(
                f"{AUSNAHMEN}: {id_} ist am {bis.isoformat()} abgelaufen; "
                "Ausnahme erneuern oder Punkt schliessen"
            )
        else:
            ergebnis[id_] = grund
    return (ergebnis if not fehler else {}), fehler


def abnahme(wurzel: Path, stufe: str) -> int:
    ci = kein_ci(wurzel)
    if ci:
        for item in ci:
            print(f"BLOCK: {item}")
        return 1
    kandidaten = []
    for pfad in berichte(wurzel):
        stand = STAND.search(pfad.read_text(encoding="utf-8"))
        if stand and stand_aktuell(wurzel, stand.group(1)):
            kandidaten.append(pfad)
    if not kandidaten:
        print("BLOCK: kein Bericht fuer HEAD; 'Stand:' muss der aktuelle Stand sein und "
              "seither duerfen nur audit/, Belege und Stempel geaendert sein")
        return 1
    pfad = max(kandidaten, key=lambda p: STAND.search(p.read_text(encoding="utf-8")).group(1))
    text = pfad.read_text(encoding="utf-8")
    noten, gesamt, fehler, teile = auswertung(text, pfad.name)
    offen, _ = vorige(teile, wurzel, pfad.name)
    ausnahmen, ausnahme_fehler = lade_ausnahmen(wurzel, offene_ids(teile, wurzel))
    fehler = list(dict.fromkeys(fehler + ausnahme_fehler + pruefen(pfad, wurzel)))
    eintraege, _ = protokoll(wurzel, pfad)
    fehler = list(dict.fromkeys(fehler + belege_ausfuehren(wurzel, eintraege)))
    if fehler or gesamt is None:
        for item in fehler:
            print(f"BLOCK: {item}")
        return 1
    minimum = min(noten.values())
    schwelle = PR_SCHWELLE if stufe == "pr" else MERGE_SCHWELLE
    offen_rest = offen - len(ausnahmen)
    frei = gesamt >= schwelle[0] and minimum >= schwelle[1] and offen_rest == 0
    zusatz = f" (Ausnahme: {', '.join(sorted(ausnahmen))})" if ausnahmen else ""
    namen = f" [{', '.join(sorted(offene_ids(teile, wurzel)))}]" if offen else ""
    print(f"{pfad.name}: Gesamt {gesamt:.2f}, Minimum {minimum:.2f}, "
          f"offene Vorgaengerpunkte {offen}{namen}{zusatz}; {stufe.upper()} {'frei' if frei else 'blockiert'}")
    return 0 if frei else 1


def self_test() -> None:
    import subprocess
    import tempfile

    from audit_bericht import KATEGORIEN, VORLAGE

    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        env = {k: v for k, v in __import__("os").environ.items() if not k.startswith("GIT_")}
        (root / "audit" / "belege").mkdir(parents=True)
        (root / "scripts").mkdir()

        def git(*args: str) -> str:
            return subprocess.run(
                ["git", *args], cwd=root, capture_output=True, text=True, check=True, env=env
            ).stdout.strip()

        git("init", "-q")
        git("config", "user.name", "Probe")
        git("config", "user.email", "probe@example.invalid")
        (root / "scripts" / "gate.py").write_text("print('ok')\n", encoding="utf-8")
        (root / "audit" / "belege" / "probe.txt").write_text(
            "- git status --porcelain => Exit 0\n", encoding="utf-8"
        )
        zeilen = "\n".join(f"| {k} | 10.00 | `git status --porcelain` Exit 0 |" for k in KATEGORIEN)
        auftrag = (
            "- A-01: Abnahme in `scripts/abnahme_merge.sh` belegen: Gate, Schwelle "
            "und Merge ausfuehren, Bericht mit `Stand:` committen; "
            "Beleg: `git status --porcelain` Exit 0."
        )
        bericht = (
            "## User Aufgabe\nAuftrag.\n\n"
            "## Ergebnis letztes Audit\nLetztes Audit: keins\nOffene Punkte: 0\n\n"
            f"## Audit\n| Kategorie | Note | Begruendung |\n|---|---|---|\n{zeilen}\n\n"
            "## Gesamtbewertung\nGesamt: 10.00 / 10.00\n\n"
            f"## Umsetzungsauftraege\n{auftrag}\n"
        )
        datei = root / "audit" / "probe.md"
        datei.write_text(bericht, encoding="utf-8")
        git("add", "-A")
        git("commit", "-qm", "Basis")
        basis = git("rev-parse", "HEAD")
        datei.write_text(bericht.replace("## User Aufgabe\n", f"## User Aufgabe\nStand: {basis}\n"),
                         encoding="utf-8")
        git("add", "-A")
        git("commit", "-qm", "Bericht")
        assert abnahme(root, "merge") == 0, "8.00 bei aktuellem Stand muss frei sein"
        # A-44: der ganze Abnahmeweg, nicht nur die Hilfsfunktion.
        (root / "audit" / "belege" / "probe.txt").write_text(
            "- git status --porcelain => Exit 1\n", encoding="utf-8"
        )
        git("add", "-A")
        git("commit", "-qm", "Beleg gefaelscht")
        ausgabe = io.StringIO()
        with contextlib.redirect_stdout(ausgabe):
            assert abnahme(root, "merge") == 1
        assert "!= Protokoll 1" in ausgabe.getvalue(), ausgabe.getvalue()
        (root / "audit" / "belege" / "probe.txt").write_text(
            "- git status --porcelain => Exit 0\n", encoding="utf-8"
        )
        git("add", "-A")
        git("commit", "-qm", "Beleg wieder echt")
        (root / "scripts" / "gate.py").write_text("print('anders')\n", encoding="utf-8")
        git("add", "-A")
        git("commit", "-qm", "Code nach Bericht")
        assert abnahme(root, "merge") == 1, "Code nach dem Stand muss blocken"
        assert abnahme(root, "pr") == 1
        (root / "audit" / "vorlage.md").write_text(
            VORLAGE + "\n## User Aufgabe\n", encoding="utf-8"
        )
        assert abnahme(root, "pr") == 1
        # A-41: Protokoll wird ausgefuehrt, nicht geglaubt.
        assert belege_ausfuehren(root, {"git status --porcelain": 1}) == [
            "Beleg 'git status --porcelain' Exit 0 != Protokoll 1"
        ]
        assert belege_ausfuehren(root, {"git status --porcelain": 0}) == []
        assert belege_ausfuehren(root, {"rm -rf /": 0}) == [
            "Beleg 'rm -rf /' steht nicht auf der Whitelist"
        ]
        for verboten in ("git status --porcelain; exit 7",
                         "git config core.hooksPath /dev/null",
                         "git show --output=/tmp/x HEAD:README.md",
                         "rg --pre=/bin/sh --version"):
            assert any("Whitelist" in item or "Shell-Metazeichen" in item
                       for item in belege_ausfuehren(root, {verboten: 0})), verboten
        assert belege_ausfuehren(root, {"git rev-parse --short HEAD": 0}) == []
        assert belege_ausfuehren(root, {"git show --stat HEAD": 0}) == []
        # A-82: eine Ausnahme braucht ein Ablaufdatum, ein abgelaufenes blockt.
        (root / "config").mkdir(exist_ok=True)
        ausnahmen = root / "config" / "audit-ausnahmen.json"
        ohne_bis = {"von": INHABER, "am": "2026-12-04",
                    "punkte": {"A-01": "Grund ohne Ablauf, zwanzig Zeichen"}}
        ausnahmen.write_text(json.dumps(ohne_bis), encoding="utf-8")
        assert any("'bis'" in item for item in lade_ausnahmen(root, {"A-01"})[1])
        alt = {"von": INHABER, "am": "2026-12-04",
               "punkte": {"A-01": {"grund": "Ein Grund mit mehr als zwanzig Zeichen",
                                   "bis": "2020-01-01"}}}
        ausnahmen.write_text(json.dumps(alt), encoding="utf-8")
        assert any("abgelaufen" in item for item in lade_ausnahmen(root, {"A-01"})[1])
        gut = {"von": INHABER, "am": "2026-12-04",
               "punkte": {"A-01": {"grund": "Ein Grund mit mehr als zwanzig Zeichen",
                                   "bis": "2099-12-31"}}}
        ausnahmen.write_text(json.dumps(gut), encoding="utf-8")
        assert lade_ausnahmen(root, {"A-01"}) == (
            {"A-01": "Ein Grund mit mehr als zwanzig Zeichen"}, []
        ), lade_ausnahmen(root, {"A-01"})
        ausnahmen.unlink()
        (root / "config").rmdir()
    print("audit_abnahme: Selbsttest bestanden")


if __name__ == "__main__":
    if "--self-test" in sys.argv:
        self_test()
        sys.exit(0)
    sys.exit(abnahme(Path(__file__).resolve().parent.parent, sys.argv[1] if len(sys.argv) > 1 else "merge"))
