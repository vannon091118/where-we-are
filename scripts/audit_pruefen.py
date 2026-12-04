#!/usr/bin/env python3
"""Auditvertrag: Formatpruefung im Preflight und CLI.

Der Eigentuemer des Formats ist `audit_bericht`; die Abnahme liegt in
`audit_abnahme`. Dieses Modul prueft jeden Bericht unter `audit/`: Abschnitte,
zehn Kategorien, Noten 0.00-10.00, Mittel, Beleg je Zeile gegen das
Protokoll, `Stand:`, Kette zum Vorgaenger und den Abgleich mit den Auftraegen
des letzten Audits.
"""
from __future__ import annotations

import argparse
import sys
from pathlib import Path

from audit_bericht import (
    AUFTRAG, GESAMT, KATEGORIEN, STAND, ausfuehrlich, auswertung,
    belege_gebunden, berichte, detail_pflicht, kette, kein_ci, protokoll,
    stand_gebunden, vorige,
)


def pruefen(pfad: Path, wurzel: Path) -> list[str]:
    rel = pfad.relative_to(wurzel).as_posix()
    if pfad.name.startswith("9999"):
        return [f"{rel}: Probebericht (Dateiname 9999*) zaehlt nicht als Audit"]
    text = pfad.read_text(encoding="utf-8")
    stand = STAND.search(text)
    if not stand:
        return [f"{rel}: 'Stand: <sha>' fehlt"]
    gebunden = stand_gebunden(wurzel, stand.group(1))
    if gebunden:
        return [f"{rel}: {gebunden}"]
    detail = detail_pflicht(wurzel, stand.group(1))
    _, gesamt, fehler, teile = auswertung(text, rel)
    if fehler:
        return list(dict.fromkeys(fehler))
    _, vorige_fehler = vorige(teile, wurzel, rel, detail)
    fehler.extend(vorige_fehler)

    auftraege = AUFTRAG.findall(teile["Umsetzungsauftraege"])
    if not auftraege and gesamt is not None and gesamt < 10.0:
        fehler.append(f"{rel}: Gesamt unter 10.00 verlangt mindestens einen Auftrag (A-NN)")
    for id_, satz in auftraege:
        if len(satz.strip()) < 12:
            fehler.append(f"{rel}: Auftrag {id_} ist kein umsetzbarer Satz")
        elif detail and not ausfuehrlich(satz):
            fehler.append(
                f"{rel}: Auftrag {id_} ist keine ausfuehrliche Umsetzung "
                "(was, wo, wie, Beleg)"
            )

    kettenfehler = kette(teile, stand.group(1), wurzel, pfad)
    if kettenfehler:
        fehler.append(f"{rel}: {kettenfehler}")

    eintraege, protokollfehler = protokoll(wurzel, pfad)
    if protokollfehler:
        fehler.append(f"{rel}: {protokollfehler}")
    else:
        fehler.extend(belege_gebunden(text, eintraege, rel))
    return list(dict.fromkeys(fehler))


def check(wurzel: Path, blocking: list[str]) -> None:
    import subprocess

    blocking.extend(kein_ci(wurzel))
    for pfad in berichte(wurzel):
        try:
            blocking.extend(pruefen(pfad, wurzel))
        except (OSError, UnicodeDecodeError) as exc:
            blocking.append(f"{pfad.name}: unlesbar ({exc.__class__.__name__})")


def self_test() -> None:
    import subprocess
    import tempfile

    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        env = {k: v for k, v in __import__("os").environ.items() if not k.startswith("GIT_")}
        (root / "audit" / "belege").mkdir(parents=True)
        subprocess.run(["git", "init", "-q"], cwd=root, check=True, env=env)
        subprocess.run(["git", "config", "user.name", "Probe"], cwd=root, check=True, env=env)
        subprocess.run(["git", "config", "user.email", "p@example.invalid"], cwd=root, check=True, env=env)
        subprocess.run(["git", "commit", "-q", "--allow-empty", "-m", "Basis"], cwd=root, check=True, env=env)
        sha0 = subprocess.run(["git", "rev-parse", "HEAD"], cwd=root, capture_output=True, text=True, env=env).stdout.strip()
        zeilen = "\n".join(f"| {k} | 10.00 | `make audit` Exit 0 |" for k in KATEGORIEN)
        auftrag = (
            "- A-01: Abnahme in `scripts/audit_pruefen.py` belegen: Selbsttest und "
            "Abnahme ausfuehren, Bericht mit `Stand:` committen; Beleg: `make audit` Exit 0."
        )
        gut = (
            f"## User Aufgabe\nStand: {sha0}\nAuftrag.\n\n"
            "## Ergebnis letztes Audit\nLetztes Audit: keins\nOffene Punkte: 0\n\n"
            f"## Audit\n| Kategorie | Note | Begruendung |\n|---|---|---|\n{zeilen}\n\n"
            "## Gesamtbewertung\nGesamt: 10.00 / 10.00\n\n"
            f"## Umsetzungsauftraege\n{auftrag}\n"
        )
        datei = root / "audit" / "test.md"
        datei.write_text(gut, encoding="utf-8")
        assert pruefen(datei, root) == ["audit/test.md: Belegprotokoll fehlt: audit/belege/test.txt"]
        (root / "audit" / "belege" / "test.txt").write_text("- make audit => Exit 0\n", encoding="utf-8")
        assert pruefen(datei, root) == [], pruefen(datei, root)
        for kaputt, erwartet in (
            (gut.replace("| Korrektheit | 10.00 |", "| Korrektheit | 11.00 |"), "Korrektheit"),
            (gut.replace("Gesamt: 10.00", "Gesamt: 9.00"), "Mittel"),
            (gut.replace("## Gesamtbewertung", "## Bewertung"), "Gesamtbewertung"),
            (gut.replace("`make audit` Exit 0", "sieht gut aus"), "ohne Beleg"),
            (gut + "\n## Audit\n", "doppelt"),
            (gut.replace("`make audit` Exit 0", "`make gate` Exit 0"), "fehlt im Protokoll"),
            (gut + "\n## Audit\n## Audit\n", "doppelt"),
            (gut.replace(
                auftrag,
                "- A-01: Nur ein Stichwort ohne Pfad und ohne Beleg, aber lang "
                "genug fuer die Laengenpruefung.",
            ), "ausfuehrliche Umsetzung"),
            (gut.replace("Offene Punkte: 0\n", ""), "'Offene Punkte: <n>' fehlt"),
            (gut.replace(
                auftrag,
                "- A-01: Nur ein Stichwort ohne Pfad, lang genug fuer die "
                "Laengenpruefung; Beleg: `scripts/audit_pruefen.py` Exit 0.",
            ), "ausfuehrliche Umsetzung"),
            (gut.replace(
                auftrag,
                "- A-01: Nur in `scripts/audit_pruefen.py` lang genug fuer die "
                "Laengenpruefung; Beleg: irgendwas.",
            ), "ausfuehrliche Umsetzung"),
            (gut.replace(
                auftrag,
                "- A-01: Nur in `x.y` lang genug fuer die Laengenpruefung; "
                "Beleg: `make audit` Exit 0.",
            ), "ausfuehrliche Umsetzung"),
            (gut.replace(
                auftrag,
                "- A-01: Nur in `scripts/audit_pruefen.py` ohne Beleg, aber lang "
                "genug fuer die Laengenpruefung.",
            ), "ausfuehrliche Umsetzung"),
            (gut.replace(
                auftrag,
                "- A-01: Nur und/oder ohne Pfad, aber lang genug fuer die "
                "Laengenpruefung; Beleg: `make audit` Exit 0.",
            ), "ausfuehrliche Umsetzung"),
            (gut.replace("Offene Punkte: 0", "Offene Punkte: 3"), "!= 0 offene Zeilen"),
        ):
            datei.write_text(kaputt, encoding="utf-8")
            assert any(erwartet in item for item in pruefen(datei, root)), (erwartet, pruefen(datei, root))
        probe = root / "audit" / "9999-x.md"
        probe.write_text(gut, encoding="utf-8")
        assert any("Probebericht" in item for item in pruefen(probe, root)), pruefen(probe, root)
        probe.unlink()
        ohne = root / "audit" / "ohne-stand.md"
        ohne.write_text(gut.replace(f"Stand: {sha0}\n", ""), encoding="utf-8")
        assert any("'Stand: <sha>' fehlt" in item for item in pruefen(ohne, root)), pruefen(ohne, root)
        ohne.unlink()
        (root / "audit" / "vorlage.md").write_text("<!-- vorlage -->\n## User Aufgabe\n", encoding="utf-8")
        datei.write_text(gut.replace("Gesamt: 10.00 / 10.00", "Gesamt: 10.00 / 10.00"), encoding="utf-8")
        assert pruefen(datei, root) == [], pruefen(datei, root)

        subprocess.run(["git", "add", "-A"], cwd=root, check=True, env=env)
        subprocess.run(["git", "commit", "-qm", "Berichte"], cwd=root, check=True, env=env)
        sha = subprocess.run(["git", "rev-parse", "HEAD"], cwd=root, capture_output=True, text=True, env=env).stdout.strip()
        alt = gut.replace(f"Stand: {sha0}", f"Stand: {sha}")
        (root / "audit" / "alt.md").write_text(alt, encoding="utf-8")
        neu = alt.replace("Letztes Audit: keins", "Letztes Audit: audit/alt.md\n- A-01: erledigt, Beleg da.")
        datei.write_text(neu, encoding="utf-8")
        assert pruefen(datei, root) == [], pruefen(datei, root)
        datei.write_text(neu.replace("Letztes Audit: audit/alt.md", "Letztes Audit: keins"), encoding="utf-8")
        assert any("Vorgaengerbericht" in item for item in pruefen(datei, root))
        fremd = neu.replace(f"Stand: {sha}", "Stand: deadbeef")
        datei.write_text(fremd, encoding="utf-8")
        assert any("kein Vorfahr" in item or "kein Commit-Hash" in item for item in pruefen(datei, root)), pruefen(datei, root)

        # A-03: Status exakt an der Auftragszeile, nicht per Substring.
        (root / "audit" / "alt.md").write_text(
            "## Umsetzungsauftraege\n"
            "- A-01: erledigt, Beleg da.\n"
            "- A-02: erledigt, Beleg da.\n",
            encoding="utf-8",
        )
        verschraenkt = (
            "## Ergebnis letztes Audit\nLetztes Audit: audit/alt.md\n"
            "Offene Punkte: 1\n"
            "- A-01: erledigt; A-02 ist erledigt.\n"
            "- A-02: offen, Grund: fehlt.\n"
        )
        offen, fehler = vorige(
            {"Ergebnis letztes Audit": verschraenkt}, root, "probe.md", True
        )
        assert (offen, fehler) == (1, []), (offen, fehler)

        # Eine getrackte CI-Datei ist eine Blockade, eine ungetrackte nicht.
        ci = root / ".github" / "workflows" / "ci.yml"
        ci.parent.mkdir(parents=True)
        ci.write_text("on: push\n", encoding="utf-8")
        assert kein_ci(root) == [], kein_ci(root)
        subprocess.run(["git", "add", "-A"], cwd=root, check=True, env=env)
        subprocess.run(["git", "commit", "-qm", "CI"], cwd=root, check=True, env=env)
        assert kein_ci(root) == ["CI-Konfiguration im Baum: .github/workflows/ci.yml"], kein_ci(root)
        subprocess.run(["git", "rm", "-q", str(ci.relative_to(root))], cwd=root, check=True, env=env)
        assert kein_ci(root) == [], kein_ci(root)
        assert GESAMT.search(neu).group(1) == "10.00"
    print("audit_pruefen: Selbsttest bestanden")


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--pruefen", type=Path, help="einen Auditbericht pruefen")
    parser.add_argument("--abnahme", choices=("pr", "merge"), help="Schwelle erzwingen")
    parser.add_argument("--self-test", action="store_true")
    args = parser.parse_args()
    wurzel = Path(__file__).resolve().parent.parent
    if args.self_test:
        self_test()
        return 0
    if args.abnahme:
        from audit_abnahme import abnahme
        return abnahme(wurzel, args.abnahme)
    blocking: list[str] = []
    if args.pruefen:
        blocking = pruefen(args.pruefen.resolve(), wurzel)
    else:
        check(wurzel, blocking)
    for item in blocking:
        print(f"BLOCK: {item}")
    return 1 if blocking else 0


if __name__ == "__main__":
    sys.exit(main())
