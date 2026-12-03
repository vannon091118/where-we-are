"""Prüfungen der Spielsprache gegen Config, Quelle und Prozesssicht.

Der Motor prüft vier Dinge: die Config gegen ihre eigene Grammatik, die Quelle
gegen Satzmuster und Register, die Prozesssicht spaltenweise gegen die Quelle
und die Spieltexte ausserhalb der Quelle gegen die eingefrorenen Befunde.
"""
from __future__ import annotations

import json
import re
from datetime import date

from sprach_inventar import literale, pruefe as inventar_pruefe
from sprach_locale import synthetisch, verfremde
from sprach_matrix import MATRIX, pruefe as matrix_pruefe
from sprach_muster import pruefe as muster_pruefe

QUELLE = "content/strings.json"
CONFIG = "config/sprachmuster.json"
BEFUNDE = "config/sprach-befunde.json"
AUSNAHMEN = "config/sprach-ausnahmen.json"
BRACES = re.compile(r"\{([^{}]*)\}")
NAME = re.compile(r"^[a-z_]+$")
AUDIT = re.compile(r"^AUDIT_XXX_\d{3}$")
FORMEN = {"ZAHL", "WORT", "NP"}
REGELN = {"inventar.fremd", "inventar.prozesswort", "inventar.dublette"}


def _lade(contents: dict[str, str], rel: str, blocking: list[str]):
    text = contents.get(rel)
    if text is None:
        blocking.append(f"Sprachdatei fehlt: {rel}")
        return None
    try:
        return json.loads(text)
    except json.JSONDecodeError as exc:
        blocking.append(f"{rel} unlesbar: {exc}")
        return None


def _kontext(config: dict, item_id: str):
    for kontext in config.get("kontexte", []):
        if any(item_id.startswith(praefix) for praefix in kontext.get("praefixe", [])):
            return kontext
    return None


def _pruefe_config(config: dict, blocking: list[str]) -> None:
    if config.get("sprache") not in config.get("sprachen", {}):
        blocking.append(f"{CONFIG}: Sprache ohne Profil: {config.get('sprache')}")
    struktur = config.get("struktur", {})
    bekannt = set(struktur.get("makros", {})) | set(struktur.get("wortarten", []))
    kontexte = config.get("kontexte", [])
    if not kontexte:
        blocking.append(f"{CONFIG}: keine Kontexte")
    gesehen: set[str] = set()
    for kontext in kontexte:
        ident = str(kontext.get("id", ""))
        if not ident or ident in gesehen:
            blocking.append(f"{CONFIG}: Kontext ohne eindeutige ID: {ident or 'leer'}")
        gesehen.add(ident)
        if not kontext.get("muster") or not kontext.get("praefixe"):
            blocking.append(f"{CONFIG}: Kontext ohne Muster oder Präfix: {ident}")
        for muster in kontext.get("muster", []):
            for token in muster:
                if token.rstrip("?") not in bekannt:
                    blocking.append(f"{CONFIG}: unbekanntes Mustertoken {token} in {ident}")
    register = config.get("register", {}).get("spiel", {})
    if not register.get("verboteneWoerter"):
        blocking.append(f"{CONFIG}: Verbotsliste ist leer")
    if not register.get("flexionsendungen"):
        blocking.append(f"{CONFIG}: keine Flexionsendungen für die Verbotsliste")
    for name, eintrag in config.get("platzhalter", {}).items():
        form = eintrag.get("form")
        if form not in FORMEN:
            blocking.append(f"{CONFIG}: Platzhalter {name} mit unbekannter Form {form}")
            continue
        for feld in (("numerus", "genus", "kasus") if form in {"NP", "WORT"} else ()):
            if not eintrag.get(feld):
                blocking.append(f"{CONFIG}: Platzhalter {name} ohne {feld}")
    faelle = {str(fall.get("kontext")): fall for fall in config.get("selbsttest", [])}
    for kontext in kontexte:
        fall = faelle.get(str(kontext.get("id")))
        if fall is None or not fall.get("pass") or not fall.get("fail"):
            blocking.append(f"{CONFIG}: Selbsttest fehlt oder unvollständig: {kontext.get('id')}")


def _pruefe_quelle(quelle: dict, config: dict, blocking: list[str], offen: list[str]) -> dict[str, str]:
    items = quelle.get("items")
    if not isinstance(items, list) or not items:
        blocking.append(f"{QUELLE}: keine Einträge")
        return {}
    typen = quelle.get("placeholders", {})
    config_typen = config.get("platzhalter", {})
    texte: dict[str, str] = {}
    gesehen: dict[str, str] = {}
    for index, item in enumerate(items):
        if not isinstance(item, dict):
            blocking.append(f"{QUELLE}: Eintrag {index} ist kein Objekt")
            continue
        item_id = str(item.get("id", ""))
        text = str(item.get("text", ""))
        if not item_id or not text:
            blocking.append(f"{QUELLE}: Eintrag {index} ohne id oder text")
            continue
        if not str(item.get("context", "")).strip():
            blocking.append(f"{QUELLE}: {item_id}: kein Kontext")
        if item_id in texte:
            blocking.append(f"{QUELLE}: id doppelt: {item_id}")
        texte[item_id] = text
        if text in gesehen:
            blocking.append(f"{QUELLE}: Dublette '{text}' in {item_id} und {gesehen[text]}")
        else:
            gesehen[text] = item_id
        for name in BRACES.findall(text):
            if not NAME.match(name):
                blocking.append(f"{QUELLE}: {item_id}: Platzhalter ungültig: {{{name}}}")
        dokumentiert = set(item.get("placeholders", []))
        benutzt = {name for name in BRACES.findall(text) if NAME.match(name)}
        for name in sorted(benutzt - dokumentiert):
            blocking.append(f"{QUELLE}: {item_id}: Platzhalter nicht deklariert: {{{name}}}")
        for name in sorted(dokumentiert - benutzt):
            blocking.append(f"{QUELLE}: {item_id}: Platzhalter deklariert aber unbenutzt: {{{name}}}")
        for name in sorted(benutzt - set(typen)):
            blocking.append(f"{QUELLE}: {item_id}: Platzhalter ohne Typ: {{{name}}}")
        for name in sorted(benutzt - set(config_typen)):
            blocking.append(f"{CONFIG}: Platzhalter ohne Semantik: {name}")
        kontext = _kontext(config, item_id)
        if kontext is None:
            blocking.append(f"{CONFIG}: kein Kontext für {item_id}")
            continue
        for befund in muster_pruefe(text, kontext, config):
            blocking.append(f"{QUELLE}: {item_id}: {befund}")
    unbestimmt = sorted(
        name for name, eintrag in config_typen.items()
        if eintrag.get("form") in {"NP", "WORT"}
        and any(eintrag.get(feld) == "unbekannt" for feld in ("numerus", "genus", "kasus"))
    )
    if unbestimmt:
        offen.append("Flexionsdaten unbestimmt (Genus/Kasus/Numerus): " + ", ".join(unbestimmt))
    return texte


def _pruefe_katalog(eintraege: list, blocking: list[str]) -> None:
    if not isinstance(eintraege, list):
        blocking.append(f"{BEFUNDE}: befunde ist keine Liste")
        return
    gesehen: set[tuple[str, str]] = set()
    for eintrag in eintraege:
        if not isinstance(eintrag, dict):
            blocking.append(f"{BEFUNDE}: Eintrag ist kein Objekt")
            continue
        label = f"{eintrag.get('regel')}:{eintrag.get('pfad')}"
        for feld in ("regel", "pfad", "eigentuemer", "grund", "ablauf", "audit"):
            if not str(eintrag.get(feld, "")).strip():
                blocking.append(f"{BEFUNDE}: {label} ohne {feld}")
        if eintrag.get("regel") not in REGELN:
            blocking.append(f"{BEFUNDE}: {label} mit unbekannter Regel")
        if not AUDIT.match(str(eintrag.get("audit", ""))):
            blocking.append(f"{BEFUNDE}: {label} mit ungültiger Audit-ID")
        try:
            date.fromisoformat(str(eintrag.get("ablauf", "")))
        except ValueError:
            blocking.append(f"{BEFUNDE}: {label} mit ungültigem Ablauf")
        if not isinstance(eintrag.get("anzahl"), int):
            blocking.append(f"{BEFUNDE}: {label} ohne ganzzahlige Anzahl")
        schluessel = (str(eintrag.get("regel")), str(eintrag.get("pfad")))
        if schluessel in gesehen:
            blocking.append(f"{BEFUNDE}: {label} doppelt")
        gesehen.add(schluessel)


def _pruefe_ausnahmen(contents: dict[str, str], daten, eintraege: list, blocking: list[str]) -> dict[str, dict]:
    liste = daten.get("ausnahmen", []) if isinstance(daten, dict) else None
    if not isinstance(liste, list):
        blocking.append(f"{AUSNAHMEN}: ausnahmen ist keine Liste")
        return {}
    bekannt: dict[str, dict] = {}
    for eintrag in liste:
        ident = str(eintrag.get("id", ""))
        if not ident or ident in bekannt:
            blocking.append(f"{AUSNAHMEN}: Ausnahme ohne eindeutige ID: {ident or 'leer'}")
            continue
        fehler = []
        for feld in ("titel", "art", "audit", "pruefumfang", "ersatzbeleg", "widerruf", "ablauf"):
            if not str(eintrag.get(feld, "")).strip():
                fehler.append(f"ohne {feld}")
        gruende = eintrag.get("gruende")
        if not isinstance(gruende, list) or len(gruende) != 3 or any(not str(g).strip() for g in gruende):
            fehler.append("braucht genau drei Gruende")
        deckt = eintrag.get("deckt", [])
        if not isinstance(deckt, list) or any(not str(wort).strip() for wort in deckt):
            fehler.append("deckt ungueltig")
        if eintrag.get("art") == "pruefung" and not deckt:
            fehler.append("Pruefungsausnahme ohne deckt-Marker")
        if not AUDIT.match(str(eintrag.get("audit", ""))):
            fehler.append("Audit-ID ungueltig")
        try:
            date.fromisoformat(str(eintrag.get("ablauf", "")))
        except ValueError:
            fehler.append("Ablauf ungueltig")
        else:
            if str(eintrag.get("ablauf")) < date.today().isoformat():
                fehler.append("abgelaufen")
        if fehler:
            blocking.append(f"{AUSNAHMEN}: {ident} " + ", ".join(fehler))
        bekannt[ident] = eintrag
    for eintrag in eintraege:
        if not isinstance(eintrag, dict):
            continue
        aus = str(eintrag.get("ausnahme", ""))
        if not aus:
            continue
        label = f"{eintrag.get('regel')}:{eintrag.get('pfad')}"
        treffer = bekannt.get(aus)
        if treffer is None:
            blocking.append(f"{BEFUNDE}: {label} verweist auf unbekannte Ausnahme {aus}")
        elif treffer.get("audit") != eintrag.get("audit"):
            blocking.append(f"{BEFUNDE}: {label} Ausnahme {aus} gehoert zu {treffer.get('audit')}")
    doc = contents.get("docs/09-planning/ausnahmen.md", "")
    for ident in bekannt:
        if ident not in doc:
            blocking.append(f"{AUSNAHMEN}: {ident} fehlt in docs/09-planning/ausnahmen.md")
    return bekannt


def _vergleiche(zaehler: dict[tuple[str, str], int], eintraege: list[dict], ausnahmen: dict[str, dict], blocking: list[str], offen: list[str]) -> None:
    heute = date.today().isoformat()
    index = {(str(e.get("regel")), str(e.get("pfad"))): e for e in eintraege if isinstance(e, dict)}
    for key, anzahl in sorted(zaehler.items()):
        label = f"{key[0]}:{key[1]}"
        eintrag = index.get(key)
        if eintrag is None:
            blocking.append(f"Neuer Sprachbefund ohne Eintrag: {label} ({anzahl})")
            continue
        if str(eintrag.get("ablauf", "")) < heute:
            blocking.append(f"Sprachbefund abgelaufen: {label} seit {eintrag.get('ablauf')}")
        if int(eintrag.get("anzahl", -1)) != anzahl:
            blocking.append(f"Sprachbefund verändert: {label} alt {eintrag.get('anzahl')} neu {anzahl}")
        aus = str(eintrag.get("ausnahme", ""))
        if aus and aus in ausnahmen:
            offen.append(f"AUSNAHME {aus}: {label}: {anzahl} ({eintrag.get('audit')})")
        else:
            offen.append(f"{label}: {anzahl} ({eintrag.get('audit')})")
    for key in sorted(set(index) - set(zaehler)):
        blocking.append(f"Sprachbefund ohne Fund: {key[0]}:{key[1]} — Eintrag entfernen")


def _selbsttest(config: dict, texte: dict[str, str], blocking: list[str]) -> None:
    kopie = json.loads(json.dumps(config))
    label = next((k for k in kopie.get("kontexte", []) if k.get("id") == "label"), None)
    if label is not None:
        label["muster"] = [["NOMEN", "DOPPELPUNKT", "WERT"]]
        if not muster_pruefe("Tag {day}", label, kopie):
            blocking.append(f"{CONFIG}: geaendertes Muster aendert das Urteil nicht (Naht)")
    locale = synthetisch(config)
    for fall in config.get("selbsttest", []):
        kontext = next((k for k in config.get("kontexte", []) if k.get("id") == fall.get("kontext")), None)
        if kontext is None:
            blocking.append(f"Selbsttest: unbekannter Kontext {fall.get('kontext')}")
            continue
        lokal = next((k for k in locale.get("kontexte", []) if k.get("id") == fall.get("kontext")), None)
        faelle = [(text, False) for text in fall.get("pass", [])] + [(text, True) for text in fall.get("fail", [])]
        for text, soll in faelle:
            befunde = muster_pruefe(text, kontext, config)
            if bool(befunde) != soll:
                blocking.append(f"Selbsttest: Urteil falsch: {text} ({befunde[0] if befunde else 'kein Befund'})")
            if lokal is None:
                blocking.append("Locale-Naht: Kontext fehlt")
            elif bool(muster_pruefe(verfremde(text), lokal, locale)) != soll:
                blocking.append(f"Locale-Naht: Urteil weicht ab: {text}")
    quelle = set(texte.values())
    kandidat = next((text for text in quelle if re.fullmatch(r"[A-Za-zÄÖÜäöüß {}]+", text)), "Tag {day}")
    mehrzeilig = kandidat.replace(" ", r"\n", 1) if " " in kandidat else kandidat + r"\n"
    for probe, soll_fremd in (
        (f'host_font_draw(0, 0, "{mehrzeilig}", 1.0);', False),
        (f'host_font_draw(0, 0, "{mehrzeilig}!", 1.0);', True),
    ):
        treffer = literale("host/probe.c", probe)
        fremd = any(text not in quelle for text in treffer)
        if fremd != soll_fremd:
            blocking.append(f"Mehrzeiler-Naht: Vergleich falsch ({mehrzeilig!r}, fremd={fremd})")


def pruefe(contents: dict[str, str]) -> tuple[list[str], list[str]]:
    blocking: list[str] = []
    offen: list[str] = []
    config = _lade(contents, CONFIG, blocking)
    if config is None:
        return blocking, offen
    _pruefe_config(config, blocking)
    quelle = _lade(contents, QUELLE, blocking)
    texte: dict[str, str] = {}
    if quelle is not None:
        texte = _pruefe_quelle(quelle, config, blocking, offen)
        matrix_pruefe(contents, quelle, quelle.get("placeholders", {}), blocking)
    _selbsttest(config, texte, blocking)
    eintraege: list = []
    befund_text = contents.get(BEFUNDE)
    if befund_text is None:
        blocking.append(f"Sprachdatei fehlt: {BEFUNDE}")
    else:
        try:
            eintraege = json.loads(befund_text).get("befunde", [])
        except json.JSONDecodeError as exc:
            blocking.append(f"{BEFUNDE} unlesbar: {exc}")
    _pruefe_katalog(eintraege, blocking)
    ausnahmen_daten = _lade(contents, AUSNAHMEN, blocking) or {}
    ausnahmen = _pruefe_ausnahmen(contents, ausnahmen_daten, eintraege, blocking)
    _vergleiche(inventar_pruefe(contents, config, texte, blocking), eintraege, ausnahmen, blocking, offen)
    return blocking, offen
