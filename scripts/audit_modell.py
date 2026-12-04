"""Ein geparstes Register-Modell: eine Datei, ein Lesevorgang, alle Pruefungen."""
from __future__ import annotations

import re
from dataclasses import dataclass, field
from pathlib import Path

REGISTER = Path("docs") / "09-planning" / "audit-register.md"
ID_RE = re.compile(r"^AUDIT_XXX_\d{3}$")
STATUS_RE = re.compile(r"^(offen|erledigt|Ausnahme AUS-\d{3})$")


@dataclass(frozen=True)
class Zeile:
    ident: str
    befund: str
    owner: str
    frist: str
    status: str
    nummer: int


@dataclass
class RegisterModell:
    zeilen: list[Zeile] = field(default_factory=list)
    ids: list[str] = field(default_factory=list)
    fehler: list[str] = field(default_factory=list)
    text: str = ""

    @property
    def status(self) -> dict[str, str]:
        return {zeile.ident: zeile.status for zeile in self.zeilen}


def lade(root: Path) -> RegisterModell:
    """Liest Tabelle und Arbeitsliste in einem Durchgang; Fehler bleiben Daten."""
    datei = root / REGISTER
    try:
        text = datei.read_text(encoding="utf-8")
    except OSError as exc:
        return RegisterModell(fehler=[f"Register nicht lesbar: {exc}"])
    modell = RegisterModell(text=text)
    gesehen: set[str] = set()
    for nummer, line in enumerate(text.splitlines(), 1):
        if line.startswith("| AUDIT_"):
            felder = [f.strip() for f in line.strip().strip("|").split("|")]
            if len(felder) != 5:
                modell.fehler.append(f"Registerzeile {nummer}: {len(felder)} statt 5 Felder")
                continue
            ident, befund, owner, frist, status = felder
            if not ID_RE.fullmatch(ident):
                modell.fehler.append(f"Registerzeile {nummer}: ungueltige Kennung {ident}")
                continue
            if ident in gesehen:
                modell.fehler.append(f"Registerzeile {nummer}: doppelte Kennung {ident}")
            gesehen.add(ident)
            if not STATUS_RE.fullmatch(status):
                modell.fehler.append(f"Registerzeile {nummer}: ungueltiger Status {status}")
            modell.zeilen.append(Zeile(ident, befund, owner, frist, status, nummer))
        elif line.strip().startswith("- [ ]"):
            treffer = re.match(r"- \[ \] (AUDIT_XXX_\d{3})\b", line.strip())
            if not treffer:
                modell.fehler.append("Arbeitslistenzeile ohne AUDIT-Kennung")
                continue
            modell.ids.append(treffer.group(1))
    if len(modell.ids) != len(set(modell.ids)):
        modell.fehler.append("Arbeitsliste enthaelt doppelte Kennungen")
    return modell
