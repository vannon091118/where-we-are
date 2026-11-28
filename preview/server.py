#!/usr/bin/env python3
"""Spielserver: führt den echten SimCore-Kern aus und liefert den Spielzustand.

Der Server rechnet nicht. Er baut die Kommandozeilen aus `content/` und schickt
sie an `cpp-core/build/simcore_cli`. Jede Zahl auf der Seite ist ein Ergebnis
des C-Kerns. Ein Tag endet, wenn der Kern seine Tagesregel ausführt.
"""
from __future__ import annotations

import json
import re
import subprocess
import sys
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

from atlas import load_atlas
from recipes import build_recipes
from seed import seed_script
from server_config import (
    SITES, RESOURCES, SITE_RULES, ROOM_DEFS, ROOM_NAMES, KERNEL, START, RESOURCE_IDS, RESOURCE_NAMES, RESOURCE_DISPLAY, SITE_IDS, SITE_NAMES, TICKS_PER_DAY, NEEDS, FOOD_PER_DAY, FOOD_RESOURCE, PEOPLE, WORK_TYPES, WORK_SITES, SITE_TYPE_IDS, RECIPES, RECIPE_BY_CONTENT, DISCOVERIES, DOMAIN_DISPLAY, FIRE_ID, STORE_ID, BUSH_ID, load_json, work_site,
)
from checks import edge_cases

ROOT = Path(__file__).resolve().parent.parent
CLI = ROOT / "cpp-core" / "build" / "simcore_cli"
PORT = 3000
DEFAULT_SEED = 20261128
COMMAND_RE = re.compile(
    r"^(tick|transfer|consume|add|create|yield|claim|build|work|select|craft|recipe|fire|migrate)\s+[-0-9\s]+$"
)


def load_assets() -> dict:
    """Zeichnungen und Palette sind die einzige Bildquelle. Die Seite rät keine Farben."""
    drawings = []
    for path in sorted((ROOT / "assets" / "drawings").rglob("*.json")):
        drawings.append(json.loads(path.read_text(encoding="utf-8")))
    return {"palette": load_json("assets/palettes/base-palette.json"), "drawings": drawings}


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


def core_rooms() -> list[dict]:
    """Maße und Preise der Räume kommen aus dem Kern, nicht aus content/.
    content/rooms.json liefert nur Kennung und Anzeigename."""
    # Der Kern braucht eine Welt, bevor er antwortet; die Maße hängen nicht am Seed.
    answers, problem = run_script(seed_script(DEFAULT_SEED) + ["rooms"])
    if problem or not answers or "rooms" not in answers[-1]:
        # Lieber keine Bauliste als erfundene Preise.
        print(f"Raeume aus dem Kern fehlen: {problem or 'keine Antwort'}", file=sys.stderr)
        return []
    names = {rule["numericId"]: rule for rule in ROOM_DEFS}
    rooms = []
    for entry in answers[-1]["rooms"]:
        rule = names.get(entry["type"], {})
        rooms.append({
            "id": rule.get("id", f"raum-{entry['type']}"),
            "numericId": entry["type"],
            "display": rule.get("display", f"Raum {entry['type']}"),
            "span": [entry["width"], entry["height"]],
            "placementCost": {"branch": entry["branch"], "stone": entry["stone"]},
        })
    return rooms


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
    conquest = raw_state.get("status") or {"state": 0, "faction": 0}
    # Sandbox: kein Sieg, keine Niederlage. Vorrat, Hunger und Tod bleiben
    # Zustände. Einziges Ende ist die Eroberung — und die entscheidet der Kern
    # über den Besitz der Heimat.
    status = "conquered" if int(conquest.get("state", 0)) == 1 else "playing"

    return {
        "seed": seed,
        "tick": int(raw_state.get("tick", 0)),
        "day": day + 1,
        "hunger": hunger,
        # Vorratslage und Zuwanderung kommen aus dem Kern, nicht aus der Seite.
        "provisions": provisions,
        "migration": migration,
        "pressure": pressure,
        "conquest": {"by": int(conquest.get("faction", 0))},
        # Wissen: Pools und zuletzt erkanntes Verfahren, direkt aus dem Kern.
        "knowledge": raw_state.get("knowledge") or {
            "known": 0, "events": 0, "last": 0, "pools": [0] * 10,
        },
        # Auswahl für die Anzeige: Kennung aus dem Kern, 0 heißt keine.
        "selected": int(raw_state.get("selected", 0)),
        "status": status,
        "hash": hash_value,
        "store": store["lots"],
        "bush": bush["lots"],
        "sites": sites,
        "rooms": rooms,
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


class Handler(BaseHTTPRequestHandler):
    server_version = "SimCorePreview/1"

    def log_message(self, fmt: str, *args) -> None:
        sys.stderr.write("%s - %s\n" % (self.address_string(), fmt % args))

    def send_payload(self, status: int, body: bytes, content_type: str) -> None:
        self.send_response(status)
        self.send_header("Content-Type", content_type)
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        self.wfile.write(body)

    def send_json(self, status: int, payload: dict) -> None:
        self.send_payload(status, json.dumps(payload).encode("utf-8"), "application/json; charset=utf-8")

    def do_GET(self) -> None:
        if self.path in ("/", "/index.html"):
            self.send_payload(200, (ROOT / "preview" / "index.html").read_bytes(), "text/html; charset=utf-8")
            return
        if self.path == "/api/assets":
            self.send_json(200, load_assets())
            return
        if self.path == "/api/atlas":
            self.send_json(200, load_atlas())
            return
        if self.path.startswith("/lib/") and self.path.endswith(".js"):
            name = self.path[len("/lib/"):]
            if "/" in name or ".." in name:
                self.send_payload(404, b"nicht gefunden", "text/plain; charset=utf-8")
                return
            self.send_payload(200, (ROOT / "preview" / "lib" / name).read_bytes(), "text/javascript; charset=utf-8")
            return
        if self.path == "/game.js":
            self.send_payload(200, (ROOT / "preview" / "game.js").read_bytes(), "text/javascript; charset=utf-8")
            return
        if self.path == "/api/meta":
            self.send_json(200, {
                "people": PEOPLE,
                "ticksPerDay": TICKS_PER_DAY,
                "foodPerDayMilli": FOOD_PER_DAY,
                "foodResource": KERNEL["foodResource"],
                "storeId": STORE_ID,
                "bushId": BUSH_ID,
                "foodId": FOOD_RESOURCE,
                "display": RESOURCE_DISPLAY,
                "needs": NEEDS,
                "rooms": core_rooms(),
                "branchId": RESOURCE_IDS["branch"],
                "stoneId": RESOURCE_IDS["stone"],
                "workSites": WORK_SITES,
                "recipes": RECIPES,
                "discoveries": DISCOVERIES,
                "domains": DOMAIN_DISPLAY,
            })
            return
        self.send_json(404, {"error": "Hier ist nichts."})

    def do_POST(self) -> None:
        length = int(self.headers.get("Content-Length") or 0)
        try:
            payload = json.loads(self.rfile.read(length) or b"{}")
        except json.JSONDecodeError:
            self.send_json(400, {"error": "Die Anfrage war unlesbar."})
            return
        seed = payload.get("seed", DEFAULT_SEED)
        if not isinstance(seed, int) or seed < 0:
            self.send_json(400, {"error": "Der Startwert passt nicht."})
            return

        if self.path == "/api/edge":
            self.send_json(200, {"checks": edge_cases(
                seed, replay=replay, food=food, run_script=run_script,
                seed_script=seed_script, ticks_per_day=TICKS_PER_DAY,
                food_per_day=FOOD_PER_DAY,
                bush_id=BUSH_ID, store_id=STORE_ID, food_resource=FOOD_RESOURCE,
                branch_resource=RESOURCE_IDS["branch"], stone_resource=RESOURCE_IDS["stone"],
                tree_id=next((item["id"] for item in SITES if item["type"] == "tree"), 0),
                discoveries=DISCOVERIES,
                fire_id=FIRE_ID,
                recipe_id=RECIPE_BY_CONTENT["chop_log"]["id"],
                axe_resource=RESOURCE_IDS["stone_axe"],
                store_type=SITE_IDS["store_tent"],
                tree_type=SITE_IDS["tree"],
            )})
            return
        if self.path == "/api/plan":
            commands = payload.get("commands", [])
            if not isinstance(commands, list) or not all(
                isinstance(item, str) and COMMAND_RE.match(item) for item in commands
            ):
                self.send_json(400, {"error": "Diese Handlung kennt das Spiel nicht."})
                return
            kind = payload.get("type")
            if not isinstance(kind, int) or isinstance(kind, bool):
                self.send_json(400, {"error": "Der Raumtyp fehlt."})
                return
            answers, problem = run_script(seed_script(seed) + commands + [f"plans {kind}"])
            if problem:
                self.send_json(502, {"error": problem})
                return
            plan = answers[-1].get("plans") if answers else None
            if not plan:
                self.send_json(400, {"error": "Der Kern liefert keinen Bauplan."})
                return
            self.send_json(200, {"plans": plan})
            return
        if self.path == "/api/game":
            commands = payload.get("commands", [])
            if not isinstance(commands, list) or not all(
                isinstance(item, str) and COMMAND_RE.match(item) for item in commands
            ):
                self.send_json(400, {"error": "Diese Handlung kennt das Spiel nicht."})
                return
            if len(commands) > 300:
                self.send_json(400, {"error": "Zu viele Schritte auf einmal."})
                return
            if any(item.startswith("tick") and int(item.split()[1]) > 2000 for item in commands):
                self.send_json(400, {"error": "Der Sprung ist zu groß."})
                return
            self.send_json(200, replay(seed, commands))
            return
        self.send_json(404, {"error": "Hier ist nichts."})


def main() -> int:
    problem = ensure_binary()
    if problem:
        sys.stderr.write(f"Warnung: {problem}\n")
    server = ThreadingHTTPServer(("0.0.0.0", PORT), Handler)
    sys.stderr.write(f"Spielserver auf http://0.0.0.0:{PORT}\n")
    server.serve_forever()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
