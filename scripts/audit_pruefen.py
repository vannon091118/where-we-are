#!/usr/bin/env python3
"""Auditvertrag: feste Kategorien, feste Schwellen, mechanisch geprueft.

Ein Auditbericht liegt unter `audit/<phase>.md`. Jeder Preflight prueft alle
Berichte gegen diesen Vertrag: fehlende Kategorie, Note ohne zwei
Nachkommastellen, Gesamtnote ungleich dem Mittel, fehlender Abgleich mit dem
letzten Audit oder fehlende Umsetzungsauftraege blocken. Die Schwellen fuer
PR und Merge sind Code, keine Konvention.
"""
from __future__ import annotations

import argparse
import re
import subprocess
import sys
import tempfile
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
PR_SCHWELLE = (9.00, 8.00)
MERGE_SCHWELLE = (10.00, 9.50)
VORLAGE = "<!-- vorlage -->"
STAND = re.compile(r"^Stand:\s*([0-9a-f]{7,40})\s*$", re.M)
BELEG = re.compile(r"`[^`]+`")
EXIT = re.compile(r"Exit\s*-?\d+")


def _abschnitte(text: str) -> dict[str, str]:
    out: dict[str, str] = {}
    aktuell = ""
    for zeile in text.splitlines():
        if zeile.startswith("## "):
            aktuell = zeile[3:].strip()
            out.setdefault(aktuell, "")
            continue
        if aktuell:
            out[aktuell] += zeile + "\n"
    return out


def _noten(abschnitt: str) -> tuple[dict[str, str], list[str]]:
    noten: dict[str, str] = {}
    fehler: list[str] = []
    for zeile in abschnitt.splitlines():
        teile = [teil.strip() for teil in zeile.strip("|").split("|")]
        if len(teile) < 2 or teile[0] not in KATEGORIEN:
            continue
        if not NOTE.match(teile[1]) or not 0.0 <= float(teile[1]) <= 10.0:
            fehler.append(f"{teile[0]}: Note {teile[1]!r} ist keine Zahl 0.00-10.00")
            continue
        rest = " | ".join(teile[2:])
        if not BELEG.search(rest) or not EXIT.search(rest):
            fehler.append(f"{teile[0]}: Beleg fehlt (Kommando in Backticks und Exit <n>)")
            continue
        noten[teile[0]] = teile[1]
    for name in KATEGORIEN:
        if name not in noten and not any(item.startswith(name + ":") for item in fehler):
            fehler.append(f"Kategorie fehlt: {name}")
    return noten, fehler


def freigabe(gesamt: float, minimum: float, vorige_offen: int) -> tuple[bool, bool]:
    """PR- und Merge-Schwelle als Code. Offene Punkte aus dem letzten Audit blocken beides."""
    pr = gesamt >= PR_SCHWELLE[0] and minimum >= PR_SCHWELLE[1] and vorige_offen == 0
    merge = gesamt >= MERGE_SCHWELLE[0] and minimum >= MERGE_SCHWELLE[1] and vorige_offen == 0
    return pr, merge


def pruefen(pfad: Path, wurzel: Path) -> list[str]:
    rel = pfad.relative_to(wurzel).as_posix()
    text = pfad.read_text(encoding="utf-8")
    abschnitte = _abschnitte(text)
    fehler = [f"{rel}: Abschnitt '## {name}' fehlt" for name in KOPF if name not in abschnitte]
    if fehler:
        return fehler
    noten, notenfehler = _noten(abschnitte["Audit"])
    fehler.extend(f"{rel}: {item}" for item in notenfehler)
    if notenfehler:
        return fehler
    treffer = GESAMT.search(abschnitte["Gesamtbewertung"])
    if not treffer:
        return [f"{rel}: 'Gesamt: X.XX / 10.00' fehlt"]
    gesamt = float(treffer.group(1))
    mittel = round(sum(float(wert) for wert in noten.values()) / len(noten), 2)
    if abs(gesamt - mittel) > 0.011:
        fehler.append(f"{rel}: Gesamt {gesamt:.2f} passt nicht zum Mittel {mittel:.2f}")

    vorige_offen = 0
    letztes = LETZTES.search(abschnitte["Ergebnis letztes Audit"])
    if letztes and letztes.group(1) != "keins":
        alt = wurzel / letztes.group(1)
        if not alt.is_file():
            fehler.append(f"{rel}: letztes Audit {letztes.group(1)} fehlt")
        else:
            ergebnis = abschnitte["Ergebnis letztes Audit"]
            for id_, _ in AUFTRAG.findall(alt.read_text(encoding="utf-8")):
                zeile = next((z for z in ergebnis.splitlines() if id_ in z), "")
                if not zeile:
                    fehler.append(f"{rel}: Auftrag {id_} aus dem letzten Audit fehlt")
                elif not re.search(r"\b(erledigt|offen)\b", zeile):
                    fehler.append(f"{rel}: Auftrag {id_} ohne Status erledigt/offen")
                elif re.search(r"\boffen\b", zeile):
                    vorige_offen += 1

    auftraege = AUFTRAG.findall(abschnitte["Umsetzungsauftraege"])
    if gesamt < 10.0 and not auftraege:
        fehler.append(f"{rel}: Gesamt {gesamt:.2f} verlangt mindestens einen Auftrag (A-NN)")
    for id_, satz in auftraege:
        if len(satz.strip()) < 12:
            fehler.append(f"{rel}: Auftrag {id_} ist kein umsetzbarer Satz")
    if fehler:
        return fehler
    minimum = min(float(wert) for wert in noten.values())
    pr, merge = freigabe(gesamt, minimum, vorige_offen)
    print(f"{rel}: Gesamt {gesamt:.2f}, Minimum {minimum:.2f}; "
          f"PR {'frei' if pr else 'blockiert'}; Merge {'frei' if merge else 'blockiert'}")
    return []


def _berichte(wurzel: Path) -> list[Path]:
    ordner = wurzel / "audit"
    if not ordner.is_dir():
        return []
    return [
        pfad for pfad in sorted(ordner.glob("*.md"))
        if VORLAGE not in pfad.read_text(encoding="utf-8", errors="replace")
    ]


def _stand_ist_vorfahr(wurzel: Path, sha: str) -> bool:
    return subprocess.run(
        ["git", "merge-base", "--is-ancestor", sha, "HEAD"],
        cwd=wurzel, capture_output=True,
    ).returncode == 0


def check(wurzel: Path, blocking: list[str]) -> None:
    berichte = _berichte(wurzel)
    if not berichte:
        return
    for pfad in berichte:
        try:
            text = pfad.read_text(encoding="utf-8")
            stand = STAND.search(text)
            if not stand:
                blocking.append(f"{pfad.name}: 'Stand: <sha>' fehlt")
            elif not _stand_ist_vorfahr(wurzel, stand.group(1)):
                blocking.append(f"{pfad.name}: Stand {stand.group(1)} ist kein Vorfahr von HEAD")
            blocking.extend(pruefen(pfad, wurzel))
        except (OSError, UnicodeDecodeError) as exc:
            blocking.append(f"{pfad.name}: unlesbar ({exc.__class__.__name__})")


def abnahme(wurzel: Path, stufe: str) -> int:
    """Erzwingt die Schwelle: Exit 1, wenn sie nicht erreicht ist."""
    berichte = _berichte(wurzel)
    if not berichte:
        print(f"BLOCK: kein Auditbericht unter audit/ fuer die Abnahme '{stufe}'")
        return 1
    pfad = max(berichte, key=lambda p: p.stat().st_mtime)
    text = pfad.read_text(encoding="utf-8")
    abschnitte = _abschnitte(text)
    noten, notenfehler = _noten(abschnitte["Audit"]) if "Audit" in abschnitte else ({}, ["Abschnitt Audit fehlt"])
    if notenfehler:
        for item in notenfehler:
            print(f"BLOCK: {pfad.name}: {item}")
        return 1
    treffer = GESAMT.search(abschnitte["Gesamtbewertung"]) if "Gesamtbewertung" in abschnitte else None
    if not treffer:
        print("BLOCK: Gesamtnote fehlt")
        return 1
    gesamt = float(treffer.group(1))
    minimum = min(float(wert) for wert in noten.values())
    schwellen = PR_SCHWELLE if stufe == "pr" else MERGE_SCHWELLE
    ergebnis, begruendung = (0, "frei") if (
        gesamt >= schwellen[0] and minimum >= schwellen[1]
    ) else (1, "blockiert")
    print(f"{pfad.name}: Gesamt {gesamt:.2f}, Minimum {minimum:.2f}; {stufe.upper()} {begruendung}")
    return ergebnis


def self_test() -> None:
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        (root / "audit").mkdir()
        zeilen = "\n".join(
            f"| {name} | 10.00 | `gate` Exit 0 |" for name in KATEGORIEN
        )
        gut = (
            "<!-- vorlage -->\n## User Aufgabe\nAuftrag.\n\n## Ergebnis letztes Audit\nLetztes Audit: keins\n\n"
            f"## Audit\n| Kategorie | Note | Begruendung |\n|---|---|---|\n{zeilen}\n\n"
            "## Gesamtbewertung\nGesamt: 10.00 / 10.00\n\n"
            "## Umsetzungsauftraege\n- A-01: Nichts offen, Abnahme erteilt.\n"
        )
        datei = root / "audit" / "test.md"
        datei.write_text(gut, encoding="utf-8")
        assert pruefen(datei, root) == [], pruefen(datei, root)
        for kaputt, erwartet in (
            (gut.replace("| Korrektheit | 10.00 |", "| Korrektheit | 11.00 |"), "Korrektheit"),
            (gut.replace("Gesamt: 10.00", "Gesamt: 9.00"), "Mittel"),
            (gut.replace("## Gesamtbewertung", "## Bewertung"), "Gesamtbewertung"),
        ):
            datei.write_text(kaputt, encoding="utf-8")
            assert any(erwartet in item for item in pruefen(datei, root)), erwartet
        alt = root / "audit" / "alt.md"
        alt.write_text(gut, encoding="utf-8")
        neu = gut.replace(
            "Letztes Audit: keins",
            "Letztes Audit: audit/alt.md\n- A-01: erledigt, Fix X belegt.",
        )
        datei.write_text(neu, encoding="utf-8")
        assert pruefen(datei, root) == [], pruefen(datei, root)
        assert freigabe(10.0, 10.0, 0)[1] is True
        datei.write_text(
            neu.replace("- A-01: erledigt, Fix X belegt.", "- A-01: offen"),
            encoding="utf-8",
        )
        assert pruefen(datei, root) == [], pruefen(datei, root)
        assert freigabe(10.0, 10.0, 1) == (False, False)
        assert freigabe(10.0, 10.0, 1) == (False, False)
        assert freigabe(10.0, 10.0, 0) == (True, True)
        assert freigabe(9.0, 7.9, 0) == (False, False)
        assert freigabe(9.5, 8.5, 0) == (True, False)
        datei.write_text(gut.replace("`gate` Exit 0", "sieht gut aus"), encoding="utf-8")
        assert any("Beleg fehlt" in item for item in pruefen(datei, root))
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
