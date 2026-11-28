#!/usr/bin/env python3
"""Verifier fuer die sichtbare M3.4-Sequenz S4 (Beduerfnisse/Wissen).

Prueft echte Kern-Commands, Endzustand, neun PNGs/UI-Dumps in drei
Aufloesungen, Klickpfade, Textflaechen und die Byte-Wiederholung.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import subprocess
import sys
from pathlib import Path

from m32_geometry import decode_rgba, inside, overlap, text_bounds

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "docs" / "09-planning" / "bilder"
EXE = ROOT / "host" / "build" / "where-we-are-host.exe"
COMMAND_FILE = ROOT / "host" / "s4_commands.txt"
RUN = OUT / "raylib-m3.4-s4-run.json"
STATE = OUT / "raylib-m3.4-s4-state.json"
SEED = 20261128
START_HASH = "1a6d02ea5126b8341289f1b60d311749dc0093b5b7db83ff4c08af7d75b25d60"
END_HASH = "c8416f86c03e6531d310adf728ba37c55cb77f1cd83cd17a30e03bdec3f29064"

VIEWS = ("bedarf", "mahlzeit", "wissen")
SELECTED = (5, 2, 1)
PHASES = ("BEDARF", "MAHLZEIT", "WISSEN")
TICKS = (10, 90, 4490)
RESOLUTIONS = ((960, 540), (1280, 720), (1920, 1080))


def layout_for(width: int, height: int) -> tuple[int, int, int]:
    scale = max(1, min(width // 480, height // 270))
    return scale, (width - 480 * scale) // 2, (height - 270 * scale) // 2


def fail(errors: list[str], message: str) -> None:
    errors.append(message)


def load(path: Path, errors: list[str]) -> dict:
    try:
        return json.loads(path.read_text(encoding="utf-8"))
    except (OSError, ValueError) as exc:
        fail(errors, f"{path.name}: {exc}")
        return {}


def commands(errors: list[str]) -> list[str]:
    try:
        return [line for line in COMMAND_FILE.read_text(encoding="utf-8").splitlines()
                if line and not line.startswith("#")]
    except OSError as exc:
        fail(errors, f"{COMMAND_FILE.name}: {exc}")
        return []


def check_state(state: dict, run: dict, errors: list[str]) -> None:
    if run.get("sequence") != "S4":
        fail(errors, "Run-Sequenz ist nicht S4")
    if run.get("seed") != SEED:
        fail(errors, "Seed weicht ab")
    expected = commands(errors)
    if run.get("commands") != expected or state.get("commands") != expected:
        fail(errors, "Run/State-Commands weichen von s4_commands.txt ab")
    if run.get("tick") != 4490 or state.get("tick") != 4490:
        fail(errors, "Tick ist nicht 4490")
    if run.get("day") != 31 or state.get("day") != 31:
        fail(errors, "Tag ist nicht 31")
    if run.get("startHash") != START_HASH:
        fail(errors, "StartHash weicht ab")
    if run.get("hash") != END_HASH or state.get("hash") != END_HASH:
        fail(errors, "Kernhash weicht ab")
    if state.get("selection") != {"kind": "person", "id": 1}:
        fail(errors, "Endauswahl ist nicht Person 1")
    if state.get("selected") != 1:
        fail(errors, "Kernauswahl ist nicht Person 1")
    citizens = {c.get("id"): c for c in state.get("citizens", [])}
    if len(citizens) != 5:
        fail(errors, "5 Buerger erwartet")
    for cid in (1, 2, 3):
        citizen = citizens.get(cid, {})
        if citizen.get("workplace") != 5 or citizen.get("workRecipe") != 12:
            fail(errors, f"Person {cid} arbeitet nicht an Erz 5 mit Rezept 12")
    for cid in (4, 5):
        citizen = citizens.get(cid, {})
        if citizen.get("workplace") != 4 or citizen.get("workRecipe") != 0:
            fail(errors, f"Person {cid} arbeitet nicht am Busch 4")
    resources = {r.get("id"): r.get("amount") for r in state.get("resources", [])}
    if resources.get(4) != 176375 or resources.get(1) != 1000:
        fail(errors, f"Lager nach S4 falsch: Beeren {resources.get(4)}, Holz {resources.get(1)}")
    if resources.get(15) != 7000 or resources.get(3) != 1010:
        fail(errors, f"Werkzeug/Feuerstein falsch: Picke {resources.get(15)}, Flint {resources.get(3)}")
    knowledge = state.get("knowledge", {})
    if knowledge.get("known") != 1:
        fail(errors, "keine Erkenntnis im Endzustand")
    pools = knowledge.get("pools", [])
    if len(pools) < 3 or pools[2] < 8000:
        fail(errors, f"Extraktionspool unter 8000: {pools}")
    if state.get("provisions", {}).get("citizens") != 5:
        fail(errors, "Versorgung fuehrt nicht 5 Buerger")
    if state.get("status", {}).get("gameOver") != 0:
        fail(errors, "Spiel ist vorzeitig beendet")
    evidence = run.get("evidence", {})
    if evidence.get("foodStart") != 42000:
        fail(errors, "Startnahrung ist nicht 42000")
    if evidence.get("foodEnd") != resources.get(4):
        fail(errors, "Evidenz-Lager weicht vom Zustand ab")
    if evidence.get("known") != 1 or evidence.get("recipe14") != 1:
        fail(errors, "Erkenntnis/Rezept 14 nicht frei")
    if evidence.get("extractionPool") != pools[2]:
        fail(errors, "Evidenz-Pool weicht vom Zustand ab")
    if evidence.get("wood") != resources.get(1) or evidence.get("pick") != resources.get(15):
        fail(errors, "Evidenz-Werkstoffe weichen vom Zustand ab")
    if evidence.get("fed", 0) <= 0:
        fail(errors, "keine Mahlzeit gebucht")


def check_actions(run: dict, errors: list[str]) -> None:
    actions = run.get("actions", [])
    if len(actions) != 18:
        fail(errors, f"{len(actions)} Aktionen statt 18")
        return
    checks = (
        (0, "select person 5", "m34.person.5", 5, "", True),
        (1, "select person 2", "m34.person.2", 2, "", True),
        (2, "work 1 4", "", 2, "assign-work", False),
        (9, "recipe 3 19", "", 2, "assign-recipe", False),
        (10, "recipe 1 15", "", 2, "assign-recipe", False),
        (11, "recipe 3 10", "", 2, "assign-recipe", False),
        (12, "recipe 1 12", "", 2, "assign-recipe", False),
        (17, "select person 1", "m34.person.1", 1, "", True),
    )
    for index, command, widget, object_id, action_key, hit in checks:
        item = actions[index]
        if item.get("command") != command:
            fail(errors, f"Aktion {index}: Command {item.get('command')!r}")
        if item.get("widget") != widget or bool(item.get("hit")) != hit:
            fail(errors, f"Aktion {index}: Widget/Hit falsch")
        if item.get("selected") != {"kind": "person", "id": object_id}:
            fail(errors, f"Aktion {index}: Auswahl {item.get('selected')}")
        if item.get("lastAction") != action_key:
            fail(errors, f"Aktion {index}: letzte Aktion {item.get('lastAction')!r}")
    if actions[0].get("notice") != "P5 gewaehlt":
        fail(errors, "Auswahlmeldung P5 fehlt")
    if actions[17].get("notice") != "P1 gewaehlt":
        fail(errors, "Auswahlmeldung P1 fehlt")
    for index in (0, 1, 17):
        item = actions[index]
        if not item.get("hit") or item.get("hitbox") is None:
            fail(errors, f"Aktion {index}: Klick nicht getroffen")
        screen = item.get("screen", [0, 0])
        virtual = item.get("virtual", [0, 0])
        if abs((screen[0] - 160) / 2 - virtual[0]) > 0.01 \
                or abs((screen[1] - 90) / 2 - virtual[1]) > 0.01:
            fail(errors, f"Aktion {index}: Screen->Virtual falsch")


def check_shot(shot: dict, ui: dict, view: str, selected_id: int, phase: str,
               tick: int, width: int, height: int, errors: list[str]) -> None:
    label = f"S4/{view}/{width}x{height}"
    scale, offset_x, offset_y = layout_for(width, height)
    viewport = f"{480 * scale}x{270 * scale}"
    if (shot.get("width"), shot.get("height")) != (width, height):
        fail(errors, f"{label}: Groesse falsch")
    if shot.get("scale") != scale or shot.get("offset") != [offset_x, offset_y]:
        fail(errors, f"{label}: Skalierung/Letterbox falsch")
    if shot.get("viewport") != viewport or shot.get("view") != view:
        fail(errors, f"{label}: Viewport/Ansicht falsch")
    if shot.get("selection") != {"kind": "person", "id": selected_id}:
        fail(errors, f"{label}: Auswahl falsch")
    if shot.get("tool") != "m34" or shot.get("notice") != view:
        fail(errors, f"{label}: Werkzeug/Meldung falsch")
    png = ROOT / shot.get("file", "")
    try:
        png_width, png_height, rgba = decode_rgba(png)
    except Exception as exc:
        fail(errors, f"{png.name}: {exc}")
        return
    if (png_width, png_height) != (width, height):
        fail(errors, f"{png.name}: PNG ist {png_width}x{png_height}")
    if hashlib.sha256(rgba).hexdigest() != shot.get("pixelSha"):
        fail(errors, f"{png.name}: Pixel-SHA weicht ab")
    if not ui:
        return
    if ui.get("uiVersion") != "M3.4" or ui.get("sequence") != "S4":
        fail(errors, f"{label}: UI-Version/Sequenz falsch")
    if ui.get("selection") != {"kind": "person", "id": selected_id}:
        fail(errors, f"{label}: UI-Auswahl falsch")
    if ui.get("tick") != tick:
        fail(errors, f"{label}: UI-Tick {ui.get('tick')} statt {tick}")
    if ui.get("resolution") != f"{width}x{height}":
        fail(errors, f"{label}: UI-Aufloesung falsch")
    if ui.get("scale") != scale or ui.get("letterbox") != [offset_x, offset_y]:
        fail(errors, f"{label}: UI-Skalierung falsch")
    if ui.get("viewport") != [480 * scale, 270 * scale]:
        fail(errors, f"{label}: UI-Viewport falsch")
    if ui.get("clip") != [0, 0, 480, 270]:
        fail(errors, f"{label}: Clip falsch")
    interaction = ui.get("interaction") or {}
    if interaction.get("widget") != shot.get("click", {}).get("widget") \
            or not interaction.get("hit"):
        fail(errors, f"{label}: Interaktion falsch")
    screen = interaction.get("screen", [0, 0])
    virtual = interaction.get("virtual", [0, 0])
    if abs((screen[0] - offset_x) / scale - virtual[0]) > 0.01 \
            or abs((screen[1] - offset_y) / scale - virtual[1]) > 0.01:
        fail(errors, f"{label}: UI-Screen->Virtual falsch")
    widgets = ui.get("widgets", [])
    wmap = {w.get("id"): w for w in widgets}
    if len(wmap) != len(widgets):
        fail(errors, f"{label}: doppelte Widget-IDs")
    expected_card = f"m34.person.{selected_id}"
    selected = [w for w in widgets if w.get("selected")]
    if [w.get("id") for w in selected] != [expected_card]:
        fail(errors, f"{label}: gewaehlt {[w.get('id') for w in selected]}")
    elif not selected[0].get("focus") or selected[0].get("hitbox") != selected[0].get("rect"):
        fail(errors, f"{label}: Auswahl ohne Fokus/Hitbox")
    for cid in range(1, 6):
        card = wmap.get(f"m34.person.{cid}", {})
        if card.get("object") != {"kind": "person", "id": cid}:
            fail(errors, f"{label}: Person {cid} fehlt")
    if wmap.get("status.phase", {}).get("text") != phase:
        fail(errors, f"{label}: Statusphase falsch")
    if not wmap.get(f"m34.tab.{view}", {}).get("focus"):
        fail(errors, f"{label}: Tab {view} ohne Fokus")
    for tab in ("bedarf", "mahlzeit", "wissen"):
        if tab != view and wmap.get(f"m34.tab.{tab}", {}).get("focus"):
            fail(errors, f"{label}: falscher Tab {tab} fokussiert")
    for tab in ("karte", "hilfe"):
        if not wmap.get(f"m34.tab.{tab}", {}).get("disabled"):
            fail(errors, f"{label}: Tab {tab} nicht gesperrt")
    if not wmap.get("footer.meta", {}).get("text", "").startswith("M3.4 · S4 · TICK"):
        fail(errors, f"{label}: Footer nennt nicht M3.4/S4")
    if wmap.get("footer.hash", {}).get("text") != "START " + START_HASH[:8]:
        fail(errors, f"{label}: Footer-StartHash falsch")
    if "WISSEN" not in wmap.get("knowledge.title", {}).get("text", ""):
        fail(errors, f"{label}: Wissenspanel fehlt")
    if view == "wissen":
        if wmap.get("knowledge.discovery", {}).get("text") != "Verzimmerter Schacht":
            fail(errors, f"{label}: Erkenntnis fehlt")
        if wmap.get("knowledge.recipe", {}).get("text") != "FREI":
            fail(errors, f"{label}: Rezept 14 nicht frei")
    else:
        if wmap.get("knowledge.discovery", {}).get("text") != "noch keine":
            fail(errors, f"{label}: fruehe Erkenntnis unerwartet")
        if wmap.get("knowledge.recipe", {}).get("text") != "gesperrt":
            fail(errors, f"{label}: Rezept 14 frueh frei")
    texts = [w for w in widgets if w.get("text") and w.get("fontSize", 0) > 0]
    for widget in texts:
        if not widget.get("fits"):
            fail(errors, f"{label}: Text {widget.get('id')} passt nicht")
        if not inside(widget.get("rect", [0, 0, 0, 0]),
                      ui.get("clip", [0, 0, 480, 270])):
            fail(errors, f"{label}: {widget.get('id')} ausserhalb des Clips")
    for index, first in enumerate(texts):
        for second in texts[index + 1:]:
            if overlap(text_bounds(first), text_bounds(second)):
                fail(errors, f"{label}: Textueberlappung {first.get('id')} / {second.get('id')}")
    cards = [w for w in widgets if w.get("object")]
    for card in cards:
        if card.get("hitbox") != card.get("rect"):
            fail(errors, f"{label}: {card.get('id')} Hitbox ungleich Rect")
    for index, first in enumerate(cards):
        for second in cards[index + 1:]:
            if overlap(first.get("rect", [0, 0, 0, 0]),
                       second.get("rect", [0, 0, 0, 0])):
                fail(errors, f"{label}: Karten ueberlappen")


def check() -> list[str]:
    errors: list[str] = []
    run = load(RUN, errors)
    state = load(STATE, errors)
    if not run or not state:
        return errors
    check_state(state, run, errors)
    check_actions(run, errors)
    shots = run.get("shots", [])
    if len(shots) != len(VIEWS) * len(RESOLUTIONS):
        fail(errors, f"{len(shots)} Shots statt 9")
        return errors
    for view_index, view in enumerate(VIEWS):
        for res_index, (width, height) in enumerate(RESOLUTIONS):
            shot = shots[view_index * len(RESOLUTIONS) + res_index]
            ui = load(ROOT / shot.get("ui", ""), errors)
            check_shot(shot, ui, view, SELECTED[view_index], PHASES[view_index],
                       TICKS[view_index], width, height, errors)
    return errors


def digest(paths: list[Path]) -> dict[Path, str]:
    return {path: hashlib.sha256(path.read_bytes()).hexdigest()
            for path in paths if path.exists()}


def repeat_paths() -> list[Path]:
    paths = [RUN, STATE, COMMAND_FILE]
    try:
        run = json.loads(RUN.read_text(encoding="utf-8"))
    except (OSError, ValueError):
        return paths
    for shot in run.get("shots", []):
        paths.append(ROOT / shot.get("file", ""))
        paths.append(ROOT / shot.get("ui", ""))
    return paths


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--repeat", action="store_true",
                        help="S4 erneut fahren und Bytes vergleichen")
    args = parser.parse_args()
    errors: list[str] = []
    before = digest(repeat_paths()) if args.repeat else {}
    if args.repeat:
        result = subprocess.run([str(EXE), "--sequence", "S4"], cwd=ROOT,
                                stdout=subprocess.DEVNULL,
                                stderr=subprocess.DEVNULL)
        if result.returncode != 0:
            fail(errors, f"--repeat S4: Host-Rueckgabe {result.returncode}")
        changed = [path.name for path, old in before.items()
                   if hashlib.sha256(path.read_bytes()).hexdigest() != old]
        if changed:
            fail(errors, f"--repeat S4: geaenderte Dateien {', '.join(changed)}")
    errors.extend(check())
    if errors:
        print("BLOCK:")
        for error in errors:
            print(" - " + error)
        return 1
    tail = "inkl. Wiederholung byte-identisch" if args.repeat else ""
    print("PASS M3.4 S4: Beduerfnisse/Mahlzeit/Wissen, Erkenntnis 4, "
          "Rezept 14 frei, 9 PNGs/UI-Dumps in drei Aufloesungen, "
          f"Klickpfad {tail}".rstrip())
    return 0


if __name__ == "__main__":
    sys.exit(main())