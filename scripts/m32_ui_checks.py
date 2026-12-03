#!/usr/bin/env python3
"""UI- und State-Prüfungen für den M3.2-Verifier.

Liest die UI-Dumps gegen denselben Kernzustand: Inspektor, Ursache am
Objekt, Trefferflächen, Textgrenzen und Rechtecküberlappung.
"""
from __future__ import annotations

import json

from m32_geometry import inside, overlap, text_bounds


def fail(errors: list[str], message: str) -> None:
    errors.append(message)


RES_NAMES = {0: "Ast", 1: "Holz", 2: "Stein", 3: "Feuerstein", 4: "Beeren",
             5: "Fasern", 6: "Getreide", 7: "Eisenerz", 8: "Kohle",
             14: "Steinaxt"}
TYPE_NAMES = {"store_tent": "Lager", "tree": "Baum", "stone_scatter": "Stein",
              "bush": "Staude", "ore_node": "Erz", "coal_node": "Kohle",
              "clear_ground": "Boden", "firepit": "Feuer", "field": "Feld"}
ACTIONS = {0: "Arbeit", 1: "Weg zum Essen", 2: "Mahlzeit", 3: "blockiert",
           4: "Weg zur Ruhe", 5: "Ruhe"}
SHORT_ACTIONS = {0: "Arbeit", 1: "Essen", 2: "isst", 3: "block.", 4: "Ruhe",
                 5: "Ruhe"}
WORK_SITE_TYPES = {"tree", "bush", "stone_scatter", "ore_node", "coal_node"}


def milli(value: int) -> str:
    sign = "-" if value < 0 else ""
    value = abs(value)
    return f"{sign}{value // 1000},{value % 1000 // 100}"


def by_id(widgets: list[dict]) -> dict[str, dict]:
    return {w.get("id"): w for w in widgets}


def expect_text(by_id_map: dict[str, dict], widget_id: str, expected: str,
                label: str, errors: list[str]) -> None:
    widget = by_id_map.get(widget_id)
    if not widget:
        fail(errors, f"{label}: Widget {widget_id} fehlt")
        return
    if widget.get("text") != expected:
        fail(errors, f"{label}: {widget_id} = {widget.get('text')!r}, erwartet {expected!r}")


def expected_cause(kind: str, item: dict, citizens: list[dict]) -> tuple[str, str]:
    """Liefert (Karte, Inspektor) aus demselben Kernzustand."""
    if kind == "person":
        if item["action"] == 2:
            return "isst", "Mahlzeit läuft"
        if item["action"] == 1:
            return "Essen", "geht zur Mahlzeit"
        if item["action"] == 3:
            return "block.", "blockiert: kein Vorrat"
        if item["action"] in (4, 5):
            return "ruht", "ruht sich aus"
        if item["workplace"] == 0:
            return "ohne", "ohne Arbeitsplatz"
        return "Arbeit", f"arbeitet · Zyklus {item['workProgress']}/100"
    if kind == "site":
        site_type = item["type"]
        if site_type not in WORK_SITE_TYPES:
            return "kein Platz", "kein Arbeitsplatz"
        worker = next((c for c in citizens if c["workplace"] == item["id"]), None)
        if not worker:
            return "kein Arbeiter", "kein Arbeiter"
        if item["stock"] <= 0:
            return "Arbeit läuft", "Vorrat leer"
        if worker["workRecipe"]:
            return "Rezeptarbeit", f"Person {worker['id']} · Rezept {worker['workProgress']}/100"
        return "Arbeit läuft", f"Person {worker['id']} · Zyklus {worker['workProgress']}/100"
    return "gebaut/frei", "gebaut · frei · 1×1"


def check_ui(sequence: str, view: str, kind: str, object_id: int, ui: dict,
             state: dict, run_shot: dict, run_hash: str, label: str,
             errors: list[str]) -> None:
    if ui.get("uiVersion") != "M3.2":
        fail(errors, f"{label}: uiVersion {ui.get('uiVersion')}")
    if ui.get("sequence") != sequence:
        fail(errors, f"{label}: Sequenz {ui.get('sequence')}")
    if ui.get("tick") != state.get("tick"):
        fail(errors, f"{label}: UI-Tick weicht ab")
    if ui.get("hash") != run_hash:
        fail(errors, f"{label}: UI-Hash weicht ab")
    if ui.get("selection") != {"kind": kind, "id": object_id}:
        fail(errors, f"{label}: Auswahlblock {ui.get('selection')}")
    if ui.get("scale") != run_shot.get("scale"):
        fail(errors, f"{label}: Skalierung weicht ab")
    if ui.get("letterbox") != run_shot.get("offset"):
        fail(errors, f"{label}: Letterbox weicht ab")
    if ui.get("resolution") != f"{run_shot['width']}x{run_shot['height']}":
        fail(errors, f"{label}: Auflösung weicht ab")
    if ui.get("clip") != [0, 0, 480, 270]:
        fail(errors, f"{label}: Clip falsch")

    widgets = ui.get("widgets", [])
    wmap = by_id(widgets)
    if len(wmap) != len(widgets):
        fail(errors, f"{label}: doppelte Widget-IDs")
    expected_widget = f"world.{kind}.{object_id}"
    selected = [w for w in widgets if w.get("selected")]
    if [w.get("id") for w in selected] != [expected_widget]:
        fail(errors, f"{label}: gewählt {[w.get('id') for w in selected]} statt {expected_widget}")
        return
    selected_widget = selected[0]
    if selected_widget.get("object") != {"kind": kind, "id": object_id}:
        fail(errors, f"{label}: Objektblock des gewählten Widgets falsch")
    if selected_widget.get("hitbox") != selected_widget.get("rect"):
        fail(errors, f"{label}: Trefferfläche ungleich gezeichnetem Rect")
    focused = [w.get("id") for w in widgets if w.get("focus")]
    if focused != [expected_widget]:
        fail(errors, f"{label}: Fokus {focused} statt {expected_widget}")
    disabled = [w for w in widgets if w.get("disabled")]
    if len(disabled) != 5 or any(not w.get("reason") for w in disabled):
        fail(errors, f"{label}: Disabled/Grund unvollständig")

    interaction = ui.get("interaction")
    if not interaction or interaction.get("type") != "click":
        fail(errors, f"{label}: Klick-Interaktion fehlt")
        return
    if not interaction.get("hit") or interaction.get("outside"):
        fail(errors, f"{label}: Klick nicht getroffen")
    if interaction.get("widget") != expected_widget:
        fail(errors, f"{label}: Klick-Widget {interaction.get('widget')}")
    if interaction.get("hitbox") != selected_widget.get("rect"):
        fail(errors, f"{label}: Klick-Hitbox weicht ab")
    screen = interaction.get("screen", [0, 0])
    reported = interaction.get("virtual", [0, 0])
    scale = run_shot["scale"]
    offset = run_shot["offset"]
    virtual = [(screen[0] - offset[0]) / scale, (screen[1] - offset[1]) / scale]
    if abs(virtual[0] - reported[0]) > 0.01 or abs(virtual[1] - reported[1]) > 0.01:
        fail(errors, f"{label}: Screen→Virtual falsch")
    rect = selected_widget.get("rect", [0, 0, 0, 0])
    if not (rect[0] <= reported[0] < rect[0] + rect[2]
            and rect[1] <= reported[1] < rect[1] + rect[3]):
        fail(errors, f"{label}: virtueller Klick liegt nicht im Objekt")

    world = wmap.get("world.panel", {}).get("rect", [0, 0, 0, 0])
    inspector = wmap.get("inspector.panel", {}).get("rect", [0, 0, 0, 0])
    if not inside(selected_widget.get("rect", [0, 0, 0, 0]), world):
        fail(errors, f"{label}: gewähltes Objekt außerhalb der Welt")
    cause_id = f"{expected_widget}.cause"
    cause = wmap.get(cause_id)
    if not cause:
        fail(errors, f"{label}: Ursache-Widget {cause_id} fehlt")
    else:
        if cause.get("role") != "cause" or not cause.get("text"):
            fail(errors, f"{label}: Ursache-Widget leer/falsch")
        if not inside(cause.get("rect", [0, 0, 0, 0]), selected_widget.get("rect", [0, 0, 0, 0])):
            fail(errors, f"{label}: Ursache nicht direkt am Objekt")
    insp_cause = wmap.get("inspector.cause")
    if not insp_cause or not insp_cause.get("text"):
        fail(errors, f"{label}: Inspektor-Ursache fehlt")
    for widget_id in ("inspector.name", "inspector.role", "inspector.cause"):
        widget = wmap.get(widget_id)
        if not widget or not inside(widget.get("rect", [0, 0, 0, 0]), inspector):
            fail(errors, f"{label}: {widget_id} fehlt/außerhalb des Inspektors")

    # Alle gezeichneten Texte müssen in ihr Rect passen und dürfen sich nicht
    # überlagern; Trefferflächen müssen exakt die gezeichneten Rects sein.
    texts = [w for w in widgets if w.get("text") and w.get("fontSize", 0) > 0]
    for widget in texts:
        if not widget.get("fits"):
            fail(errors, f"{label}: Text {widget.get('id')} passt nicht")
        if not inside(widget.get("rect", [0, 0, 0, 0]),
                      ui.get("clip", [0, 0, 480, 270])):
            fail(errors, f"{label}: {widget.get('id')} außerhalb des Clips")
    for index, first in enumerate(texts):
        a = text_bounds(first)
        for second in texts[index + 1:]:
            if overlap(a, text_bounds(second)):
                fail(errors, f"{label}: Textüberlappung {first.get('id')} / {second.get('id')}")

    cards = [w for w in widgets if w.get("object")]
    for widget in cards:
        if widget.get("hitbox") != widget.get("rect"):
            fail(errors, f"{label}: {widget.get('id')} Trefferfläche ungleich Rect")
    for index, first in enumerate(cards):
        for second in cards[index + 1:]:
            if overlap(first.get("rect", [0, 0, 0, 0]),
                       second.get("rect", [0, 0, 0, 0])):
                fail(errors, f"{label}: Trefferflächen überlappen {first.get('id')} / {second.get('id')}")

    # Inspektor-Felder gegen den Kernzustand.
    citizens = state.get("citizens", [])
    sites = {s["id"]: s for s in state.get("sites", [])}
    if kind == "person":
        item = next((c for c in citizens if c["id"] == object_id), None)
        if not item:
            fail(errors, f"{label}: Person fehlt im State")
            return
        expect_text(wmap, "inspector.name", f"PERSON {item['id']}", label, errors)
        expect_text(wmap, "inspector.hunger", str(item["hunger"]), label, errors)
        expect_text(wmap, "inspector.task", f"Aufgabe: {ACTIONS[item['action']]}", label, errors)
        site = sites.get(item["workplace"])
        site_text = (f"Site: #{site['id']} {TYPE_NAMES.get(site['type'], site['type'])}"
                     if site else "Site: keine")
        expect_text(wmap, "inspector.site", site_text, label, errors)
        expect_text(wmap, "inspector.recipe",
                    f"Rezept: {'gesetzt' if item['workRecipe'] else 'frei'} · {item['workProgress']}/100",
                    label, errors)
        expect_text(wmap, "inspector.cycles",
                    f"Zyklen: {item['workCycles']} · Rest {item['rest']}", label, errors)
    elif kind == "site":
        item = sites.get(object_id)
        if not item:
            fail(errors, f"{label}: Site fehlt im State")
            return
        expect_text(wmap, "inspector.name", f"SITE {object_id}", label, errors)
        resource = item["primary"]
        expect_text(wmap, "inspector.stock",
                    f"{RES_NAMES.get(resource, 'Rohstoff')} {milli(item['stock'])}",
                    label, errors)
        worker = next((c for c in citizens if c["workplace"] == object_id), None)
        expect_text(wmap, "inspector.task",
                    f"Arbeiter: Person {worker['id']}" if worker else "Arbeiter: keiner",
                    label, errors)
        # Der Inspektor nennt seit dem Raum-Umbau auch die Spanne; eine
        # natuerliche Staette ist immer 1x1.
        expect_text(wmap, "inspector.position",
                    f"Lage: Feld {item['x']},{item['y']} · 1×1", label, errors)
    else:
        room = next((r for r in state.get("rooms", []) if r["id"] == object_id), None)
        if not room:
            fail(errors, f"{label}: Raum fehlt im State")
            return
        expect_text(wmap, "inspector.name", f"RAUM {object_id}", label, errors)
        expect_text(wmap, "inspector.status", "gebaut", label, errors)
        expect_text(wmap, "inspector.position",
                    f"Lage: Feld {room['col']},{room['row']} · {room['width']}×{room['height']}",
                    label, errors)
        expect_text(wmap, "inspector.cost",
                    f"Kosten: {room['costBranch']} Ast · {room['costStone']} Stein",
                    label, errors)

    state_item = next((c for c in citizens if c["id"] == object_id), None) \
        if kind == "person" else sites.get(object_id) \
        if kind == "site" else next((r for r in state.get("rooms", [])
                                     if r["id"] == object_id), None)
    if state_item is not None:
        if kind == "person":
            state_item = {**state_item, "type": "person"}
        if kind == "room":
            state_item = {**state_item}
        short_cause, long_cause = expected_cause(kind, state_item, citizens)
        if cause and cause.get("text") != short_cause:
            fail(errors, f"{label}: Ursache am Objekt {cause.get('text')!r} statt {short_cause!r}")
        if insp_cause and insp_cause.get("text") != long_cause:
            fail(errors, f"{label}: Inspektor-Ursache {insp_cause.get('text')!r} statt {long_cause!r}")

    texts_blob = json.dumps(ui, ensure_ascii=False)
    for word in ("INSPEKTOR", "URSACHE", "STÄTTEN"):
        if word not in texts_blob:
            fail(errors, f"{label}: deutscher Text {word!r} fehlt")
