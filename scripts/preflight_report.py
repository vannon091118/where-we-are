"""Baut den Preflight-Bericht aus Abschnittsobjekten; keine Regel, nur Text."""
from __future__ import annotations

from dataclasses import dataclass

from preflight_budget import summary_rows
from widerruf import widerruf_zeilen


@dataclass
class GitStand:
    changes: dict
    skipped: dict
    dateien: int


@dataclass
class Budget:
    hard_cap: int | None
    aktiv: bool
    quelle: str
    stats: dict
    limits: dict
    notes: list[str]


@dataclass
class Ausnahmen:
    urteile: list
    befund_anzahl: int
    gedeckt: list
    ungedeckt: list
    gueltig: dict


@dataclass
class Ergebnis:
    status: str
    sprache: str
    build: str
    offen: list[str]
    warnungen: list[str]
    blockaden: list[str]


@dataclass
class ReportDaten:
    git: GitStand
    budget: Budget
    ausnahmen: Ausnahmen
    ergebnis: Ergebnis


def baue_bericht(daten: ReportDaten) -> str:
    def reihen(paare: dict) -> list[str]:
        return [f"- `{state}` {path}" for path, state in sorted(paare.items())]

    e, b, a, g = daten.ergebnis, daten.budget, daten.ausnahmen, daten.git
    zeilen = [
        "# Preflight-Bericht", "", f"- Ergebnis: {e.status}",
        f"- Sprache: {e.sprache}",
        f"- Harte Obergrenze: {b.hard_cap if b.hard_cap is not None else 'nicht verfügbar'} nichtleere Zeilen",
        "- Primärmetrik: Code-Zeilen je Kategorie; Kommentarzeilen separat",
        f"- Kategorie-Limits: {'berechnet und aktiv' if b.aktiv else 'nicht verfügbar'}",
        f"- Grenzquelle: {b.quelle}",
        "- Commit aus diesem Lauf: nein", "",
        "## Git-Änderungen", *(reihen(g.changes) or ["- keine erkannten Änderungen"]), "",
        "## Ausgeschlossene Änderungen", *(reihen(g.skipped) or ["- keine"]), "",
        "## Dateien", f"- geprüft: {g.dateien}", "",
        "## Tests",
        *([f"- {z}" for z in e.build.splitlines() if z.strip()] if e.build.strip()
          else ["- keine Testsumme gemeldet"]),
        "",
        "## Hotzone-Budgets", *summary_rows(b.stats, b.limits), "",
        "## Budget-Hinweise", *([f"- {item}" for item in b.notes] or ["- keine"]), "",
        "## Sprachbefunde", *([f"- {item}" for item in e.offen] or ["- keine"]), "",
        "## Hinweise", *([f"- {item}" for item in e.warnungen] or ["- keine"]), "",
        "## Ausnahme-Widerruf",
        *(widerruf_zeilen(a.urteile, a.befund_anzahl) or ["- keine Ausnahmen"]),
        "",
        "## Ausnahme-Deckung",
        *([f"- gedeckt [{ident}] {text}" for ident, text in a.gedeckt] or ["- keine gedeckten Blockaden"]),
        *([f"- ungedeckt: {text}" for text in a.ungedeckt] or ["- keine ungedeckten Blockaden"]),
        f"- gueltige Ausnahmen: {', '.join(sorted(a.gueltig)) or 'keine'}",
        "",
        "## Blockaden", *([f"- {item}" for item in e.blockaden] or ["- keine"]), "",
    ]
    return "\n".join(zeilen)


def selbsttest() -> None:
    text = baue_bericht(ReportDaten(
        git=GitStand({}, {}, 1),
        budget=Budget(500, True, "x", {}, {}, []),
        ausnahmen=Ausnahmen([], 0, [], [], {}),
        ergebnis=Ergebnis("PASS", "de", "", [], [], []),
    ))
    for kopf in ("# Preflight-Bericht", "## Ausnahme-Widerruf", "## Ausnahme-Deckung", "## Blockaden"):
        assert kopf in text
    assert "- Ergebnis: PASS" in text
