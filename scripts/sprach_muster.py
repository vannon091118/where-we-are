"""Satzmuster-Matcher der Spielsprache.

Der Matcher prueft eine Wortartenfolge gegen die Muster ihres Kontexts. Vier
Strukturmakros sind Syntax und gehoeren dem Motor: NP, WERT, INHALT und PP.
Welches Muster in welchem Kontext erlaubt ist, steht in der Config.
"""
from __future__ import annotations

from sprach_lexik import taggen, verbots_treffer


def _np_enden(forme: list[str], start: int) -> list[int]:
    index = start
    while index < len(forme) and forme[index] in {"ARTIKEL", "ADJEKTIV"}:
        index += 1
    if index < len(forme) and forme[index] == "NOMEN":
        return [index + 1]
    return []


def _wert_enden(forme: list[str], start: int) -> list[int]:
    stellen = []
    if start < len(forme) and forme[start] in {"PLATZHALTER", "ZAHL"}:
        stellen.append(start + 1)
    stellen.extend(_np_enden(forme, start))
    return sorted(set(stellen))


def _inhalt_enden(forme: list[str], start: int) -> list[int]:
    stellen: set[int] = set()
    offen = [start]
    gesehen: set[int] = set()
    while offen:
        index = offen.pop()
        if index in gesehen:
            continue
        gesehen.add(index)
        for ende in _wert_enden(forme, index):
            if ende > index:
                stellen.add(ende)
                offen.append(ende)
    return sorted(stellen)


def _pp_enden(forme: list[str], start: int) -> list[int]:
    if start < len(forme) and forme[start] == "PRAEPOSITION":
        return _np_enden(forme, start + 1)
    return []


def _enden(forme: list[str], start: int, name: str) -> list[int]:
    if name == "NP":
        return _np_enden(forme, start)
    if name == "WERT":
        return _wert_enden(forme, start)
    if name == "INHALT":
        return _inhalt_enden(forme, start)
    if name == "PP":
        return _pp_enden(forme, start)
    if start < len(forme) and forme[start] == name:
        return [start + 1]
    return []


def _passt(forme: list[str], index: int, muster: list[str]) -> bool:
    if not muster:
        return index == len(forme)
    kopf, rest = muster[0], muster[1:]
    optional = kopf.endswith("?")
    name = kopf[:-1] if optional else kopf
    if optional and _passt(forme, index, rest):
        return True
    return any(_passt(forme, ende, rest) for ende in _enden(forme, index, name))


def pruefe(text: str, kontext: dict, config: dict) -> list[str]:
    befunde: list[str] = []
    woerter = taggen(text, config)
    kaputt = sorted({wort.text for wort in woerter if wort.form == "KAPUTT"})
    if kaputt:
        befunde.append(f"Platzhalter kaputt: {', '.join(kaputt)}")
    forme = [wort.form for wort in woerter if wort.form not in {"SATZZEICHEN", "KAPUTT"}]
    if "UNBEKANNT" in forme:
        unbekannt = sorted({wort.text for wort in woerter if wort.form == "UNBEKANNT"})
        befunde.append(f"Wort nicht im Lexikon: {', '.join(unbekannt)}")
    if not any(_passt(forme, 0, muster) for muster in kontext.get("muster", [])):
        befunde.append(f"Satzmuster verfehlt: {' '.join(forme)} in Kontext {kontext['id']}")
    verbotszeichen = config["register"]["spiel"].get("verboteneZeichen", [])
    for wort in woerter:
        if wort.form == "SATZZEICHEN" and wort.text in verbotszeichen:
            befunde.append(f"verbotenes Satzzeichen im Spieltext: {wort.text}")
    gestutzt = text.rstrip()
    if gestutzt.endswith("?") and kontext["id"] != "frage":
        befunde.append(f"Fragezeichen ausserhalb des Kontexts frage: {kontext['id']}")
    if gestutzt.endswith(("!", "\u2026")):
        befunde.append("Satz endet mit Ausrufezeichen oder Auslassung")
    for wort in verbots_treffer(text, config):
        befunde.append(f"Prozesswort im Spieltext: {wort}")
    return befunde
