"""Synthetische Locale: ableitbarer Mechanik-Beleg, keine fertige Sprache.

Die Funktion verfremdet jedes Wort der deutschen Config und jedes Wort eines
Textes nach derselben Regel. Grammatik, Muster und Platzhalter bleiben
unveraendert. Aendert sich das Urteil trotzdem, ist der Motor nicht
config-getrieben. Diese Locale ist ausdruecklich kein Sprachprodukt.
"""
from __future__ import annotations

import re
from copy import deepcopy

UMSCHRIFT = str.maketrans({"ä": "ae", "ö": "oe", "ü": "ue", "ß": "ss",
                           "Ä": "Ae", "Ö": "Oe", "Ü": "Ue"})
WORT = re.compile(r"[A-Za-zÄÖÜäöüß]+")
PLATZHALTER = re.compile(r"\{[^{}]*\}")


def _wort(wort: str) -> str:
    kern = wort.translate(UMSCHRIFT)
    vorsatz = "Zu" if kern[:1].isupper() else "zu"
    return vorsatz + kern.lower()


def verfremde(text: str) -> str:
    """Verfremdet Woerter, laesst Platzhalter, Zahlen und Satzzeichen stehen."""
    offen: list[str] = []

    def merken(treffer: re.Match) -> str:
        offen.append(treffer.group(0))
        return f"\x00{len(offen) - 1}\x00"

    geschuetzt = PLATZHALTER.sub(merken, text)
    verfremdet = WORT.sub(lambda treffer: _wort(treffer.group(0)), geschuetzt)
    return re.sub(r"\x00(\d+)\x00", lambda treffer: offen[int(treffer.group(1))], verfremdet)


def synthetisch(config: dict) -> dict:
    """Kopie der Config mit verfremdetem Register und unveraenderten Mustern."""
    kopie = deepcopy(config)
    register = kopie["register"]["spiel"]
    register["verboteneWoerter"] = [_wort(wort) for wort in register["verboteneWoerter"]]
    register["ausnahmen"] = [_wort(wort) for wort in register.get("ausnahmen", [])]
    for profil in kopie.get("sprachen", {}).values():
        profil["lexikon"] = {_wort(wort): form for wort, form in profil.get("lexikon", {}).items()}
    return kopie
