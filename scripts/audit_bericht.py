#!/usr/bin/env python3
"""Format und Auswertung des Auditberichts - ein Eigentuemer.

`audit_pruefen` (Formatpruefung im Preflight) und `audit_abnahme` (Schwelle)
benutzen nur diese Funktionen; keiner der beiden baut Tabellen, Koepfe oder
Belegpruefungen selbst.
"""
from __future__ import annotations

import os
import re
import shlex
import subprocess
from pathlib import Path

KATEGORIEN = (
    "Auftragstreue", "Produktvision", "Doku und Stand", "Korrektheit",
    "Mechanische Erzwingung", "Kein Parallelsystem", "Belege",
    "Sicherheit und Identitaet", "Wartbarkeit", "Lieferfaehigkeit",
)
KOPF = ("User Aufgabe", "Ergebnis letztes Audit", "Audit", "Gesamtbewertung", "Umsetzungsauftraege")
NOTE = re.compile(r"^\d{1,2}\.\d{2}$")
GESAMT = re.compile(r"Gesamt:\s*(\d{1,2}\.\d{2})\s*/\s*10\.00")
LETZTES = re.compile(r"^Letztes Audit:\s*(\S+)\s*$", re.M)
AUFTRAG = re.compile(r"^- (A-\d{2,}):\s*(\S.*)$", re.M)
STAND = re.compile(r"^Stand:\s*([0-9a-f]{7,40})\s*$", re.M)
BELEG = re.compile(r"`([^`]+)`")
EXIT = re.compile(r"Exit\s*(-?\d+)")
PROTOKOLL = re.compile(r"^- (.+?) => Exit (-?\d+)\s*$", re.M)
VORLAGE = "<!-- vorlage -->"
PR_SCHWELLE = (9.00, 8.00)
MERGE_SCHWELLE = (10.00, 9.50)
GIT_ENV = {k: v for k, v in os.environ.items() if not k.startswith("GIT_")}
ERLAUBT_NACH_STAND = ("audit/", "config/run-evidence.json", "docs/00-governance/agent-verlauf.md")


CI_DATEIEN = re.compile(
    r"(^|/)(\.github/workflows/.+\.ya?ml|\.circleci/.+\.ya?ml|"
    r"\.gitlab-ci\.ya?ml|azure-pipelines\.ya?ml|\.gitlab/ci/.+|Jenkinsfile)$",
    re.I,
)


WHITELIST_ARGV = (
    ("python3", "scripts/preflight.py"),
    ("make", "audit"),
    ("python3", "scripts/preflight_verlauf.py", "--self-test"),
    ("python3", "scripts/audit_pruefen.py", "--self-test"),
    ("python3", "scripts/audit_abnahme.py", "--self-test"),
    ("bash", "-n", "scripts/abnahme_merge.sh"),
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


def stand_gebunden(wurzel: Path, sha: str) -> str | None:
    """`Stand:` muss ein Commit sein, der von HEAD erreichbar ist."""
    if not re.fullmatch(r"[0-9a-f]{7,40}", sha):
        return f"Stand {sha} ist kein Commit-Hash"
    try:
        if subprocess.run(["git", "rev-parse", "--git-dir"], cwd=wurzel,
                          capture_output=True, env=GIT_ENV).returncode != 0:
            return None
        if subprocess.run(["git", "merge-base", "--is-ancestor", sha, "HEAD"], cwd=wurzel,
                          capture_output=True, env=GIT_ENV).returncode != 0:
            return f"Stand {sha} ist kein Vorfahr von HEAD"
    except OSError as exc:
        return f"Git nicht ausfuehrbar: {exc}"
    return None


def kein_ci(wurzel: Path) -> list[str]:
    """Kein CI im Baum: eine getrackte Workflow-Datei ist eine Blockade."""
    try:
        liste = subprocess.run(
            ["git", "ls-files"], cwd=wurzel, capture_output=True, text=True, env=GIT_ENV
        )
    except OSError as exc:
        return [f"git ls-files nicht ausfuehrbar: {exc}"]
    if liste.returncode != 0:
        return [f"git ls-files Exit {liste.returncode}"]
    return [f"CI-Konfiguration im Baum: {pfad}" for pfad in liste.stdout.splitlines() if CI_DATEIEN.search(pfad)]


def abschnitte(text: str) -> tuple[dict[str, str], list[str]]:
    out: dict[str, str] = {}
    doppelt: list[str] = []
    aktuell = ""
    for zeile in text.splitlines():
        if zeile.startswith("## "):
            aktuell = zeile[3:].strip()
            if aktuell in out:
                doppelt.append(aktuell)
            out.setdefault(aktuell, "")
            continue
        if aktuell:
            out[aktuell] += zeile + "\n"
    return out, doppelt


def auswertung(text: str, name: str) -> tuple[dict[str, float], float | None, list[str], dict[str, str]]:
    teile, doppelt = abschnitte(text)
    fehler = [f"{name}: Abschnitt '## {x}' fehlt" for x in KOPF if x not in teile]
    fehler.extend(f"{name}: Abschnitt doppelt: {x}" for x in doppelt)
    if fehler:
        return {}, None, fehler, teile
    noten: dict[str, float] = {}
    for zeile in teile["Audit"].splitlines():
        zellen = [z.strip() for z in zeile.strip("|").split("|")]
        if len(zellen) < 2 or zellen[0] not in KATEGORIEN:
            continue
        if not NOTE.match(zellen[1]) or not 0.0 <= float(zellen[1]) <= 10.0:
            fehler.append(f"{name}: {zellen[0]} Note {zellen[1]!r} ist keine Zahl 0.00-10.00")
            continue
        rest = " | ".join(zellen[2:])
        if not BELEG.search(rest) or not EXIT.search(rest):
            fehler.append(f"{name}: {zellen[0]} ohne Beleg (Kommando in Backticks und Exit <n>)")
            continue
        noten[zellen[0]] = float(zellen[1])
    for kategorie in KATEGORIEN:
        if kategorie not in noten and not any(z.startswith(f"{name}: {kategorie} ") for z in fehler):
            fehler.append(f"{name}: Kategorie fehlt: {kategorie}")
    treffer = GESAMT.search(teile["Gesamtbewertung"])
    if not treffer:
        fehler.append(f"{name}: 'Gesamt: X.XX / 10.00' fehlt")
        return noten, None, fehler, teile
    gesamt = float(treffer.group(1))
    if len(noten) == len(KATEGORIEN):
        mittel = round(sum(noten.values()) / len(noten), 2)
        if abs(gesamt - mittel) > 0.011:
            fehler.append(f"{name}: Gesamt {gesamt:.2f} passt nicht zum Mittel {mittel:.2f}")
    return noten, gesamt, fehler, teile


def berichte(wurzel: Path) -> list[Path]:
    ordner = wurzel / "audit"
    if not ordner.is_dir():
        return []
    out: list[Path] = []
    for pfad in sorted(ordner.glob("*.md")):
        if pfad.read_text(encoding="utf-8", errors="replace").lstrip().startswith(VORLAGE):
            continue
        out.append(pfad)
    return out


def stand_aktuell(wurzel: Path, stand: str) -> bool:
    """Nach dem Stand duerfen nur Bericht, Belege und Stempel geaendert sein."""
    diff = subprocess.run(
        ["git", "diff", "--name-only", stand, "HEAD"],
        cwd=wurzel, capture_output=True, text=True, env=GIT_ENV,
    )
    if diff.returncode != 0:
        return False
    geaendert = [zeile for zeile in diff.stdout.splitlines() if zeile.strip()]
    return all(any(pfad.startswith(erlaubt) for erlaubt in ERLAUBT_NACH_STAND) for pfad in geaendert)


def kette(teile: dict[str, str], stand: str, wurzel: Path, eigener: Path) -> str | None:
    """Jeder Bericht ausser dem aeltesten muss seinen Vorgaenger nennen."""
    letztes = LETZTES.search(teile["Ergebnis letztes Audit"])
    if letztes and letztes.group(1) != "keins":
        return None
    for pfad in berichte(wurzel):
        if pfad == eigener:
            continue
        fremd = STAND.search(pfad.read_text(encoding="utf-8"))
        if not fremd:
            continue
        if subprocess.run(
            ["git", "merge-base", "--is-ancestor", fremd.group(1), stand],
            cwd=wurzel, capture_output=True, env=GIT_ENV,
        ).returncode == 0:
            return f"Vorgaengerbericht {pfad.relative_to(wurzel).as_posix()} nicht genannt"
    return None


def protokoll(wurzel: Path, bericht: Path) -> tuple[dict[str, int], str | None]:
    pfad = wurzel / "audit" / "belege" / f"{bericht.stem}.txt"
    if not pfad.is_file():
        return {}, f"Belegprotokoll fehlt: {pfad.relative_to(wurzel).as_posix()}"
    eintraege = {
        cmd.strip(): int(exit_code)
        for cmd, exit_code in PROTOKOLL.findall(pfad.read_text(encoding="utf-8"))
    }
    return eintraege, None


def belege_gebunden(text: str, eintraege: dict[str, int], name: str) -> list[str]:
    fehler: list[str] = []
    for zeile in text.splitlines():
        zellen = [z.strip() for z in zeile.strip("|").split("|")] if zeile.startswith("|") else []
        if len(zellen) < 2 or zellen[0] not in KATEGORIEN:
            continue
        rest = " | ".join(zellen[2:])
        exit_match = EXIT.search(rest)
        for cmd in BELEG.findall(rest):
            if " " not in cmd and not cmd.startswith("scripts/"):
                continue
            if cmd not in eintraege:
                fehler.append(f"{name}: Beleg '{cmd}' fehlt im Protokoll")
            elif exit_match and eintraege[cmd] != int(exit_match.group(1)):
                fehler.append(f"{name}: Beleg '{cmd}' Exit {exit_match.group(1)} != Protokoll {eintraege[cmd]}")
    return fehler


def vorige(teile: dict[str, str], wurzel: Path, name: str) -> tuple[int, list[str]]:
    offen = 0
    fehler: list[str] = []
    letztes = LETZTES.search(teile["Ergebnis letztes Audit"])
    if not letztes or letztes.group(1) == "keins":
        return offen, fehler
    alt = wurzel / letztes.group(1)
    if not alt.is_file():
        return offen, [f"{name}: letztes Audit {letztes.group(1)} fehlt"]
    ergebnis = teile["Ergebnis letztes Audit"]
    for id_, _ in AUFTRAG.findall(alt.read_text(encoding="utf-8")):
        zeile = next((z for z in ergebnis.splitlines() if id_ in z), "")
        if not zeile:
            fehler.append(f"{name}: Auftrag {id_} aus dem letzten Audit fehlt")
        elif not re.search(r"\b(erledigt|offen)\b", zeile):
            fehler.append(f"{name}: Auftrag {id_} ohne Status erledigt/offen")
        elif re.search(r"\boffen\b", zeile):
            offen += 1
    return offen, fehler
