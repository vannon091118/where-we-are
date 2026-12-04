"""Erzeugt und prueft die lesbare Ausnahmen-Doku aus der Config."""
from __future__ import annotations

import json
import sys
from pathlib import Path

from widerruf import beschreibe

ROOT = Path(__file__).resolve().parent.parent
QUELLE = Path("config") / "sprach-ausnahmen.json"
ZIEL = Path("docs") / "09-planning" / "ausnahmen.md"


def erzeuge(root: Path) -> str:
    daten = json.loads((root / QUELLE).read_text(encoding="utf-8"))
    widerruf_anzahl = len(daten["ausnahmen"])
    befund_anzahl = len(json.loads((root / "config" / "sprach-befunde.json").read_text(
        encoding="utf-8")).get("befunde", []))
    befund_eintraege = sum(1 for e in daten["ausnahmen"] if e.get("art") == "befund")
    pruefung_eintraege = len(daten["ausnahmen"]) - befund_eintraege
    zeilen = [
        "# Ausnahmen: begründet, befristet, widerrufbar",
        "",
        "Eine Ausnahme ist kein Aufschub. Sie nennt genau drei unabhängige Gründe, den",
        "Prüfumfang, den Ersatzbeleg, ein Ablaufdatum und ein **maschinell ausgewertetes**",
        "Widerrufskriterium. Verbindliche Fassung ist `config/sprach-ausnahmen.json`;",
        "diese Datei wird daraus erzeugt (`python3 scripts/ausnahmen_doku.py`).",
        "",
        "Der Preflight validiert jede Ausnahme selbst und wertet das Widerrufskriterium",
        "pro Eintrag aus. Ein ausgelöstes Kriterium macht die Ausnahme ungültig, ihre",
        "Blockade ungedeckt, und der Exitcode folgt ausschließlich der Zahl ungedeckter",
        "Blockaden. LOC ist kein allgemeiner Ausnahmegrund; die eine LOC-Ausnahme ist befristet und auditiert (AUS-035).",
        "",
        f"Die {widerruf_anzahl} Widerrufs-Einträge in `config/sprach-ausnahmen.json` stehen neben {befund_anzahl}",
        f"Befund-Zeilen in `config/sprach-befunde.json`: {befund_eintraege} decken Befund-Zeilen, {pruefung_eintraege} decken",
        "Blockaden. Beide Zahlen sind verschiedene Mengen und werden getrennt benannt.",
        "",
        "## Ausnahmen",
        "",
    ]
    for eintrag in daten["ausnahmen"]:
        widerruf = eintrag["widerruf"]
        audit_satz = (" Nicht maschinell prüfbarer Teil: " + widerruf["audit"] + " (Register und To-do)."
                      if widerruf.get("entscheidbar") == "teilweise" else "")
        zeilen += [
            f"## {eintrag['id']}: {eintrag['titel']}",
            "",
            f"**Prüfumfang:** {eintrag['pruefumfang']}",
            "",
            "**Gründe:**",
            *[f"{nummer}. {grund}" for nummer, grund in enumerate(eintrag["gruende"], 1)],
            "",
            f"**Ersatzbeleg:** {eintrag['ersatzbeleg']}",
            "",
            f"**Widerruf (maschinell, {widerruf.get('entscheidbar', 'vollstaendig')}):** "
            f"{beschreibe(widerruf)}. {str(widerruf['beschreibung']).rstrip('.')}.{audit_satz}",
            "",
            f"**Ablauf:** {eintrag['ablauf']}.",
            "",
        ]
    return "\n".join(zeilen)


def pruefe(root: Path) -> list[str]:
    ziel = root / ZIEL
    try:
        ist = ziel.read_text(encoding="utf-8")
    except OSError:
        return ["Ausnahmen-Doku fehlt"]
    return [] if ist == erzeuge(root) else ["Ausnahmen-Doku veraltet: python3 scripts/ausnahmen_doku.py"]


def selbsttest() -> None:
    import tempfile

    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        (root / "config").mkdir()
        (root / "config" / "sprach-ausnahmen.json").write_text(
            json.dumps({"ausnahmen": [{
                "id": "AUS-001", "titel": "x", "art": "befund", "audit": "AUDIT_XXX_001",
                "gruende": ["a" * 30, "b" * 30, "c" * 30], "pruefumfang": "p",
                "ersatzbeleg": "e", "ablauf": "2099-01-01",
                "widerruf": {"art": "befund_offen", "beschreibung": "d"},
            }]}), encoding="utf-8")
        (root / "config" / "sprach-befunde.json").write_text('{"befunde": []}', encoding="utf-8")
        (root / ZIEL).parent.mkdir(parents=True)
        (root / ZIEL).write_text(erzeuge(root), encoding="utf-8")
        assert not pruefe(root)
        (root / ZIEL).write_text(erzeuge(root) + "\nDRIFT-PROBE", encoding="utf-8")
        assert pruefe(root)


def main() -> int:
    (ROOT / ZIEL).write_text(erzeuge(ROOT), encoding="utf-8")
    print("AUSNAHMEN geschrieben")
    return 0


if __name__ == "__main__":
    sys.exit(main())
