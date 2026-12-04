#!/usr/bin/env python3
"""Ein Eigentuemer fuer das Verlaufsformat: Tabelle, Dokument, Pruefung.

`preflight_verlauf` und `verlauf_prune` benutzen nur diese oeffentliche API;
kein Modul baut Zeilen, Koepfe oder Dokumente selbst zusammen.
"""
from __future__ import annotations

from pathlib import Path

VERLAUF = "docs/00-governance/agent-verlauf.md"
DOKUMENTE = "verlauf"
SPALTEN = 6
KOPF = "| ID | Datum | Art | Lauf | Status | Dokument |"
TRENNER = "|---|---|---|---|---|---|"
FENCE = "~~~~"


def tabelle(text: str) -> tuple[list[dict[str, str]], str | None]:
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


def link(id_: str) -> str:
    return f"[verlauf/{id_}.md](../../verlauf/{id_}.md)"


def kopf(dokument: str) -> dict[str, str]:
    felder: dict[str, str] = {}
    for zeile in dokument.splitlines():
        if not zeile.startswith("- ") or ":" not in zeile:
            continue
        name, wert = zeile[2:].split(":", 1)
        felder[name.strip()] = wert.strip()
    return felder


def pruefe_dokument(dokument: str, eintrag: dict[str, str]) -> str | None:
    """Kopf und Inhalt muessen exakt zum lokalen Artefakt passen."""
    titel = dokument.splitlines()[0].strip() if dokument.splitlines() else ""
    if titel != f"# {eintrag['id']}":
        return f"Titel {titel!r} statt '# {eintrag['id']}'"
    felder = kopf(dokument)
    soll = {
        "Datum": eintrag["datum"], "Art": eintrag["art"],
        "Lauf": eintrag["lauf"], "Status": eintrag["status"],
        "Lokale Quelle": f"`{eintrag['quelle']}`",
        "Inhalt sha256": f"`{eintrag['digest']}`",
    }
    for name, wert in soll.items():
        if felder.get(name) != wert:
            return f"Kopf {name}={felder.get(name)!r} statt {wert!r}"
    teile = dokument.split(FENCE)
    if len(teile) < 3 or not teile[1].startswith("text\n"):
        return "Inhalt nicht eingefasst"
    if teile[1][len("text\n"):].rstrip("\n") != eintrag["inhalt"].rstrip():
        return "Inhalt weicht vom lokalen Artefakt ab"
    return None


def dokument(eintrag: dict[str, str]) -> str:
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


def zeile(eintrag: dict[str, str]) -> str:
    return (
        f"| {eintrag['id']} | {eintrag['datum']} | {eintrag['art']} | "
        f"{eintrag['lauf']} | {eintrag['status']} | {link(eintrag['id'])} |"
    )


def ohne(text: str, ids: set[str]) -> str:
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


def ersetzt(text: str, ersetzen: dict[str, str]) -> str:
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


def zeilen_gebunden(root: Path, zeilen: list[dict[str, str]]) -> list[str]:
    """Die sichtbare Zeile muss exakt zum Kopf des verlinkten Dokuments passen."""
    abweichungen: list[str] = []
    for zeile in zeilen:
        id_ = zeile["id"]
        if zeile["dokument"] != link(id_):
            abweichungen.append(
                f"Verlaufszeile {id_}: Link {zeile['dokument']!r} statt {link(id_)!r}"
            )
            continue
        try:
            dokument = (root / DOKUMENTE / f"{id_}.md").read_text(encoding="utf-8")
        except OSError:
            abweichungen.append(f"Verlaufszeile {id_}: Dokument fehlt")
            continue
        felder = kopf(dokument)
        for name, schluessel in (
            ("Datum", "datum"), ("Art", "art"), ("Lauf", "lauf"), ("Status", "status"),
        ):
            if felder.get(name) != zeile[schluessel]:
                abweichungen.append(
                    f"Verlaufszeile {id_}: {name}={zeile[schluessel]!r} "
                    f"statt Kopf {felder.get(name)!r}"
                )
    return abweichungen


def lese(root: Path) -> str | None:
    try:
        return (root / VERLAUF).read_text(encoding="utf-8")
    except OSError:
        return None


