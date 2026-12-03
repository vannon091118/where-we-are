#!/usr/bin/env python3
"""Verlauf: Kompressionen und Distill-Reports als committete Dokumente.

Geteilt wird der Inhalt: je Artefakt liegt unter `verlauf/` ein Dokument mit
Kopf, Inhalt und Digest, verlinkt aus `docs/00-governance/agent-verlauf.md`.
`--sammeln` legt fehlende Dokumente und Zeilen an; `--check` blockt, wenn eine
lokale fertige Datei fehlt, ein Dokument fehlt oder sein Digest nicht mehr
zum lokalen Inhalt passt. Die Erkennung liegt in `verlauf_daten.scan`.
"""
from __future__ import annotations

import argparse
import subprocess
import sys
from collections import Counter
from pathlib import Path

from verlauf_daten import scan

VERLAUF = "docs/00-governance/agent-verlauf.md"
DOKUMENTE = "verlauf"
SPALTEN = 6
KOPF = "| ID | Datum | Art | Lauf | Status | Dokument |"
TRENNER = "|---|---|---|---|---|---|"
FENCE = "~~~~"


def _tabelle(text: str) -> tuple[list[str], str | None]:
    """Nur Eintragszeilen; andere Tabellen im Dokument bleiben unberuehrt."""
    if KOPF not in text or TRENNER not in text:
        return [], "keine Eintraege-Tabelle"
    ids: list[str] = []
    for zeile in text.splitlines():
        if not zeile.startswith("|"):
            continue
        spalten = [teil.strip() for teil in zeile.strip("|").split("|")]
        if not spalten or not spalten[0].startswith(("K-", "D-")):
            continue
        if len(spalten) != SPALTEN:
            return [], f"Zeile mit {len(spalten)} statt {SPALTEN} Spalten: {zeile[:60]}"
        ids.append(spalten[0])
    return ids, None


def _kopf(dokument: str) -> dict[str, str]:
    felder: dict[str, str] = {}
    for zeile in dokument.splitlines():
        if not zeile.startswith("- ") or ":" not in zeile:
            continue
        name, wert = zeile[2:].split(":", 1)
        felder[name.strip()] = wert.strip()
    return felder


def _pruefe_dokument(dokument: str, eintrag: dict[str, str]) -> str | None:
    """Kopf und Inhalt muessen exakt zum lokalen Artefakt passen."""
    kopf = _kopf(dokument)
    soll = {
        "Datum": eintrag["datum"], "Art": eintrag["art"],
        "Lauf": eintrag["lauf"], "Status": eintrag["status"],
        "Lokale Quelle": f"`{eintrag['quelle']}`",
        "Inhalt sha256": f"`{eintrag['digest']}`",
    }
    for name, wert in soll.items():
        if kopf.get(name) != wert:
            return f"Kopf {name}={kopf.get(name)!r} statt {wert!r}"
    teile = dokument.split(FENCE)
    if len(teile) < 3 or not teile[1].startswith("text\n"):
        return "Inhalt nicht eingefasst"
    if teile[1][len("text\n"):].rstrip("\n") != eintrag["inhalt"].rstrip():
        return "Inhalt weicht vom lokalen Artefakt ab"
    return None


def _dokument(eintrag: dict[str, str]) -> str:
    return (
        f"# {eintrag['id']}\n\n"
        f"- Datum: {eintrag['datum']}\n"
        f"- Art: {eintrag['art']}\n"
        f"- Lauf: {eintrag['lauf']}\n"
        f"- Status: {eintrag['status']}\n"
        f"- Lokale Quelle: `{eintrag['quelle']}`\n"
        f"- Inhalt sha256: `{eintrag['digest']}`\n\n"
        f"## Inhalt\n\n{FENCE}text\n{eintrag['inhalt'].rstrip()}\n{FENCE}\n"
    )


def _zeile(eintrag: dict[str, str]) -> str:
    return (
        f"| {eintrag['id']} | {eintrag['datum']} | {eintrag['art']} | "
        f"{eintrag['lauf']} | {eintrag['status']} | "
        f"[verlauf/{eintrag['id']}.md](../../verlauf/{eintrag['id']}.md) |"
    )


def _lese(root: Path) -> str | None:
    try:
        return (root / VERLAUF).read_text(encoding="utf-8")
    except OSError:
        return None


def sammeln(root: Path) -> int:
    text = _lese(root)
    if text is None:
        print(f"BLOCK: {VERLAUF} fehlt; Verlauf ist Pflicht")
        return 1
    ids, fehler = _tabelle(text)
    if fehler:
        print(f"BLOCK: {VERLAUF}: {fehler}")
        return 1
    gefunden, lesefehler = scan(root)
    if lesefehler:
        for item in lesefehler:
            print(f"BLOCK: {item}")
        return 1
    vorhanden = set(ids)
    offen = [eintrag for eintrag in gefunden if eintrag["id"] not in vorhanden]
    (root / DOKUMENTE).mkdir(parents=True, exist_ok=True)
    repariert = 0
    for eintrag in gefunden:
        if eintrag["id"] not in vorhanden:
            continue
        pfad = root / DOKUMENTE / f"{eintrag['id']}.md"
        try:
            dokument = pfad.read_text(encoding="utf-8")
        except OSError:
            dokument = ""
        if _pruefe_dokument(dokument, eintrag) is None:
            continue
        pfad.write_text(_dokument(eintrag), encoding="utf-8")
        repariert += 1
    if not offen and not repariert:
        print("Verlauf: keine neuen fertigen Artefakte")
        return 0
    for eintrag in offen:
        (root / DOKUMENTE / f"{eintrag['id']}.md").write_text(
            _dokument(eintrag), encoding="utf-8"
        )
    if offen:
        rows = "\n".join(_zeile(eintrag) for eintrag in offen)
        (root / VERLAUF).write_text(text.rstrip("\n") + "\n" + rows + "\n", encoding="utf-8")
    print(f"Verlauf ergaenzt: {len(offen)} Dokumente, repariert: {repariert}")
    for eintrag in offen:
        print(f"- {eintrag['id']} ({eintrag['art']}, {eintrag['status']})")
    return 0


def _in_head(root: Path, pfad: str) -> bool:
    """Datei existiert im HEAD-Commit, nicht nur auf der Platte."""
    result = subprocess.run(
        ["git", "cat-file", "-e", f"HEAD:{pfad}"], cwd=root, capture_output=True
    )
    return result.returncode == 0


def _zeile_in_head(root: Path, id_: str) -> bool:
    result = subprocess.run(
        ["git", "show", f"HEAD:{VERLAUF}"], cwd=root, capture_output=True, text=True
    )
    return result.returncode == 0 and id_ in _tabelle(result.stdout)[0]


def prune(root: Path) -> int:
    """Loescht lokale Kompressionen, deren Dokument mit Digest committet ist.

    Laeufe bleiben lokal: die Runtime rotiert und archiviert sie. Gelöscht wird
    nur, was der geteilte Verlauf bereits vollstaendig traegt.
    """
    text = _lese(root)
    if text is None:
        print(f"BLOCK: {VERLAUF} fehlt")
        return 1
    ids, fehler = _tabelle(text)
    if fehler:
        print(f"BLOCK: {VERLAUF}: {fehler}")
        return 1
    gefunden, lesefehler = scan(root)
    if lesefehler:
        for item in lesefehler:
            print(f"BLOCK: {item}")
        return 1
    vorhanden = set(ids)
    entfernt = 0
    for eintrag in gefunden:
        if eintrag["art"] != "Kompression" or eintrag["id"] not in vorhanden:
            continue
        dokument = root / DOKUMENTE / f"{eintrag['id']}.md"
        relativ = dokument.relative_to(root).as_posix()
        try:
            inhalt = dokument.read_text(encoding="utf-8")
        except OSError:
            print(f"uebersprungen (kein Dokument): {eintrag['quelle']}")
            continue
        abweichung = _pruefe_dokument(inhalt, eintrag)
        if abweichung:
            print(f"uebersprungen (Dokument veraltet: {abweichung}): {eintrag['quelle']}")
            continue
        if not _in_head(root, relativ) or not _zeile_in_head(root, eintrag["id"]):
            print(f"uebersprungen (nicht in HEAD committet): {eintrag['quelle']}")
            continue
        (root / eintrag["quelle"]).unlink(missing_ok=True)
        entfernt += 1
    print(f"Aufgeraeumt: {entfernt} Kompressionen")
    return 0


def check(root: Path, blocking: list[str]) -> None:
    """Jedes lokale Artefakt braucht Dokument, Zeile und passenden Digest."""
    text = _lese(root)
    if text is None:
        blocking.append(f"{VERLAUF} fehlt; Verlauf ist Pflicht")
        return
    ids, fehler = _tabelle(text)
    if fehler:
        blocking.append(f"{VERLAUF}: {fehler}")
        return
    doppelt = sorted(id_ for id_, anzahl in Counter(ids).items() if anzahl > 1)
    if doppelt:
        blocking.append(f"Verlauf doppelt: {', '.join(doppelt)}")
    gefunden, lesefehler = scan(root)
    blocking.extend(lesefehler)
    vorhanden = set(ids)
    for eintrag in gefunden:
        if eintrag["id"] not in vorhanden:
            blocking.append(
                f"Verlauf fehlt: {eintrag['id']} ({eintrag['art']}, {eintrag['quelle']}); "
                "python3 scripts/preflight_verlauf.py --sammeln"
            )
            continue
        pfad = root / DOKUMENTE / f"{eintrag['id']}.md"
        try:
            dokument = pfad.read_text(encoding="utf-8")
        except OSError:
            blocking.append(f"Verlaufsdokument fehlt: {pfad.relative_to(root).as_posix()}")
            continue
        abweichung = _pruefe_dokument(dokument, eintrag)
        if abweichung:
            blocking.append(
                f"Verlaufsdokument veraltet: {pfad.relative_to(root).as_posix()}: {abweichung}; "
                "python3 scripts/preflight_verlauf.py --sammeln"
            )


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--check", action="store_true", help="Verlauf gegen lokale fertige Artefakte pruefen")
    parser.add_argument("--sammeln", action="store_true", help="fehlende Dokumente und Zeilen schreiben")
    parser.add_argument("--prune", action="store_true", help="lokale Kompressionen nach committetem Digest loeschen")
    parser.add_argument("--self-test", action="store_true")
    args = parser.parse_args()
    root = Path(__file__).resolve().parent.parent
    if args.self_test:
        from verlauf_selbsttest import self_test
        self_test()
        return 0
    if args.sammeln:
        return sammeln(root)
    if args.prune:
        return prune(root)
    blocking: list[str] = []
    check(root, blocking)
    for item in blocking:
        print(f"BLOCK: {item}")
    return 1 if blocking else 0


if __name__ == "__main__":
    sys.exit(main())
