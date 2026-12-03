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
from pathlib import Path

from verlauf_daten import scan

VERLAUF = "docs/00-governance/agent-verlauf.md"
DOKUMENTE = "verlauf"
SPALTEN = 6
KOPF = "| ID | Datum | Art | Lauf | Status | Dokument |"
TRENNER = "|---|---|---|---|---|---|"
FENCE = "~~~~"


def _tabelle(text: str) -> tuple[list[dict[str, str]], str | None]:
    """Nur Eintragszeilen; andere Tabellen im Dokument bleiben unberuehrt."""
    if KOPF not in text or TRENNER not in text:
        return [], "keine Eintraege-Tabelle"
    zeilen: list[dict[str, str]] = []
    for zeile in text.splitlines():
        if not zeile.startswith("|"):
            continue
        spalten = [teil.strip() for teil in zeile.strip("|").split("|")]
        if not spalten or not spalten[0].startswith(("K-", "D-")):
            continue
        if len(spalten) != SPALTEN:
            return [], f"Zeile mit {len(spalten)} statt {SPALTEN} Spalten: {zeile[:60]}"
        zeilen.append(dict(zip(
            ("id", "datum", "art", "lauf", "status", "dokument"), spalten
        )))
    return zeilen, None


def _link(id_: str) -> str:
    return f"[verlauf/{id_}.md](../../verlauf/{id_}.md)"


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
    titel = dokument.splitlines()[0].strip() if dokument.splitlines() else ""
    if titel != f"# {eintrag['id']}":
        return f"Titel {titel!r} statt '# {eintrag['id']}'"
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
        f"{eintrag['lauf']} | {eintrag['status']} | {_link(eintrag['id'])} |"
    )


def _ohne(text: str, ids: set[str]) -> str:
    """Entfernt Eintragszeilen, deren Dokument und Artefakt fehlen."""
    out: list[str] = []
    for zeile in text.splitlines():
        zellen = (
            [teil.strip() for teil in zeile.strip("|").split("|")]
            if zeile.startswith("|") else []
        )
        if len(zellen) == SPALTEN and zellen[0] in ids:
            continue
        out.append(zeile)
    return "\n".join(out)


def _ersetzt(text: str, ersetzen: dict[str, str]) -> str:
    """Tauscht Tabellenzeilen an ihrer Position, nicht per Textsuche."""
    out: list[str] = []
    for zeile in text.splitlines():
        zellen = (
            [teil.strip() for teil in zeile.strip("|").split("|")]
            if zeile.startswith("|") else []
        )
        neu = ersetzen.get(zellen[0]) if len(zellen) == SPALTEN else None
        out.append(neu if neu is not None else zeile)
    return "\n".join(out)


def _zeilen_gebunden(root: Path, zeilen: list[dict[str, str]]) -> list[str]:
    """Die sichtbare Zeile muss exakt zum Kopf des verlinkten Dokuments passen."""
    abweichungen: list[str] = []
    for zeile in zeilen:
        id_ = zeile["id"]
        if zeile["dokument"] != _link(id_):
            abweichungen.append(
                f"Verlaufszeile {id_}: Link {zeile['dokument']!r} statt {_link(id_)!r}"
            )
            continue
        try:
            dokument = (root / DOKUMENTE / f"{id_}.md").read_text(encoding="utf-8")
        except OSError:
            abweichungen.append(f"Verlaufszeile {id_}: Dokument fehlt")
            continue
        kopf = _kopf(dokument)
        for name, schluessel in (
            ("Datum", "datum"), ("Art", "art"), ("Lauf", "lauf"), ("Status", "status"),
        ):
            if kopf.get(name) != zeile[schluessel]:
                abweichungen.append(
                    f"Verlaufszeile {id_}: {name}={zeile[schluessel]!r} "
                    f"statt Kopf {kopf.get(name)!r}"
                )
    return abweichungen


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
    zeilen, fehler = _tabelle(text)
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
            dokument = pfad.read_text(encoding="utf-8")
        except OSError:
            dokument = ""
        if _pruefe_dokument(dokument, eintrag) is None:
            continue
        pfad.write_text(_dokument(eintrag), encoding="utf-8")
        repariert += 1
    zu_reparieren = [
        (zeile, nach_id[zeile["id"]])
        for zeile in zeilen
        if zeile["id"] in nach_id and _zeilen_gebunden(root, [zeile])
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
            _dokument(eintrag), encoding="utf-8"
        )
    for id_ in sorted(verwaist):
        print(f"Zeile entfernt (kein Artefakt, kein Dokument): {id_}")
    ersetzen = {zeile["id"]: _zeile(eintrag) for zeile, eintrag in zu_reparieren}
    neu = _ersetzt(_ohne(text, verwaist), ersetzen)
    repariert += len(ersetzen) + len(verwaist)
    if offen:
        rows = "\n".join(_zeile(eintrag) for eintrag in offen)
        neu = neu.rstrip("\n") + "\n" + rows
    if neu != text:
        (root / VERLAUF).write_text(neu + "\n", encoding="utf-8")
    zeilen_neu, _ = _tabelle((root / VERLAUF).read_text(encoding="utf-8"))
    rest = _zeilen_gebunden(root, zeilen_neu)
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
    text = _lese(root)
    if text is None:
        blocking.append(f"{VERLAUF} fehlt; Verlauf ist Pflicht")
        return
    zeilen, fehler = _tabelle(text)
    if fehler:
        blocking.append(f"{VERLAUF}: {fehler}")
        return
    ids = [zeile["id"] for zeile in zeilen]
    doppelt = sorted(id_ for id_, anzahl in Counter(ids).items() if anzahl > 1)
    if doppelt:
        blocking.append(f"Verlauf doppelt: {', '.join(doppelt)}")
    blocking.extend(_zeilen_gebunden(root, zeilen))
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
        from verlauf_prune import prune
        return prune(root)
    blocking: list[str] = []
    check(root, blocking)
    for item in blocking:
        print(f"BLOCK: {item}")
    return 1 if blocking else 0


if __name__ == "__main__":
    sys.exit(main())
