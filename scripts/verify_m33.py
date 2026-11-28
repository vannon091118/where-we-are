#!/usr/bin/env python3
"""Verifier für die M3.3-Sequenz S3 (Arbeit/Bauen).

Prüft die echten Kern-Commands hinter den UI-Klicks, den Zustand, die neun
Belegbilder in drei Auflösungen samt UI-Dumps, die Trefferflächen und die
Byte-Wiederholung.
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
COMMAND_FILE = ROOT / "host" / "s3_commands.txt"
RUN = OUT / "raylib-m3.3-s3-run.json"
STATE = OUT / "raylib-m3.3-s3-state.json"
SEED = 20261128
START_HASH = "6df07a3a9a66e6b456403d91434aaeb450d80f49d2ea78a0689243767e404424"
END_HASH = "c0f3e224eeed5a6bf5e4cb37e4effcb1b24fcc2ba84a2d38809806e71fe08dae"

SHOTS = (
    ("arbeit", "person", 1, "work", "toolbar.1",
     "ARBEIT: Site anklicken · Person 1"),
    ("bau", "build", 1, "build", "toolbar.2",
     "BAUEN: Bauplatz 7,0 anklicken"),
    ("raum", "room", 2, "none", "world.build.1",
     "Weg #2 gebaut · 1 Ast"),
)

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
        return [line for line in COMMAND_FILE.read_text(
            encoding="utf-8").splitlines() if line and not line.startswith("#")]
    except OSError as exc:
        fail(errors, f"{COMMAND_FILE.name}: {exc}")
        return []


def check_state(state: dict, run: dict, errors: list[str]) -> None:
    if run.get("sequence") != "S3":
        fail(errors, "Run-Sequenz ist nicht S3")
    if run.get("seed") != SEED:
        fail(errors, "Seed weicht ab")
    expected_commands = commands(errors)
    if run.get("commands") != expected_commands:
        fail(errors, "Run-Commands weichen von s3_commands.txt ab")
    if state.get("commands") != expected_commands:
        fail(errors, "State-Commands weichen ab")
    if run.get("tick") != 0 or state.get("tick") != 0:
        fail(errors, "Tick ist nicht 0")
    if run.get("day") != 0 or state.get("day") != 0:
        fail(errors, "Tag ist nicht 0")
    if run.get("startHash") != START_HASH:
        fail(errors, "StartHash weicht ab")
    if run.get("hash") != END_HASH or state.get("hash") != END_HASH:
        fail(errors, "Kernhash weicht ab")
    if state.get("selection") != {"kind": "room", "id": 2}:
        fail(errors, "Endauswahl ist nicht Raum 2")
    if state.get("selected") != 1:
        fail(errors, "Kernauswahl ist nicht Person 1")

    citizens = {c.get("id"): c for c in state.get("citizens", [])}
    rooms = state.get("rooms", [])
    resources = {r.get("id"): r.get("amount") for r in state.get("resources", [])}
    if len(citizens) != 5:
        fail(errors, "5 Bürger erwartet")
    if len(rooms) != 2:
        fail(errors, f"2 Räume erwartet, gefunden {len(rooms)}")
    else:
        first, second = rooms
        if (first.get("id"), first.get("type"), first.get("col"),
                first.get("row")) != (1, 4, 8, 0):
            fail(errors, f"Raum 1 weicht ab: {first}")
        if (second.get("id"), second.get("type"), second.get("col"),
                second.get("row"), second.get("width"), second.get("height"),
                second.get("costBranch"), second.get("costStone")) != (
                    2, 4, 7, 0, 1, 1, 1, 0):
            fail(errors, f"Raum 2 weicht ab: {second}")
    if citizens.get(1, {}).get("workplace") != 4:
        fail(errors, "Person 1 arbeitet nicht an Site 4")
    if citizens.get(1, {}).get("workCycles") != 0:
        fail(errors, "Person 1 hat ohne Tick Zyklen")
    if resources.get(0) != 58 or resources.get(2) != 80:
        fail(errors, f"Lager nach zwei Wegen falsch: Ast {resources.get(0)}, Stein {resources.get(2)}")
    if state.get("provisions", {}).get("citizens") != 5:
        fail(errors, "Versorgung führt nicht 5 Bürger")
    if state.get("status", {}).get("gameOver") != 0:
        fail(errors, "Spiel ist vorzeitig beendet")

    evidence = run.get("evidence", {})
    expected = {
        "workBefore": 2, "workAfter": 4, "cyclesBefore": 0,
        "cyclesAfter": 0, "buildRoomsBefore": 1, "buildRoomsAfter": 2,
        "branchBefore": 59, "branchAfter": 58, "stoneBefore": 80,
        "stoneAfter": 80, "buildRoom": 2, "buildType": 4,
        "buildCol": 7, "buildRow": 0,
    }
    if evidence != expected:
        fail(errors, f"Evidenz {evidence} statt {expected}")


def check_actions(run: dict, errors: list[str]) -> None:
    actions = run.get("actions", [])
    if len(actions) != 6:
        fail(errors, f"{len(actions)} Aktionen statt 6")
        return
    checks = (
        (0, "select person 1", "world.person.1", "person", 1, "none", ""),
        (1, "tool work", "toolbar.1", "person", 1, "work", ""),
        (2, "assign 4", "world.site.4", "person", 1, "none", "assign-work"),
        (3, "select build", "world.build.1", "build", 1, "none", ""),
        (4, "tool build", "toolbar.2", "build", 1, "build", ""),
        (5, "build", "world.build.1", "room", 2, "none", "build-room"),
    )
    for index, command, widget, kind, object_id, tool, action in checks:
        item = actions[index]
        if item.get("command") != command:
            fail(errors, f"Aktion {index}: Command {item.get('command')!r}")
        if item.get("widget") != widget:
            fail(errors, f"Aktion {index}: Widget {item.get('widget')!r}")
        if item.get("selected") != {"kind": kind, "id": object_id}:
            fail(errors, f"Aktion {index}: Auswahl {item.get('selected')}")
        if item.get("tool") != tool:
            fail(errors, f"Aktion {index}: Werkzeug {item.get('tool')!r}")
        if item.get("lastAction") != action:
            fail(errors, f"Aktion {index}: letzte Aktion {item.get('lastAction')!r}")
        if not item.get("hit") or item.get("hitbox") is None:
            fail(errors, f"Aktion {index}: Klick nicht getroffen")
        screen = item.get("screen", [0, 0])
        virtual = item.get("virtual", [0, 0])
        if abs((screen[0] - 160) / 2 - virtual[0]) > 0.01 \
                or abs((screen[1] - 90) / 2 - virtual[1]) > 0.01:
            fail(errors, f"Aktion {index}: Screen→Virtual falsch")
    if actions[2].get("notice") != "Person 1 -> Site #4":
        fail(errors, f"Arbeitsmeldung {actions[2].get('notice')!r}")
    if actions[5].get("notice") != "Weg #2 gebaut · 1 Ast":
        fail(errors, f"Baumeldung {actions[5].get('notice')!r}")


def check_shot(shot: dict, ui: dict, view: str, kind: str, object_id: int,
               tool: str, click_widget: str, notice: str, width: int,
               height: int, errors: list[str]) -> None:
    label = f"S3/{view}/{width}x{height}"
    scale, offset_x, offset_y = layout_for(width, height)
    viewport = f"{480 * scale}x{270 * scale}"
    if (shot.get("width"), shot.get("height")) != (width, height):
        fail(errors, f"{label}: Größe falsch")
    if shot.get("scale") != scale or shot.get("offset") != [offset_x, offset_y]:
        fail(errors, f"{label}: Skalierung/Letterbox falsch")
    if shot.get("viewport") != viewport:
        fail(errors, f"{label}: Viewport {shot.get('viewport')!r}")
    if shot.get("view") != view:
        fail(errors, f"{label}: Ansicht {shot.get('view')}")
    if shot.get("selection") != {"kind": kind, "id": object_id}:
        fail(errors, f"{label}: Auswahl {shot.get('selection')}")
    if shot.get("tool") != tool or shot.get("notice") != notice:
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
    if ui.get("uiVersion") != "M3.3" or ui.get("sequence") != "S3":
        fail(errors, f"{label}: UI-Version/Sequenz falsch")
    if ui.get("selection") != {"kind": kind, "id": object_id}:
        fail(errors, f"{label}: UI-Auswahl falsch")
    if ui.get("tool") != tool or ui.get("notice") != notice:
        fail(errors, f"{label}: UI-Werkzeug/Meldung falsch")
    if ui.get("tick") != 0:
        fail(errors, f"{label}: UI-Tick falsch")
    if ui.get("resolution") != f"{width}x{height}":
        fail(errors, f"{label}: UI-Auflösung {ui.get('resolution')!r}")
    if ui.get("scale") != scale or ui.get("letterbox") != [offset_x, offset_y]:
        fail(errors, f"{label}: UI-Skalierung falsch")
    if ui.get("viewport") != [480 * scale, 270 * scale]:
        fail(errors, f"{label}: UI-Viewport {ui.get('viewport')!r}")
    if ui.get("clip") != [0, 0, 480, 270]:
        fail(errors, f"{label}: Clip falsch")
    interaction = ui.get("interaction") or {}
    if interaction.get("widget") != click_widget or not interaction.get("hit"):
        fail(errors, f"{label}: Interaktion {interaction.get('widget')!r}")
    screen = interaction.get("screen", [0, 0])
    virtual = interaction.get("virtual", [0, 0])
    if abs((screen[0] - offset_x) / scale - virtual[0]) > 0.01 \
            or abs((screen[1] - offset_y) / scale - virtual[1]) > 0.01:
        fail(errors, f"{label}: UI-Screen→Virtual falsch")
    widgets = ui.get("widgets", [])
    wmap = {w.get("id"): w for w in widgets}
    if len(wmap) != len(widgets):
        fail(errors, f"{label}: doppelte Widget-IDs")
    selected = [w for w in widgets if w.get("selected")]
    expected_widget = f"world.{kind}.{object_id}"
    if [w.get("id") for w in selected] != [expected_widget]:
        fail(errors, f"{label}: gewählt {[w.get('id') for w in selected]}")
        return
    selected_widget = selected[0]
    if selected_widget.get("hitbox") != selected_widget.get("rect"):
        fail(errors, f"{label}: Auswahl-Hitbox ungleich Rect")
    if not selected_widget.get("focus"):
        fail(errors, f"{label}: Auswahl ohne Fokus")
    if view == "arbeit" and not wmap.get("toolbar.1", {}).get("focus"):
        fail(errors, f"{label}: Arbeitswerkzeug ohne Fokus")
    if view == "bau" and not wmap.get("toolbar.2", {}).get("focus"):
        fail(errors, f"{label}: Bauwerkzeug ohne Fokus")
    if view == "raum" and any(wmap.get(f"toolbar.{i}", {}).get("focus")
                              for i in range(5)):
        fail(errors, f"{label}: Werkzeug nach Bau noch fokussiert")
    disabled = [w for w in widgets if w.get("disabled")]
    expected_disabled = 3 if view == "arbeit" else 4 if view == "bau" else 5
    if len(disabled) != expected_disabled or any(not w.get("reason") for w in disabled):
        fail(errors, f"{label}: Disabled/Grund unvollständig")
    build_disabled = wmap.get("toolbar.2", {}).get("disabled")
    if (view == "raum") != bool(build_disabled):
        fail(errors, f"{label}: Bauwerkzeug disabled={build_disabled}")
    work_disabled = wmap.get("toolbar.1", {}).get("disabled")
    if (view == "arbeit") == bool(work_disabled):
        fail(errors, f"{label}: Arbeitswerkzeug disabled={work_disabled}")
    expected_phase = "ARBEIT" if view == "arbeit" else "BAUEN" if view == "bau" else "BEREIT"
    if wmap.get("status.phase", {}).get("text") != expected_phase:
        fail(errors, f"{label}: Statusphase {wmap.get('status.phase', {}).get('text')!r}")
    if wmap.get("toolbar.reason", {}).get("text") != notice:
        fail(errors, f"{label}: Toolbar-Grund {wmap.get('toolbar.reason', {}).get('text')!r}")
    if "M3.3" not in wmap.get("footer.meta", {}).get("text", ""):
        fail(errors, f"{label}: Footer nennt nicht M3.3")
    if wmap.get("footer.hash", {}).get("text") != "START " + START_HASH[:8]:
        fail(errors, f"{label}: Footer-StartHash {wmap.get('footer.hash', {}).get('text')!r}")
    if view in ("arbeit", "bau"):
        if "world.build.1" not in wmap:
            fail(errors, f"{label}: Bauplatz fehlt")
    else:
        if "world.build.1" in wmap:
            fail(errors, f"{label}: Bauplatz nach dem Bau noch sichtbar")
        if "world.room.2" not in wmap:
            fail(errors, f"{label}: Raum 2 fehlt")
        if wmap.get("inspector.position", {}).get("text") != "Lage: Feld 7,0 · 1×1":
            fail(errors, f"{label}: Rauminspektor Lage falsch")
    if view == "bau":
        if wmap.get("inspector.name", {}).get("text") != "BAUPLATZ":
            fail(errors, f"{label}: Bauplatzinspektor Name falsch")
        if wmap.get("inspector.cost", {}).get("text") != "Kosten: 1 Ast · 0 Stein":
            fail(errors, f"{label}: Bauplatzinspektor Kosten falsch")
    if view == "arbeit":
        if wmap.get("inspector.name", {}).get("text") != "PERSON 1":
            fail(errors, f"{label}: Personeninspektor falsch")
        if wmap.get("inspector.site", {}).get("text") != "Site: #2 Baum":
            fail(errors, f"{label}: Arbeitsplatz vor der Zuweisung falsch")
    if view == "raum":
        action = ui.get("lastAction") or {}
        if action.get("key") != "build-room" or action.get("room") != 2:
            fail(errors, f"{label}: letzte Aktion fehlt")
    elif ui.get("lastAction") is not None:
        fail(errors, f"{label}: unerwartete letzte Aktion")

    # Text- und Trefferflächenprüfung wie in M3.2, aber mit der M3.3-Karte.
    texts = [w for w in widgets if w.get("text") and w.get("fontSize", 0) > 0]
    for widget in texts:
        if not widget.get("fits"):
            fail(errors, f"{label}: Text {widget.get('id')} passt nicht")
        if not inside(widget.get("rect", [0, 0, 0, 0]),
                      ui.get("clip", [0, 0, 480, 270])):
            fail(errors, f"{label}: {widget.get('id')} außerhalb des Clips")
    for index, first in enumerate(texts):
        for second in texts[index + 1:]:
            if overlap(text_bounds(first), text_bounds(second)):
                fail(errors, f"{label}: Textüberlappung {first.get('id')} / {second.get('id')}")
    cards = [w for w in widgets if w.get("object")]
    for card in cards:
        if card.get("hitbox") != card.get("rect"):
            fail(errors, f"{label}: {card.get('id')} Hitbox ungleich Rect")
    for index, first in enumerate(cards):
        for second in cards[index + 1:]:
            if overlap(first.get("rect", [0, 0, 0, 0]),
                       second.get("rect", [0, 0, 0, 0])):
                fail(errors, f"{label}: Karten überlappen {first.get('id')} / {second.get('id')}")


def check() -> list[str]:
    errors: list[str] = []
    run = load(RUN, errors)
    state = load(STATE, errors)
    if not run or not state:
        return errors
    check_state(state, run, errors)
    check_actions(run, errors)
    shots = run.get("shots", [])
    if len(shots) != len(SHOTS) * len(RESOLUTIONS):
        fail(errors, f"{len(shots)} Shots statt {len(SHOTS) * len(RESOLUTIONS)}")
        return errors
    for view_index, (view, kind, object_id, tool, widget, notice) in enumerate(SHOTS):
        for res_index, (width, height) in enumerate(RESOLUTIONS):
            shot = shots[view_index * len(RESOLUTIONS) + res_index]
            ui = load(ROOT / shot.get("ui", ""), errors)
            check_shot(shot, ui, view, kind, object_id, tool, widget, notice,
                       width, height, errors)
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
                        help="S3 erneut fahren und Bytes vergleichen")
    args = parser.parse_args()
    errors: list[str] = []
    before = digest(repeat_paths()) if args.repeat else {}
    if args.repeat:
        result = subprocess.run([str(EXE), "--sequence", "S3"], cwd=ROOT,
                                stdout=subprocess.DEVNULL,
                                stderr=subprocess.DEVNULL)
        if result.returncode != 0:
            fail(errors, f"--repeat S3: Host-Rückgabe {result.returncode}")
        changed = [path.name for path, old in before.items()
                   if hashlib.sha256(path.read_bytes()).hexdigest() != old]
        if changed:
            fail(errors, f"--repeat S3: geänderte Dateien {', '.join(changed)}")
    errors.extend(check())
    if errors:
        print("BLOCK:")
        for error in errors:
            print(" - " + error)
        return 1
    tail = "inkl. Wiederholung byte-identisch" if args.repeat else ""
    print("PASS M3.3 S3: Arbeit 2->4, Weg 7,0, zwei Räume, Ast 59->58, "
          f"9 PNGs/UI-Dumps in {len(RESOLUTIONS)} Auflösungen, "
          f"Klickpfad {tail}".rstrip())
    return 0


if __name__ == "__main__":
    sys.exit(main())