"""Validiert Ausnahmen; Evaluator und Renderer liegen in widerruf.py."""
from __future__ import annotations

import json
from datetime import date
from pathlib import Path

from widerruf import basis, widerruf, widerruf_problem

PFLICHT = ("titel", "art", "audit", "pruefumfang", "ersatzbeleg", "widerruf", "ablauf")


def _katalog(root: Path) -> list[dict]:
    pfad = root / "config" / "sprach-befunde.json"
    try:
        daten = json.loads(pfad.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError):
        return []
    return [e for e in daten.get("befunde", []) if isinstance(e, dict)]


def _gruende_problem(gruende: list[str]) -> str | None:
    if len(gruende) != 3 or any(not g for g in gruende):
        return "nicht genau drei nichtleere Gruende"
    if len(set(gruende)) != 3:
        return "Gruende nicht eindeutig"
    if any(a != b and a in b for a in gruende for b in gruende):
        return "Gruende nicht unabhaengig (einer enthaelt einen anderen)"
    if any(len(g) < 25 for g in gruende):
        return "Grund zu kurz fuer eine Begruendung"
    return None


def _entscheidbar(eintrag: dict) -> tuple[str, str | None]:
    kriterium = eintrag.get("widerruf")
    if not isinstance(kriterium, dict):
        return "vollstaendig", None
    return str(kriterium.get("entscheidbar", "vollstaendig")), (str(kriterium.get("audit", "")).strip() or None)


def katalog_anzahl(root: Path) -> int:
    return len(_katalog(root))


def stand(root: Path) -> tuple[dict[str, dict], list[str], list[tuple[str, bool, str, str, str | None]]]:
    """Liest und validiert alle Ausnahmen; nur gueltige kommen zurueck."""
    pfad = root / "config" / "sprach-ausnahmen.json"
    doc_pfad = root / "docs" / "09-planning" / "ausnahmen.md"
    try:
        daten = json.loads(pfad.read_text(encoding="utf-8"))
        doc = doc_pfad.read_text(encoding="utf-8")
    except (OSError, json.JSONDecodeError):
        return {}, ["Ausnahmen nicht lesbar"], []
    katalog = _katalog(root)
    gueltig: dict[str, dict] = {}
    fehler: list[str] = []
    urteile: list[tuple[str, bool, str, str, str | None]] = []
    for eintrag in daten.get("ausnahmen", []):
        ident = str(eintrag.get("id", "")).strip()
        art = str(eintrag.get("art", "")).strip()
        probleme = [f"ohne {feld}" for feld in PFLICHT if not str(eintrag.get(feld, "")).strip()]
        gruende = [str(g).strip() for g in (eintrag.get("gruende") or [])]
        problem = _gruende_problem(gruende)
        if problem:
            probleme.append(problem)
        deckt = [str(m).strip() for m in (eintrag.get("deckt") or []) if str(m).strip()]
        if art == "pruefung" and not deckt:
            probleme.append("ohne deckt-Marker")
        if art == "befund" and not any(str(r.get("ausnahme", "")) == ident for r in katalog):
            probleme.append("von keinem Befund genutzt")
        widerruf_problem_wert = widerruf_problem(eintrag.get("widerruf"))
        if widerruf_problem_wert:
            probleme.append(widerruf_problem_wert)
        ausgeloest, begruendung = widerruf(root, eintrag, katalog)
        entscheidbar, audit = _entscheidbar(eintrag)
        urteile.append((ident or "ohne ID", ausgeloest, begruendung, entscheidbar, audit))
        if ausgeloest:
            probleme.append(f"Widerruf ausgeloest: {begruendung}")
        try:
            if date.fromisoformat(str(eintrag.get("ablauf", ""))) < date.today():
                probleme.append("abgelaufen")
        except ValueError:
            probleme.append("Ablauf ungueltig")
        if not ident:
            probleme.append("ohne ID")
        elif ident not in doc:
            probleme.append("fehlt in docs/09-planning/ausnahmen.md")
        if probleme:
            fehler.append(f"{ident or 'ohne ID'}: " + ", ".join(probleme))
        else:
            gueltig[ident] = {**eintrag, "deckt": deckt}
    return gueltig, fehler, urteile


def deckung(blocking: list[str], gueltig: dict[str, dict]) -> tuple[list[tuple[str, str]], list[str]]:
    """Trennt gedeckte von ungedeckten Blockaden; nur deckt-Marker entscheiden."""
    gedeckt: list[tuple[str, str]] = []
    ungedeckt: list[str] = []
    for item in blocking:
        treffer = None
        for ident, eintrag in gueltig.items():
            widerruf_wert = eintrag.get("widerruf") or {}
            if str(widerruf_wert.get("entscheidbar", "vollstaendig")) != "vollstaendig":
                continue
            if any(marker in item for marker in eintrag["deckt"]):
                treffer = ident
                break
        (gedeckt if treffer else ungedeckt).append((treffer, item) if treffer else item)
    return gedeckt, ungedeckt


def selbsttest() -> None:
    """Belegt Belegvergleich, Komposition und Schema bei jedem Preflight-Lauf."""
    import tempfile

    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        (root / "ev.json").write_text('{"contentDigest": "a"}', encoding="utf-8")
        (root / "par.json").write_text('{"contentDigest": "a"}', encoding="utf-8")
        teil = {"art": "beleg_gleich", "pfad": "ev.json", "referenz": "par.json"}
        assert basis(root, {}, [], teil)[0] is True
        (root / "par.json").write_text('{"contentDigest": "b"}', encoding="utf-8")
        assert basis(root, {}, [], teil)[0] is False
        (root / "ev.json").unlink()
        assert basis(root, {}, [], teil)[0] is False
        assert basis(root, {"id": "AUS-X"}, [{"ausnahme": "AUS-X"}], {"art": "befund_offen"})[0] is False
        assert widerruf(root, {"widerruf": {"oder": [{"art": "pfad_existiert", "pfad": "."}]}}, [])[0] is True
        assert widerruf(root, {"widerruf": {"oder": [{"art": "befehl_existiert", "befehle": ["gibt-es-nicht-xyz"]}]}}, [])[0] is False
        assert widerruf_problem({"beschreibung": "x", "art": "quatsch"}) is not None
        assert widerruf_problem({"beschreibung": "x", "oder": [{"art": "beleg_gleich", "pfad": "a", "referenz": "b"}]}) is None
