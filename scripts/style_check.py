"""Einstieg der Stilprüfung: Quellen lesen, prüfen, Bericht schreiben.

Der Einstieg enthält keine Regel. Er liest die Dateien, die der Motor braucht,
ruft sprach_pruefung.pruefe und übersetzt das Ergebnis in Exit-Code und Bericht.
"""
from __future__ import annotations

import json
import sys
from pathlib import Path

from sprach_pruefung import AUSNAHMEN, BEFUNDE, CONFIG, MATRIX, QUELLE, pruefe

ROOT = Path(__file__).resolve().parent.parent
FEST = (CONFIG, BEFUNDE, QUELLE, MATRIX, AUSNAHMEN, "docs/09-planning/ausnahmen.md")
BERICHT = ROOT / "artifacts" / "style-report.md"


def _dateien() -> list[str]:
    dateien = list(FEST)
    try:
        config = json.loads((ROOT / CONFIG).read_text(encoding="utf-8"))
        dateien.extend(config.get("inventar", {}).get("dateien", []))
    except (OSError, json.JSONDecodeError):
        pass
    return dateien


def _lesen() -> dict[str, str]:
    contents: dict[str, str] = {}
    for rel in _dateien():
        pfad = ROOT / rel
        try:
            contents[rel] = pfad.read_text(encoding="utf-8")
        except (OSError, UnicodeDecodeError):
            continue
    return contents


def main() -> int:
    contents = _lesen()
    blocking, offen = pruefe(contents)
    ausnahmen = [item for item in offen if item.startswith("AUSNAHME ")]
    offen = [item for item in offen if not item.startswith("AUSNAHME ")]
    widerruf_anzahl = 0
    try:
        widerruf_anzahl = len(json.loads((ROOT / AUSNAHMEN).read_text(encoding="utf-8")).get("ausnahmen", []))
    except (OSError, json.JSONDecodeError):
        pass
    status = "BLOCK" if blocking else "PASS"
    zeilen = [
        "# Stilbericht",
        "",
        f"- Ergebnis: {status}",
        f"- Blockaden: {len(blocking)}",
        f"- Offene Befunde: {len(offen)}",
        f"- Befund-Ausnahmen: {len(ausnahmen)} (config/sprach-befunde.json)",
        f"- Widerrufs-Eintraege: {widerruf_anzahl} (config/sprach-ausnahmen.json)",
        "- Quelle: content/strings.json",
        "- Prozesssicht: docs/11-interfaces/string-matrix.md",
        "- Config: config/sprachmuster.json",
        "",
        "## Blockaden",
        *([f"- {item}" for item in blocking] or ["- keine"]),
        "",
        "## Offene Befunde",
        *([f"- {item}" for item in offen] or ["- keine"]),
        "",
        "## Ausnahmen",
        *([f"- {item}" for item in ausnahmen] or ["- keine"]),
        "",
    ]
    BERICHT.parent.mkdir(parents=True, exist_ok=True)
    BERICHT.write_text("\n".join(zeilen), encoding="utf-8")
    sys.stdout.write("\n".join(zeilen))
    return 1 if blocking else 0


if __name__ == "__main__":
    sys.exit(main())
