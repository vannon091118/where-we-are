"""Snapshot: der Zustand, den die Seite liest.

Der Kern wird über die Kommandozeile befragt; hier wird nur übersetzt und
benannt. Keine Zahl entsteht in dieser Datei — sie kommt aus `simcore_cli`.
"""
from __future__ import annotations

import json
import os
import subprocess
from pathlib import Path

from seed import seed_script
from server_config import (
    BUSH_ID, KERNEL, NEEDS, RESOURCE_DISPLAY, RESOURCE_NAMES, ROOM_NAMES,
    SITE_NAMES, STORE_ID,
)

ROOT = Path(__file__).resolve().parent.parent
CLI = ROOT / "cpp-core" / "build" / ("simcore_cli.exe" if os.name == "nt" else "simcore_cli")
DEFAULT_SEED = 20261128


def ensure_binary() -> str | None:
    if CLI.exists():
        return None
    result = subprocess.run(
        ["make", "-C", str(ROOT / "cpp-core"), "build/simcore_cli"],
        capture_output=True, text=True,
    )
    if result.returncode != 0:
        return (result.stderr or result.stdout).strip()[-600:]
    return None


def run_script(lines: list[str]) -> tuple[list[dict], str | None]:
    problem = ensure_binary()
    if problem:
        return [], f"CLI nicht baubar: {problem}"
    result = subprocess.run(
        [str(CLI)], input="\n".join(lines) + "\n", capture_output=True, text=True, timeout=30,
    )
    if result.returncode != 0:
        return [], (result.stderr or result.stdout).strip()[-600:] or "CLI Exit ungleich null"
    answers = []
    for line in result.stdout.splitlines():
        line = line.strip()
        if not line:
            continue
        try:
            answers.append(json.loads(line))
        except json.JSONDecodeError:
            return [], f"CLI-Antwort nicht lesbar: {line[:120]}"
    return answers, None


def replay(seed: int, commands: list[str]) -> dict:
    prefix = seed_script(seed)
    answers, problem = run_script(prefix + commands + ["hash", "state"])
    if problem:
        return {"error": problem}

    hash_value = ""
    raw_state: dict = {}
    for answer in answers:
        if "hash" in answer:
            hash_value = answer["hash"]
        if "tick" in answer:
            raw_state = answer

    statuses = [answer.get("status") for answer in answers]
    arrived_counts = [answer.get("arrived") for answer in answers]
    command_statuses = statuses[len(prefix):len(prefix) + len(commands)]

    sites = []
    for site in raw_state.get("sites", []):
        lots = site.get("lots") or []
        sites.append({
            "id": site["id"],
            "type": SITE_NAMES.get(site["type"], str(site["type"])),
            "x": site["x"],
            "y": site["y"],
            "lots": {name: int(lots[index]) if index < len(lots) else 0
                     for index, name in enumerate(RESOURCE_NAMES)},
        })

    rooms = []
    for room in raw_state.get("rooms", []):
        rooms.append({
            "id": room["id"],
            "type": ROOM_NAMES.get(room["type"], str(room["type"])),
            "col": room["col"],
            "row": room["row"],
            "w": room["w"],
            "h": room["h"],
        })

    day = int(raw_state.get("day", 0))
    region = raw_state.get("region") or {}
    hunger = int(raw_state.get("hunger", 0))
    store = next((site for site in sites if site["id"] == STORE_ID), {"lots": {}})
    bush = next((site for site in sites if site["id"] == BUSH_ID), {"lots": {}})
    provisions = raw_state.get("provisions") or {
        "level": 0, "missing": 0, "hungry": 0, "critical": 0,
        "citizens": len(raw_state.get("citizens", [])), "deaths": 0, "arrivals": 0,
    }
    migration = raw_state.get("migration") or {"possible": 0, "ration": 0}
    pressure = raw_state.get("pressure") or {
        "expansion": 0, "stagnation": 0, "claims": 0, "open": 0,
        "threat": 0, "defense": 1, "idle": 0, "supply": 0,
    }
    conquest = raw_state.get("status") or {"state": 0, "faction": 0, "gameOver": 0}
    territory = []
    for entry in raw_state.get("territory") or []:
        resource = int(entry.get("resource", -1))
        key = RESOURCE_NAMES[resource] if 0 <= resource < len(RESOURCE_NAMES) else ""
        territory.append({
            "region": int(entry.get("region", 0)),
            "resource": key,
            "name": RESOURCE_DISPLAY.get(key, key),
            "amount": int(entry.get("amount", 0)),
        })
    # Sandbox: kein Sieg, keine Niederlage. Vorrat, Hunger und einzelne Tote
    # bleiben Zustände. Eroberung ist Besatzung, kein Spielende. Das einzige
    # Ende ist eine Siedlung ohne Bewohner; der Kern meldet es als gameOver.
    game_over = bool(int(conquest.get("gameOver", 0)))
    status = "conquered" if int(conquest.get("state", 0)) == 1 else "playing"

    return {
        "seed": seed,
        "tick": int(raw_state.get("tick", 0)),
        "day": day + 1,
        "hunger": hunger,
        # Regionsgrenzen aus dem Kern (SIMCORE_REGION_FIELD_COLS/ROWS): die
        # Prüfungen bauen am Rand, ohne die Zahl ein zweites Mal zu führen.
        "region": region,
        # Vorratslage und Zuwanderung kommen aus dem Kern, nicht aus der Seite.
        "provisions": provisions,
        "migration": migration,
        "pressure": pressure,
        "conquest": {"by": int(conquest.get("faction", 0))},
        # Wissen: Pools und zuletzt erkanntes Verfahren, direkt aus dem Kern.
        "knowledge": raw_state.get("knowledge") or {
            "known": 0, "events": 0, "last": 0, "pools": [0] * 10, "skill": [0] * 10,
        },
        # Rezepte als Lesart des Kerns: frei oder gesperrt, mit Können und Fähigkeit.
        "recipes": raw_state.get("recipes", []),
        # Auswahl für die Anzeige: Kennung aus dem Kern, 0 heißt keine.
        "selected": int(raw_state.get("selected", 0)),
        "status": status,
        "gameOver": game_over,
        "hash": hash_value,
        "store": store["lots"],
        "bush": bush["lots"],
        "sites": sites,
        "rooms": rooms,
        # Feldkarte aus dem Kern (D-72): Maße, Version, Anker, Digest und Zellen.
        # Die Seite liest sie; sie erzeugt kein zweites Gelände.
        "terrain": raw_state.get("terrain"),
        "citizens": raw_state.get("citizens", []),
        # Geschosse: der Kern rechnet in Festkomma-Kacheln, das Bild in Kacheln.
        "shots": [
            {
                "id": shot["id"],
                "target": shot["target"],
                "x": shot["x"] / 1000000,
                "y": shot["y"] / 1000000,
                "height": shot["height"] / 1000000,
                "ticks": shot["ticks"],
                "flight": shot["flight"],
            }
            for shot in raw_state.get("shots", [])
        ],
        "shot": raw_state.get("shot", {}),
        "world": raw_state.get("world", {}),
        "threat": raw_state.get("threat", {}),
        "territory": territory,
        "needs": {
            "eatAtHunger": int(NEEDS["eatAtHunger"]),
            "restAtRest": int(NEEDS["restAtRest"]),
            "ration": int(NEEDS["rationMilliPerPerson"]),
        },
        "events": [
            describe(command, statuses[len(prefix) + index], arrived_counts[len(prefix) + index])
            for index, command in enumerate(commands)
        ],
    }


def describe(command: str, status: int | None, arrived: int | None = None) -> dict:
    """Meldung als Daten, nicht als Techniktext. Das Wort führt die Seite."""
    parts = command.split()
    kind = parts[0] if parts else "?"
    amount = 0
    if kind == "transfer" and len(parts) == 5:
        amount = int(parts[4])
    answer = {
        "kind": kind,
        "amount": amount,
        "ok": status == 0,
        "status": status,
    }
    if kind == "work" and len(parts) == 3:
        answer["person"] = int(parts[1])
        answer["site"] = int(parts[2])
    if kind == "fire" and len(parts) >= 3:
        answer["from"] = int(parts[1])
        answer["target"] = int(parts[2])
    if kind == "craft" and len(parts) == 3:
        answer["person"] = int(parts[1])
        answer["recipe"] = int(parts[2])
    if kind == "migrate" and arrived is not None:
        answer["arrived"] = int(arrived)
    return answer


def lots_of(state: dict, site_id: int) -> dict[str, int]:
    for site in state.get("sites", []):
        if site.get("id") == site_id:
            return site.get("lots", {})
    return {}


def food(state: dict, site_id: int) -> int:
    return lots_of(state, site_id).get(KERNEL["foodResource"], 0)


