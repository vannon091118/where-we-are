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
import sys
from collections import Counter

from verlauf_format import (
    DOKUMENTE, FENCE, KOPF, SPALTEN, TRENNER, VERLAUF, dokument,
    ersetzt, lese, ohne, pruefe_dokument, tabelle, zeilen_gebunden,
    zeile as zeile_rendern,
)
from pathlib import Path

from verlauf_daten import scan


def sammeln(root: Path) -> int:
    text = lese(root)
    if text is None:
        print(f"BLOCK: {VERLAUF} fehlt; Verlauf ist Pflicht")
        return 1
    zeilen, fehler = tabelle(text)
    if fehler:
        print(f"BLOCK: {VERLAUF}: {fehler}")
        return 1
    gefunden, lesefehler = scan(root)
    if lesefehler:
        for item in lesefehler:
            print(f"BLOCK: {item}")
        return 1
    vorhanden = {zeile["id"] for zeile in zeilen}
    nach_id = {eintrag["id"]: eintrag for eintrag in gefunden}
    offen = [eintrag for eintrag in gefunden if eintrag["id"] not in vorhanden]
    (root / DOKUMENTE).mkdir(parents=True, exist_ok=True)
    repariert = 0
    for eintrag in gefunden:
        if eintrag["id"] not in vorhanden:
            continue
        pfad = root / DOKUMENTE / f"{eintrag['id']}.md"
        try:
            inhalt = pfad.read_text(encoding="utf-8")
        except OSError:
            inhalt = ""
        if pruefe_dokument(inhalt, eintrag) is None:
            continue
        pfad.write_text(dokument(eintrag), encoding="utf-8")
        repariert += 1
    zu_reparieren = [
        (zeile, nach_id[zeile["id"]])
        for zeile in zeilen
        if zeile["id"] in nach_id and zeilen_gebunden(root, [zeile])
    ]
    verwaist = {
        zeile["id"] for zeile in zeilen
        if zeile["id"] not in nach_id
        and not (root / DOKUMENTE / f"{zeile['id']}.md").is_file()
    }
    if not offen and not repariert and not zu_reparieren and not verwaist:
        print("Verlauf: keine neuen fertigen Artefakte")
        return 0
    for eintrag in offen:
        (root / DOKUMENTE / f"{eintrag['id']}.md").write_text(
            dokument(eintrag), encoding="utf-8"
        )
    for id_ in sorted(verwaist):
        print(f"Zeile entfernt (kein Artefakt, kein Dokument): {id_}")
    ersetzen = {z["id"]: zeile_rendern(eintrag) for z, eintrag in zu_reparieren}
    neu = ersetzt(ohne(text, verwaist), ersetzen)
    repariert += len(ersetzen) + len(verwaist)
    if offen:
        rows = "\n".join(zeile_rendern(eintrag) for eintrag in offen)
        neu = neu.rstrip("\n") + "\n" + rows
    if neu != text:
        (root / VERLAUF).write_text(neu + "\n", encoding="utf-8")
    zeilen_neu, _ = tabelle((root / VERLAUF).read_text(encoding="utf-8"))
    rest = zeilen_gebunden(root, zeilen_neu)
    if rest:
        for item in rest:
            print(f"BLOCK: {item}")
        return 1
    print(f"Verlauf ergaenzt: {len(offen)} Dokumente, repariert: {repariert}")
    for eintrag in offen:
        print(f"- {eintrag['id']} ({eintrag['art']}, {eintrag['status']})")
    return 0


def check(root: Path, blocking: list[str]) -> None:
    """Jedes lokale Artefakt braucht Dokument, Zeile und passenden Digest."""
    text = lese(root)
    if text is None:
        blocking.append(f"{VERLAUF} fehlt; Verlauf ist Pflicht")
        return
    zeilen, fehler = tabelle(text)
    if fehler:
        blocking.append(f"{VERLAUF}: {fehler}")
        return
    ids = [zeile["id"] for zeile in zeilen]
    doppelt = sorted(id_ for id_, anzahl in Counter(ids).items() if anzahl > 1)
    if doppelt:
        blocking.append(f"Verlauf doppelt: {', '.join(doppelt)}")
    blocking.extend(zeilen_gebunden(root, zeilen))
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
            inhalt = pfad.read_text(encoding="utf-8")
        except OSError:
            blocking.append(f"Verlaufsdokument fehlt: {pfad.relative_to(root).as_posix()}")
            continue
        abweichung = pruefe_dokument(inhalt, eintrag)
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
        from verlauf_prune import prune
        return prune(root)
    blocking: list[str] = []
    check(root, blocking)
    for item in blocking:
        print(f"BLOCK: {item}")
    return 1 if blocking else 0


if __name__ == "__main__":
    sys.exit(main())
