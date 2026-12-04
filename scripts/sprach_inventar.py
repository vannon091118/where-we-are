"""Inventar der Spieltexte ausserhalb der Quelle.

Der Scanner liest C-Zeichenliterale und JavaScript-Textsenken, entschaerft
Escapes, normalisiert Formate und zaehlt fremde Texte, Prozesswoerter und
Dubletten je Datei. Eine fehlende Inventardatei blockiert, damit die Abdeckung
nicht still schrumpft.
"""
from __future__ import annotations

import re
from collections import Counter

from sprach_lexik import verbots_treffer

C_LITERAL = re.compile(r'"((?:[^"\\]|\\.)*)"')
JS_LITERAL = re.compile(r"`((?:\\.|[^`\\])*)`|\"((?:\\.|[^\"\\])*)\"|'((?:\\.|[^'\\])*)'")
JS_ESCAPE = re.compile(r"\$\{[^}]*\}")
ESCAPE = re.compile(r"\\u([0-9a-fA-F]{4})|\\(.)")
FORMAT = re.compile(r"%[-#0-9.]*[dsluf]")
SENKEN = (".textContent", ".innerHTML", ".setAttribute(", ".title", ".placeholder", "say(", "alert(")
C_SENKEN = ("host_font_draw(", "snprintf(", "strcpy(", "strcat(", "draw_text(")


def _entschaerfe(text: str) -> str:
    def ersatz(treffer: re.Match) -> str:
        if treffer.group(1):
            return chr(int(treffer.group(1), 16))
        return {"n": "\n", "t": "\t", "r": ""}.get(treffer.group(2), treffer.group(2))

    return ESCAPE.sub(ersatz, text)


def _normal(text: str) -> str:
    entschaerft = FORMAT.sub("{wert}", JS_ESCAPE.sub("{wert}", _entschaerfe(text)))
    return " ".join(entschaerft.split())


def _aussagen(rel: str, source: str) -> list[str]:
    zeilen = source.splitlines()
    aussagen: list[str] = []
    index = 0
    while index < len(zeilen):
        zeile = zeilen[index]
        if rel.endswith((".c", ".h")):
            if zeile.lstrip().startswith("#") or not any(senke in zeile for senke in C_SENKEN):
                index += 1
                continue
            puffer = zeile
            while puffer.count("(") > puffer.count(")") and index + 1 < len(zeilen):
                index += 1
                puffer += "\n" + zeilen[index]
            aussagen.append(puffer)
        else:
            if not any(senke in zeile for senke in SENKEN):
                index += 1
                continue
            puffer = zeile
            while puffer.count("`") % 2 == 1 and index + 1 < len(zeilen):
                index += 1
                puffer += "\n" + zeilen[index]
            aussagen.append(puffer)
        index += 1
    return aussagen


def literale(rel: str, source: str) -> list[str]:
    gefunden: list[str] = []
    for aussage in _aussagen(rel, source):
        if rel.endswith((".c", ".h")):
            kandidaten = C_LITERAL.findall(aussage)
        else:
            kandidaten = [a or b or c for a, b, c in JS_LITERAL.findall(aussage)]
        for text in kandidaten:
            text = _normal(text)
            if not re.search(r"[A-Za-zÄÖÜäöüß]", text):
                continue
            if text.startswith("BLOCK") or text.endswith((".h", ".c", ".js", ".ttf", ".json", ".png")):
                continue
            gefunden.append(text)
    return gefunden


def pruefe(contents: dict[str, str], config: dict, texte: dict[str, str], blocking: list[str]) -> dict[tuple[str, str], int]:
    quelle = set(texte.values())
    zaehler: dict[tuple[str, str], int] = {}
    alle: list[str] = []
    for rel in config.get("inventar", {}).get("dateien", []):
        source = contents.get(rel)
        if source is None:
            blocking.append(f"Inventardatei fehlt: {rel}")
            continue
        gefunden = literale(rel, source)
        fremd = [text for text in gefunden if text not in quelle]
        prozess = sum(len(verbots_treffer(text, config)) for text in gefunden)
        dubletten = len(gefunden) - len(set(gefunden))
        alle.extend(gefunden)
        for regel, anzahl in (("inventar.fremd", len(fremd)), ("inventar.prozesswort", prozess), ("inventar.dublette", dubletten)):
            if anzahl:
                zaehler[(regel, rel)] = anzahl
    global_dubletten = sum(1 for text, anzahl in Counter(alle).items() if anzahl > 1)
    if global_dubletten:
        zaehler[("inventar.dublette", "*")] = global_dubletten
    return zaehler
