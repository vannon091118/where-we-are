"""Tokenizer und Tagger der Spielsprache.

Alle Sprachdaten kommen aus config/sprachmuster.json. Der Tagger kennt drei
Quellen: das Lexikon, die Endungsregeln des Sprachprofils und die
Grossschreibung. Was keine Quelle kennt, bleibt UNBEKANNT und wird als Luecke
gemeldet. Ein Platzhalter mit ungueltigem Namen wird KAPUTT, nicht geraten.
"""
from __future__ import annotations

import re
from dataclasses import dataclass

TOKEN = re.compile(r"\{[^{}]*\}|\d+(?:[.,]\d+)?|[A-Za-zÄÖÜäöüß][A-Za-zÄÖÜäöüß-]*|[%×·,.!?:]")
WORT = re.compile(r"^[A-Za-zÄÖÜäöüß]")
PLATZHALTER = re.compile(r"^\{([^{}]*)\}$")
NAME = re.compile(r"^[a-z_]+$")


@dataclass(frozen=True)
class Wort:
    text: str
    form: str


def _endung_form(klein: str, endungen: dict) -> str | None:
    for form in ("VINF", "VFIN", "ADJEKTIV", "NOMEN"):
        for suffix in endungen.get(form, []):
            if klein.endswith(suffix) and len(klein) > len(suffix):
                return form
    return None


def _form(wort: str, profil: dict, formen: dict) -> str:
    treffer = PLATZHALTER.match(wort)
    if treffer:
        name = treffer.group(1)
        if not NAME.match(name):
            return "KAPUTT"
        eintrag = formen.get(name, {})
        form = str(eintrag.get("form", "WORT"))
        return "PLATZHALTER" if form in {"ZAHL", "WORT", "NP"} else form
    if wort and wort[0].isdigit():
        return "ZAHL"
    if wort in {"%", "×"}:
        return "EINHEIT"
    if wort == ":":
        return "DOPPELPUNKT"
    if wort in {".", "!", "?", ",", "·"}:
        return "SATZZEICHEN"
    klein = wort.lower()
    lexikon = profil.get("lexikon", {})
    if klein in lexikon:
        return str(lexikon[klein])
    if wort[:1].isupper():
        return "NOMEN"
    return _endung_form(klein, profil.get("endungen", {})) or "UNBEKANNT"


def taggen(text: str, config: dict) -> list[Wort]:
    profil = config["sprachen"][config["sprache"]]
    formen = config.get("platzhalter", {})
    return [Wort(treffer.group(0), _form(treffer.group(0), profil, formen)) for treffer in TOKEN.finditer(text)]


def maskiere(text: str) -> str:
    return re.sub(r"\{[^{}]*\}", " ", text)


def _verbots_regex(config: dict):
    woerter = config["register"]["spiel"].get("verboteneWoerter", [])
    endungen = sorted(config["register"]["spiel"].get("flexionsendungen", []), key=len, reverse=True)
    if not woerter:
        return None
    suffix = f"(?:{'|'.join(re.escape(item) for item in endungen)})?" if endungen else ""
    ganz = '|'.join(re.escape(item) for item in woerter)
    koepfe = [re.escape(item) for item in woerter if len(item) >= 4]
    kompositum = f"|(?:{'|'.join(koepfe)})(?=[_a-zäöüß])" if koepfe else ""
    return re.compile(rf"(?i)(?<!\w)(?:(?:{ganz}){suffix}(?!\w){kompositum})")


def verbots_treffer(text: str, config: dict) -> list[str]:
    regex = _verbots_regex(config)
    if regex is None:
        return []
    ausnahmen = {str(wort).lower() for wort in config["register"]["spiel"].get("ausnahmen", [])}
    maskiert = maskiere(text)
    treffer: list[str] = []
    for match in regex.finditer(maskiert):
        wort = match.group(0)
        index = match.end()
        while index < len(maskiert) and (maskiert[index].isalpha() or maskiert[index] == "_"):
            wort += maskiert[index]
            index += 1
        if wort.lower() not in ausnahmen:
            treffer.append(wort)
    return treffer
