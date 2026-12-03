#!/usr/bin/env python3
"""Auditvertrag: feste Kategorien, feste Schwellen, mechanisch geprueft.

Ein Auditbericht liegt unter `audit/<phase>.md`. Jeder Preflight prueft alle
Berichte gegen den Vertrag: fehlende Kategorie, Note ohne zwei
Nachkommastellen, Zeile ohne Kommando und Exit, Gesamtnote ungleich dem
Mittel, fehlender oder nicht erreichter `Stand:`-Commit, doppelte
Ueberschriften, fehlende Belege im Protokoll `audit/belege/<phase>.txt` und
fehlender Abgleich mit dem letzten Audit blocken. Die Schwellen fuer PR und
Merge sind Code und werden mit `--abnahme pr|merge` erzwungen.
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
STAND = re.compile(r"^Stand:\s*([0-9a-f]{7,40})\s*$", re.M)
BELEG = re.compile(r"`([^`]+)`")
EXIT = re.compile(r"Exit\s*(-?\d+)")
PROTOKOLL = re.compile(r"^- (.+?) => Exit (-?\d+)\s*$", re.M)
VORLAGE = "<!-- vorlage -->"
PR_SCHWELLE = (9.00, 8.00)
MERGE_SCHWELLE = (10.00, 9.50)


def _abschnitte(text: str) -> tuple[dict[str, str], list[str]]:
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


def _auswertung(text: str, name: str) -> tuple[dict[str, float], float | None, list[str]]:
    abschnitte, doppelt = _abschnitte(text)
    fehler = [f"{name}: Abschnitt '## {x}' fehlt" for x in KOPF if x not in abschnitte]
    fehler.extend(f"{name}: Abschnitt doppelt: {x}" for x in doppelt)
    if fehler:
        return {}, None, fehler
    noten: dict[str, float] = {}
    for zeile in abschnitte["Audit"].splitlines():
        teile = [teil.strip() for teil in zeile.strip("|").split("|")]
        if len(teile) < 2 or teile[0] not in KATEGORIEN:
            continue
        if not NOTE.match(teile[1]) or not 0.0 <= float(teile[1]) <= 10.0:
            fehler.append(f"{name}: {teile[0]} Note {teile[1]!r} ist keine Zahl 0.00-10.00")
            continue
        rest = " | ".join(teile[2:])
        if not BELEG.search(rest) or not EXIT.search(rest):
            fehler.append(f"{name}: {teile[0]} ohne Beleg (Kommando in Backticks und Exit <n>)")
            continue
        noten[teile[0]] = float(teile[1])
    for kategorie in KATEGORIEN:
        if kategorie not in noten and not any(z.startswith(f"{name}: {kategorie} ") for z in fehler):
            fehler.append(f"{name}: Kategorie fehlt: {kategorie}")
    treffer = GESAMT.search(abschnitte["Gesamtbewertung"])
    if not treffer:
        fehler.append(f"{name}: 'Gesamt: X.XX / 10.00' fehlt")
        return noten, None, fehler
    gesamt = float(treffer.group(1))
    if len(noten) == len(KATEGORIEN):
        mittel = round(sum(noten.values()) / len(noten), 2)
        if abs(gesamt - mittel) > 0.011:
            fehler.append(f"{name}: Gesamt {gesamt:.2f} passt nicht zum Mittel {mittel:.2f}")
    return noten, gesamt, fehler


def _protokoll(wurzel: Path, bericht: Path) -> tuple[dict[str, int], str | None]:
    pfad = wurzel / "audit" / "belege" / f"{bericht.stem}.txt"
    if not pfad.is_file():
        return {}, f"Belegprotokoll fehlt: {pfad.relative_to(wurzel).as_posix()}"
    eintraege = {cmd.strip(): int(exit_code) for cmd, exit_code in PROTOKOLL.findall(
        pfad.read_text(encoding="utf-8")
    )}
    return eintraege, None


def _belege_gebunden(text: str, protokoll: dict[str, int], name: str) -> list[str]:
    fehler: list[str] = []
    for zeile in text.splitlines():
        if not zeile.startswith("|") or zeile.strip("|").split("|")[0].strip() not in KATEGORIEN:
            continue
        teile = [teil.strip() for teil in zeile.strip("|").split("|")]
        for cmd in BELEG.findall(" | ".join(teile[2:])):
            if " " not in cmd and not cmd.startswith("scripts/"):
                continue
            exit_match = EXIT.search(" | ".join(teile[2:]))
            if cmd not in protokoll:
                fehler.append(f"{name}: Beleg '{cmd}' fehlt im Protokoll")
            elif exit_match and protokoll[cmd] != int(exit_match.group(1)):
                fehler.append(
                    f"{name}: Beleg '{cmd}' Exit {exit_match.group(1)} != Protokoll {protokoll[cmd]}"
                )
    return fehler


def _vorige(abschnitte: dict[str, str], wurzel: Path, name: str) -> tuple[int, list[str]]:
    """Offene Auftraege aus dem referenzierten letzten Audit zaehlen."""
    offen = 0
    fehler: list[str] = []
    letztes = LETZTES.search(abschnitte["Ergebnis letztes Audit"])
    if not letztes or letztes.group(1) == "keins":
        return offen, fehler
    alt = wurzel / letztes.group(1)
    if not alt.is_file():
        return offen, [f"{name}: letztes Audit {letztes.group(1)} fehlt"]
    ergebnis = abschnitte["Ergebnis letztes Audit"]
    for id_, _ in AUFTRAG.findall(alt.read_text(encoding="utf-8")):
        zeile = next((z for z in ergebnis.splitlines() if id_ in z), "")
        if not zeile:
            fehler.append(f"{name}: Auftrag {id_} aus dem letzten Audit fehlt")
        elif not re.search(r"\b(erledigt|offen)\b", zeile):
            fehler.append(f"{name}: Auftrag {id_} ohne Status erledigt/offen")
        elif re.search(r"\boffen\b", zeile):
            offen += 1
    return offen, fehler


def pruefen(pfad: Path, wurzel: Path) -> list[str]:
    rel = pfad.relative_to(wurzel).as_posix()
    text = pfad.read_text(encoding="utf-8")
    _, _, fehler = _auswertung(text, rel)
    abschnitte, _ = _abschnitte(text)
    if fehler:
        return fehler

    vorige_offen, vorige_fehler = _vorige(abschnitte, wurzel, rel)
    fehler.extend(vorige_fehler)

    auftraege = AUFTRAG.findall(abschnitte["Umsetzungsauftraege"])
    if not auftraege and float(GESAMT.search(abschnitte["Gesamtbewertung"]).group(1)) < 10.0:
        fehler.append(f"{rel}: Gesamt unter 10.00 verlangt mindestens einen Auftrag (A-NN)")
    for id_, satz in auftraege:
        if len(satz.strip()) < 12:
            fehler.append(f"{rel}: Auftrag {id_} ist kein umsetzbarer Satz")

    protokoll, protokollfehler = _protokoll(wurzel, pfad)
    if protokollfehler:
        fehler.append(f"{rel}: {protokollfehler}")
    else:
        fehler.extend(_belege_gebunden(text, protokoll, rel))
    return fehler


def _berichte(wurzel: Path) -> list[Path]:
    ordner = wurzel / "audit"
    if not ordner.is_dir():
        return []
    berichte: list[Path] = []
    for pfad in sorted(ordner.glob("*.md")):
        if pfad.read_text(encoding="utf-8", errors="replace").lstrip().startswith(VORLAGE):
            continue
        berichte.append(pfad)
    return berichte


def check(wurzel: Path, blocking: list[str]) -> None:
    for pfad in _berichte(wurzel):
        try:
            stand = STAND.search(pfad.read_text(encoding="utf-8"))
            if not stand:
                blocking.append(f"{pfad.name}: 'Stand: <sha>' fehlt")
            elif subprocess.run(
                ["git", "merge-base", "--is-ancestor", stand.group(1), "HEAD"],
                cwd=wurzel, capture_output=True,
            ).returncode != 0:
                blocking.append(f"{pfad.name}: Stand {stand.group(1)} ist kein Vorfahr von HEAD")
            blocking.extend(pruefen(pfad, wurzel))
        except (OSError, UnicodeDecodeError) as exc:
            blocking.append(f"{pfad.name}: unlesbar ({exc.__class__.__name__})")


def abnahme(wurzel: Path, stufe: str) -> int:
    """Schwelle als Code: Exit 1, wenn sie nicht erreicht ist."""
    berichte = _berichte(wurzel)
    if not berichte:
        print(f"BLOCK: kein Auditbericht unter audit/ fuer die Abnahme '{stufe}'")
        return 1
    pfad = max(berichte, key=lambda p: p.stat().st_mtime)
    noten, gesamt, fehler = _auswertung(pfad.read_text(encoding="utf-8"), pfad.name)
    fehler.extend(pruefen(pfad, wurzel))
    if fehler or gesamt is None:
        for item in fehler:
            print(f"BLOCK: {item}")
        return 1
    abschnitte, _ = _abschnitte(pfad.read_text(encoding="utf-8"))
    vorige_offen, _ = _vorige(abschnitte, wurzel, pfad.name)
    minimum = min(noten.values())
    schwelle = PR_SCHWELLE if stufe == "pr" else MERGE_SCHWELLE
    frei = gesamt >= schwelle[0] and minimum >= schwelle[1] and vorige_offen == 0
    print(f"{pfad.name}: Gesamt {gesamt:.2f}, Minimum {minimum:.2f}; "
          f"{stufe.upper()} {'frei' if frei else 'blockiert'}")
    return 0 if frei else 1


def self_test() -> None:
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        (root / "audit").mkdir()
        zeilen = "\n".join(f"| {name} | 10.00 | `preflight` Exit 0 |" for name in KATEGORIEN)
        gut = (
            "## User Aufgabe\nStand: abc1234\nAuftrag.\n\n"
            "## Ergebnis letztes Audit\nLetztes Audit: keins\n\n"
            f"## Audit\n| Kategorie | Note | Begruendung |\n|---|---|---|\n{zeilen}\n\n"
            "## Gesamtbewertung\nGesamt: 10.00 / 10.00\n\n"
            "## Umsetzungsauftraege\n- A-01: Nichts offen, Abnahme erteilt.\n"
        )
        datei = root / "audit" / "test.md"
        datei.write_text(gut, encoding="utf-8")
        assert pruefen(datei, root) == [f"audit/test.md: Belegprotokoll fehlt: audit/belege/test.txt"], pruefen(datei, root)
        (root / "audit" / "belege").mkdir()
        protokoll = root / "audit" / "belege" / "test.txt"
        protokoll.write_text(
            "\n".join(f"- preflight => Exit 0" for _ in KATEGORIEN) + "\n", encoding="utf-8"
        )
        assert pruefen(datei, root) == [], pruefen(datei, root)
        for kaputt, erwartet in (
            (gut.replace("| Korrektheit | 10.00 |", "| Korrektheit | 11.00 |"), "Korrektheit"),
            (gut.replace("Gesamt: 10.00", "Gesamt: 9.00"), "Mittel"),
            (gut.replace("## Gesamtbewertung", "## Bewertung"), "Gesamtbewertung"),
            (gut.replace("`preflight` Exit 0", "sieht gut aus"), "ohne Beleg"),
            (gut + "\n## Audit\n", "doppelt"),
        ):
            datei.write_text(kaputt, encoding="utf-8")
            assert any(erwartet in item for item in pruefen(datei, root)), (erwartet, pruefen(datei, root))
        datei.write_text(gut.replace("`preflight` Exit 0", "`make gate` Exit 0"), encoding="utf-8")
        assert any("fehlt im Protokoll" in item for item in pruefen(datei, root))
        alt = root / "audit" / "alt.md"
        alt.write_text(gut, encoding="utf-8")
        (root / "audit" / "belege" / "alt.txt").write_text("- preflight => Exit 0\n", encoding="utf-8")
        neu = gut.replace("Letztes Audit: keins", "Letztes Audit: audit/alt.md\n- A-01: erledigt, Beleg belegt.")
        datei.write_text(neu, encoding="utf-8")
        assert pruefen(datei, root) == [], pruefen(datei, root)
        assert abnahme(root, "pr") == 0
        datei.write_text(neu.replace("- A-01: erledigt, Beleg belegt.", "- A-01: offen"), encoding="utf-8")
        assert pruefen(datei, root) == [], pruefen(datei, root)
        assert abnahme(root, "pr") == 1
        assert abnahme(Path(tmp) / "leer", "pr") == 1
        assert PR_SCHWELLE == (9.00, 8.00) and MERGE_SCHWELLE == (10.00, 9.50)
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
