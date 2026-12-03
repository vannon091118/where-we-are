"""Prueft Register, Arbeitsliste und Ausnahme-Kopplung auf einem Modell."""
from __future__ import annotations

import json
import re
import sys
from pathlib import Path

from audit_modell import REGISTER, RegisterModell, lade

AUSNAHMEN = Path("config") / "sprach-ausnahmen.json"
BELEG_RE = re.compile(r"(?:[\w.-]+/)+[\w.-]+:\d+(?:-\d+)?")
BELEG_PFAD = re.compile(r"`((?:[\w.-]+/)+[\w.-]+\.(?:json|py|md|c|js|yaml|yml))`")


def lade_ausnahmen(root: Path) -> list[dict]:
    try:
        daten = json.loads((root / AUSNAHMEN).read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError):
        return []
    return [e for e in daten.get("ausnahmen", []) if isinstance(e, dict)]


def pruefe_ausnahme_register(root: Path, modell: RegisterModell) -> list[str]:
    """Jede aktive Ausnahme zitiert ihren Audit im Status Ausnahme AUS-<id>."""
    status = modell.status
    ausnahmen = {str(e.get("id", "")).strip(): e for e in lade_ausnahmen(root)}
    fehler: list[str] = []
    for ident, eintrag in ausnahmen.items():
        audit = str(eintrag.get("audit", "")).strip()
        if audit not in status:
            fehler.append(f"Ausnahme {ident} zitiert fehlenden Audit {audit}")
        elif status[audit] == "erledigt":
            fehler.append(f"aktive Ausnahme {ident} zitiert erledigten Audit {audit}")
        elif status[audit] != f"Ausnahme {ident}":
            fehler.append(f"Audit {audit} traegt Status {status[audit]}, erwartet Ausnahme {ident}")
    for wert in status.values():
        treffer = re.fullmatch(r"Ausnahme (AUS-\d{3})", wert)
        if treffer and treffer.group(1) not in ausnahmen:
            fehler.append(f"Registerstatus {wert} ohne Ausnahme in config/sprach-ausnahmen.json")
    return fehler


def beleg_von(zeile) -> str:
    treffer = BELEG_RE.search(zeile.befund)
    if treffer:
        return treffer.group(0)
    pfad = BELEG_PFAD.search(zeile.befund)
    return f"{pfad.group(1)}:1" if pfad else ""


def erzeuge_arbeitsliste(modell: RegisterModell) -> str:
    if modell.fehler:
        return ""
    eintraege = []
    for zeile in modell.zeilen:
        if zeile.status == "erledigt":
            continue
        kurz = re.sub(r"\s+", " ", zeile.befund.split(". ")[0].replace("`", "")).strip().rstrip(".")
        if len(kurz) > 90:
            kurz = kurz[:87].rstrip() + "..."
        beleg = beleg_von(zeile) or "FEHLT"
        eintraege.append(
            f"- [ ] {zeile.ident} — {kurz} (Eigentümer: {zeile.owner}; Frist: {zeile.frist}; "
            f"Beleg: {beleg}; Status: {zeile.status})"
        )
    return ("## To-do\n\nJeder offene oder geduldete Punkt genau einmal, jeweils mit AUDIT-ID,\n"
            "Eigentümer, Frist, Beleg und Status.\nAusnahmen stehen mit drei Gründen, Prüfumfang, "
            "Ersatzbeleg und maschinellem Widerruf in\n[ausnahmen](ausnahmen.md).\n\n"
            + "\n".join(eintraege) + "\n")


def pruefe_arbeitsliste(modell: RegisterModell) -> list[str]:
    if modell.fehler:
        return list(modell.fehler)
    if "## To-do" not in modell.text or "## Entscheidungen" not in modell.text:
        return ["To-do-Abschnitt fehlt"]
    ist = modell.text.split("## To-do", 1)[1].split("## Entscheidungen", 1)[0].strip()
    soll = erzeuge_arbeitsliste(modell).split("## To-do", 1)[1].strip()
    return [] if ist == soll else ["Arbeitsliste veraltet: python3 scripts/audit_register.py --write"]


def pruefe_loc_audits(root: Path, modell) -> list[str]:
    """Jede LOC-Ausnahme nennt einen Audit, der im Register offen oder erledigt ist."""
    try:
        cfg = json.loads((root / "config" / "preflight.json").read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError):
        return ["Hotzone-Konfiguration nicht lesbar"]
    fehler = []
    for eintrag in cfg.get("hot_zone", {}).get("exceptions", []):
        audit = str(eintrag.get("audit", "")).strip()
        if not audit:
            fehler.append(f"LOC-Ausnahme {eintrag.get('path', '?')} ohne Audit")
        elif not (modell.status.get(audit) in ("offen", "erledigt") or str(modell.status.get(audit, "")).startswith("Ausnahme ")):
            fehler.append(f"LOC-Ausnahme {eintrag.get('path', '?')}: Audit {audit} fehlt oder ist nicht aktiv")
    return fehler


def pruefe_zuordnung(root: Path, urteile: list[tuple[str, bool, str, str, str | None]]) -> list[str]:
    """Prueft Register, Arbeitsliste, Ausnahmen und Zitate in beide Richtungen."""
    modell = lade(root)
    fehler = list(modell.fehler)
    if not modell.fehler:
        fehler.extend(pruefe_arbeitsliste(modell))
    register = modell.status
    arbeitsliste = set(modell.ids)
    fehler.extend(f"Registerpunkt ohne Beleg: {zeile.ident}" for zeile in modell.zeilen
                  if zeile.status != "erledigt" and not beleg_von(zeile))
    erwartet = {ident for ident, status in register.items() if status != "erledigt"}
    fehler.extend(f"Registerpunkt fehlt im To-do: {ident}" for ident in sorted(erwartet - arbeitsliste))
    fehler.extend(f"To-do ohne Registerpunkt: {ident}" for ident in sorted(arbeitsliste - set(register)))
    fehler.extend(f"To-do verweist auf erledigten Punkt: {ident}"
                  for ident in sorted(arbeitsliste & set(register)) if register[ident] == "erledigt")
    fehler.extend(pruefe_ausnahme_register(root, modell))
    fehler.extend(pruefe_loc_audits(root, modell))
    for _ident, _ausgeloest, _begruendung, _art, audit in urteile:
        if not audit:
            continue
        if audit not in register:
            fehler.append(f"zitierter AUDIT fehlt im Register: {audit}")
        if audit not in arbeitsliste:
            fehler.append(f"zitierter AUDIT fehlt im To-do: {audit}")
    return fehler


def schreibe_arbeitsliste(root: Path, modell: RegisterModell) -> int:
    if modell.fehler or any(not beleg_von(z) for z in modell.zeilen if z.status != "erledigt"):
        return -1
    kopf, rest = modell.text.split("## To-do", 1)
    _, entscheidungen = rest.split("## Entscheidungen", 1)
    block = erzeuge_arbeitsliste(modell)
    (root / REGISTER).write_text(
        kopf.rstrip("\n") + "\n\n" + block + "\n## Entscheidungen" + entscheidungen, encoding="utf-8")
    return block.count("\n- [ ]")


def selbsttest() -> None:
    """Prueft Tabellenform, Doppelkennung und Ausnahme-Kopplung auf einem Modell."""
    import tempfile

    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        datei = root / REGISTER
        datei.parent.mkdir(parents=True)
        datei.write_text("| AUDIT_XXX_001 | x | Kernel | - | offen |\n", encoding="utf-8")
        assert not lade(root).fehler
        datei.write_text("| AUDIT_XXX_001 | x | Kernel | - | offen | extra | extra |\n", encoding="utf-8")
        assert lade(root).fehler
        datei.write_text("| AUDIT_XXX_001 | x | Kernel | - | offen |\n| AUDIT_XXX_001 | y | Kernel | - | offen |\n", encoding="utf-8")
        assert any("doppelte" in f for f in lade(root).fehler)
        (root / "config").mkdir()
        (root / "config" / "sprach-ausnahmen.json").write_text(
            '{"ausnahmen": [{"id": "AUS-005", "audit": "AUDIT_XXX_005"}]}', encoding="utf-8")
        datei.write_text("| AUDIT_XXX_005 | x | Kernel | - | Ausnahme AUS-005 |\n", encoding="utf-8")
        assert not pruefe_ausnahme_register(root, lade(root))
        datei.write_text("| AUDIT_XXX_005 | x | Kernel | - | erledigt |\n", encoding="utf-8")
        assert any("erledigten" in f for f in pruefe_ausnahme_register(root, lade(root)))
        datei.write_text("| AUDIT_XXX_005 | x | Kernel | - | Ausnahme AUS-999 |\n", encoding="utf-8")
        assert any("ohne Ausnahme" in f for f in pruefe_ausnahme_register(root, lade(root)))
        datei.write_text("| AUDIT_XXX_005 | x | Kernel | - | Ausnahme AUS-005 |\n", encoding="utf-8")
        modell = lade(root)
        datei.write_text(modell.text + "\n" + erzeuge_arbeitsliste(modell) + "\n## Entscheidungen\n", encoding="utf-8")
        assert not pruefe_arbeitsliste(lade(root))
        datei.write_text(datei.read_text(encoding="utf-8").replace("AUDIT_XXX_005 —", "AUDIT_XXX_005 — DRIFT"), encoding="utf-8")
        assert pruefe_arbeitsliste(lade(root))


if __name__ == "__main__":
    root = Path(__file__).resolve().parent.parent
    modell = lade(root)
    if modell.fehler:
        print("BLOCK: " + "; ".join(modell.fehler))
        sys.exit(1)
    if "--write" in sys.argv:
        print(f"TO-DO geschrieben: {schreibe_arbeitsliste(root, modell)} Eintraege")
    else:
        print(f"REGISTER {len(modell.zeilen)} Zeilen, 0 Fehler")
