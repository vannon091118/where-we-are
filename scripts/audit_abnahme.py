#!/usr/bin/env python3
"""Abnahme: die Schwellen des Auditvertrags als Exit-Code.

Ein Bericht zaehlt nur, wenn er zu `HEAD` passt (seit seinem `Stand:` wurden
hoechstens Bericht, Belege und Stempel geaendert), die Kette zum Vorgaenger
steht und alle Belege im Protokoll belegt sind. Danach entscheidet die
Schwelle: PR 9.00/8.00, Merge 10.00/9.50, ohne offenen Vorgaengerpunkt.
"""
from __future__ import annotations

import sys
from pathlib import Path

from audit_bericht import (
    MERGE_SCHWELLE, PR_SCHWELLE, STAND, auswertung, belege_ausfuehren, berichte,
    kein_ci, protokoll, stand_aktuell, vorige,
)
from audit_pruefen import pruefen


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
    fehler = list(dict.fromkeys(fehler + pruefen(pfad, wurzel)))
    eintraege, _ = protokoll(wurzel, pfad)
    fehler = list(dict.fromkeys(fehler + belege_ausfuehren(wurzel, eintraege)))
    if fehler or gesamt is None:
        for item in fehler:
            print(f"BLOCK: {item}")
        return 1
    minimum = min(noten.values())
    schwelle = PR_SCHWELLE if stufe == "pr" else MERGE_SCHWELLE
    frei = gesamt >= schwelle[0] and minimum >= schwelle[1] and offen == 0
    print(f"{pfad.name}: Gesamt {gesamt:.2f}, Minimum {minimum:.2f}, "
          f"offene Vorgaengerpunkte {offen}; {stufe.upper()} {'frei' if frei else 'blockiert'}")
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
        bericht = (
            "## User Aufgabe\nAuftrag.\n\n## Ergebnis letztes Audit\nLetztes Audit: keins\n\n"
            f"## Audit\n| Kategorie | Note | Begruendung |\n|---|---|---|\n{zeilen}\n\n"
            "## Gesamtbewertung\nGesamt: 10.00 / 10.00\n\n"
            "## Umsetzungsauftraege\n- A-01: Nichts offen, Abnahme erteilt.\n"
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
        assert abnahme(root, "merge") == 0, "10.00 bei aktuellem Stand muss frei sein"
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
    print("audit_abnahme: Selbsttest bestanden")


if __name__ == "__main__":
    sys.exit(abnahme(Path(__file__).resolve().parent.parent, sys.argv[1] if len(sys.argv) > 1 else "merge"))
