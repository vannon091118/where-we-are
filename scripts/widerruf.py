"""Widerruf: ein Evaluator, ein Renderer, eine Tabelle fuer alle Basisarten."""
from __future__ import annotations

import json
import re
import shutil
from pathlib import Path


def _befehle(teil: dict) -> list[str]:
    return [str(b).strip() for b in (teil.get("befehle") or []) if str(b).strip()]


def _beleg_gleich(root: Path, teil: dict) -> bool:
    """Vergleicht contentDigest von Beleg und Referenz; fehlend/unlesbar ist falsch."""
    werte = []
    for feld in ("pfad", "referenz"):
        pfad = str(teil.get(feld, "")).strip()
        if not pfad:
            return False
        try:
            daten = json.loads((root / pfad).read_text(encoding="utf-8"))
        except (OSError, json.JSONDecodeError):
            return False
        wert = str(daten.get("contentDigest", "")).strip()
        if not wert:
            return False
        werte.append(wert)
    return werte[0] == werte[1]


def _pruefe_befund(root: Path, eintrag: dict, katalog: list[dict], teil: dict) -> tuple[bool, str]:
    vorhanden = any(str(r.get("ausnahme", "")) == str(eintrag.get("id", "")) for r in katalog)
    return (not vorhanden), ("Befund vorhanden" if vorhanden else "kein Befund mehr")


def _pruefe_pfad(root: Path, eintrag: dict, katalog: list[dict], teil: dict) -> tuple[bool, str]:
    pfad = str(teil.get("pfad", "")).strip()
    if not pfad:
        return True, "Kriterium ohne Pfad"
    existiert = (root / pfad).exists()
    return existiert, (f"{pfad} existiert" if existiert else f"{pfad} fehlt")


def _pruefe_befehl(root: Path, eintrag: dict, katalog: list[dict], teil: dict) -> tuple[bool, str]:
    befehle = _befehle(teil)
    if not befehle:
        return True, "Kriterium ohne Befehl"
    fehlend = [b for b in befehle if shutil.which(b) is None]
    getroffen = not fehlend if teil.get("modus", "alle") == "alle" else len(fehlend) < len(befehle)
    if getroffen:
        return True, "im PATH: " + ", ".join(befehle)
    return False, "fehlt im PATH: " + ", ".join(fehlend)


def _pruefe_beleg(root: Path, eintrag: dict, katalog: list[dict], teil: dict) -> tuple[bool, str]:
    if _beleg_gleich(root, teil):
        return True, "Render-Beleg aktuell (contentDigest gleich)"
    return False, "Beleg veraltet (contentDigest ungleich oder fehlt)"


_BASIS = {
    "befund_offen": (_pruefe_befund, (), lambda teil: "kein Katalogeintrag mehr auf die Ausnahme verweist"),
    "pfad_existiert": (_pruefe_pfad, ("pfad",), lambda teil: f"`{teil.get('pfad', '')}` existiert"),
    "befehl_existiert": (_pruefe_befehl, ("befehle",),
                         lambda teil: (", ".join(_befehle(teil))
                                       + f" ({'alle' if teil.get('modus') == 'alle' else 'mindestens einer'}) im PATH liegen")),
    "beleg_gleich": (_pruefe_beleg, ("pfad", "referenz"),
                     lambda teil: "der Render-Beleg denselben contentDigest traegt wie der Inhalt"),
}


def basis(root: Path, eintrag: dict, katalog: list[dict], teil: dict) -> tuple[bool, str]:
    art = str(teil.get("art", ""))
    eintrag_basis = _BASIS.get(art)
    pruefer = eintrag_basis[0] if eintrag_basis else None
    if pruefer is None:
        return True, f"unbekannte Widerrufsart {art}"
    return pruefer(root, eintrag, katalog, teil)


def widerruf(root: Path, eintrag: dict, katalog: list[dict]) -> tuple[bool, str]:
    """Wertet den Widerruf aus: (ausgeloest, Begruendung)."""
    kriterium = eintrag.get("widerruf")
    if not isinstance(kriterium, dict):
        return True, "kein maschinelles Kriterium"
    teile = kriterium.get("oder")
    if not isinstance(teile, list) or not teile:
        teile = [kriterium]
    treffer: list[str] = []
    gruende: list[str] = []
    for teil in teile:
        if not isinstance(teil, dict):
            return True, "ungueltiger Widerrufsteil"
        ausgeloest, begruendung = basis(root, eintrag, katalog, teil)
        (treffer if ausgeloest else gruende).append(begruendung)
    if treffer:
        return True, " oder ".join(treffer)
    return False, " und ".join(gruende)


def basis_problem(teil) -> str | None:
    if not isinstance(teil, dict) or teil.get("art") not in _BASIS:
        return f"unbekannte Widerrufsart {teil.get('art') if isinstance(teil, dict) else teil}"
    for feld in _BASIS[teil["art"]][1]:
        wert = teil.get(feld)
        if isinstance(wert, list):
            if not [x for x in wert if str(x).strip()]:
                return f"Widerruf ohne {feld}"
        elif not str(wert or "").strip():
            return f"Widerruf ohne {feld}"
    return None


def widerruf_problem(kriterium) -> str | None:
    if not isinstance(kriterium, dict) or not str(kriterium.get("beschreibung", "")).strip():
        return "ohne maschinelles Widerrufskriterium"
    entscheidbar = str(kriterium.get("entscheidbar", "vollstaendig"))
    if entscheidbar not in ("vollstaendig", "teilweise"):
        return f"unbekannter Entscheidbarkeitsgrad {entscheidbar}"
    if entscheidbar == "teilweise" and not re.fullmatch(
            r"AUDIT_XXX_\d{3}", str(kriterium.get("audit", ""))):
        return "teilweise entscheidbar ohne AUDIT-Eintrag"
    teile = kriterium.get("oder")
    if teile is None:
        teile = [kriterium]
    if not isinstance(teile, list) or not teile:
        return "Widerruf ohne Teil"
    for teil in teile:
        problem = basis_problem(teil)
        if problem:
            return problem
    return None


def beschreibe(kriterium: dict) -> str:
    """Ein Renderer fuer alle Widerrufsarten; die Doku nutzt ihn mit."""
    teile = kriterium.get("oder")
    if not isinstance(teile, list) or not teile:
        teile = [kriterium]
    texte = [_BASIS[teil["art"]][2](teil) if teil.get("art") in _BASIS else "unbekannte Widerrufsart" for teil in teile]
    return "ausgeloest, sobald " + " oder ".join(texte)


def widerruf_zeilen(urteile: list[tuple[str, bool, str, str, str | None]], befund_anzahl: int) -> list[str]:
    vollstaendig = sum(1 for _i, _a, _g, art, _u in urteile if art == "vollstaendig")
    zeilen = [
        f"- Widerrufs-Eintraege: {len(urteile)} (config/sprach-ausnahmen.json); "
        f"vollstaendig: {vollstaendig}, teilweise: {len(urteile) - vollstaendig}",
        f"- Befund-Ausnahmen: {befund_anzahl} (config/sprach-befunde.json) - andere Menge als die Widerrufs-Eintraege",
    ]
    for ident, ausgeloest, begruendung, art, audit in urteile:
        zeile = f"- {ident}: {'ausgeloest' if ausgeloest else 'nicht ausgeloest'} ({begruendung}); {art} maschinell entscheidbar"
        if audit:
            zeile += f", nicht-maschine Teil: {audit}"
        zeilen.append(zeile)
    return zeilen
