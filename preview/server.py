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
from checks import edge_cases

ROOT = Path(__file__).resolve().parent.parent
CLI = ROOT / "cpp-core" / "build" / "simcore_cli"
PORT = 3000
DEFAULT_SEED = 20261128
COMMAND_RE = re.compile(
    r"^(tick|transfer|consume|add|create|yield|claim|build|work|select|craft|recipe)\s+[-0-9\s]+$"
)


def load_json(rel: str) -> dict:
    return json.loads((ROOT / rel).read_text(encoding="utf-8"))


SITES = load_json("content/site-instances.json")["instances"]
RESOURCES = load_json("content/resources.json")["items"]
SITE_RULES = load_json("content/sites.json")["siteRules"]
ROOM_RULES = load_json("content/rooms.json")["roomRules"]
ROOM_NAMES = {rule["numericId"]: rule["id"] for rule in ROOM_RULES}
KERNEL = load_json("content/kernel.json")
START = load_json("content/start-state.json")

RESOURCE_IDS = {item["id"]: item["numericId"] for item in RESOURCES}
RESOURCE_NAMES = [item["id"] for item in RESOURCES]
RESOURCE_DISPLAY = {item["id"]: item["display"] for item in RESOURCES}
SITE_IDS = {item["id"]: item["numericId"] for item in SITE_RULES}
SITE_NAMES = {rule["numericId"]: rule["id"] for rule in SITE_RULES}
TICKS_PER_DAY = int(KERNEL["ticksPerDay"])
NEEDS = KERNEL["citizenNeeds"]
FOOD_PER_DAY = int(KERNEL["settlementFoodPerDayMilli"])
FOOD_RESOURCE = RESOURCE_IDS[KERNEL["foodResource"]]
PEOPLE = int(START["adults"]) + int(START["children"])
DAYS = 10
# Sammelstätten, an denen Arbeit am Ort möglich ist; die Namen sind Anzeige.
WORK_TYPES = {"tree": "Wald", "bush": "Staude", "stone_scatter": "Stein",
              "ore_node": "Erz", "coal_node": "Kohle"}
def work_site(item: dict) -> dict:
    """Eine Sammelstätte mit dem, was sie hergibt. Der Name ist Anzeige, die
    Zahl kommt aus dem Kern."""
    rule = next((entry for entry in SITE_RULES if entry["id"] == item["type"]), {})
    resource = next(iter(rule.get("dailyYield") or {}), None) or \
        next(iter(item.get("stockpile") or {}), None)
    return {
        "id": item["id"],
        "type": item["type"],
        "display": WORK_TYPES[item["type"]],
        "resource": resource,
        "resourceDisplay": RESOURCE_DISPLAY.get(resource, resource),
    }


WORK_SITES = [work_site(item) for item in SITES if item["type"] in WORK_TYPES]
SITE_TYPE_IDS = {rule["id"]: rule["numericId"] for rule in SITE_RULES}
RECIPES = build_recipes(
    work_types=WORK_TYPES,
    site_type_ids=SITE_TYPE_IDS,
    resource_ids=RESOURCE_IDS,
    resource_display=RESOURCE_DISPLAY,
)
RECIPE_BY_CONTENT = {recipe["contentId"]: recipe for recipe in RECIPES}
FIRE_ID = next(item["id"] for item in SITES if item["type"] == "firepit")
STORE_ID = next(item["id"] for item in SITES if item["type"] == "store_tent")
BUSH_ID = next(item["id"] for item in SITES if item["type"] == "bush")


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


def seed_script(seed: int) -> list[str]:
    lines = [
        f"init {seed} 10 {TICKS_PER_DAY} {FOOD_PER_DAY} {FOOD_RESOURCE} "
        f"{int(NEEDS['rationMilliPerPerson'])} {int(NEEDS['hungerPerDay'])} "
        f"{int(NEEDS['restPerDay'])} {int(NEEDS['eatAtHunger'])} {int(NEEDS['restAtRest'])}"
    ]
    # Rezepte vor den Stätten: der Kern prüft beim Zuweisen, ob der Ort passt.
    for recipe in RECIPES:
        lines.append(
            "recipe {id} {site} {tool} {input} {input_amount} {output} {output_amount}".format(
                id=recipe["id"], site=recipe["siteTypeId"], tool=recipe["tool"],
                input=recipe["input"], input_amount=recipe["inputAmount"],
                output=recipe["output"], output_amount=recipe["outputAmount"],
            )
        )
    yields = {rule["id"]: rule for rule in SITE_RULES}
    for site in SITES:
        lines.append(
            "create {id} {type} {x} {y}".format(
                id=site["id"], type=SITE_IDS[site["type"]], x=site["x"], y=site["y"],
            )
        )
        for resource_id, amount in sorted(site.get("stockpile", {}).items()):
            lines.append(f"add {site['id']} {RESOURCE_IDS[resource_id]} {amount}")
        rule = yields.get(site["type"], {})
        for resource_id, amount in sorted(rule.get("dailyYield", {}).items()):
            cap = rule.get("stockCap", {}).get(resource_id, amount)
            lines.append(f"yield {site['id']} {RESOURCE_IDS[resource_id]} {amount} {cap}")
    # Feste Verteilung, keine Zufallszahl: dieselbe Id beginnt immer im selben
    # Zustand, damit Hash und Replay über Läufe gleich bleiben. Die letzte Person
    # startet müde, damit Ruhe im Bild zu sehen ist.
    count = int(NEEDS["modeledCitizens"])
    for index in range(count):
        hunger = 120 + (index * 37) % 560
        rest = 250 if index == count - 1 else 900 - (index * 29) % 620
        lines.append(f"citizen {index + 1} {hunger} {rest}")
    return lines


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
    if hunger > 0:
        status = "lost"
    elif day >= DAYS:
        status = "won"
    else:
        status = "playing"

    return {
        "seed": seed,
        "tick": int(raw_state.get("tick", 0)),
        "day": min(day + 1, DAYS),
        "days": DAYS,
        "hunger": hunger,
        # Auswahl für die Anzeige: Kennung aus dem Kern, 0 heißt keine.
        "selected": int(raw_state.get("selected", 0)),
        "status": status,
        "hash": hash_value,
        "store": store["lots"],
        "bush": bush["lots"],
        "sites": sites,
        "rooms": rooms,
        "citizens": raw_state.get("citizens", []),
        "world": raw_state.get("world", {}),
        "needs": {
            "eatAtHunger": int(NEEDS["eatAtHunger"]),
            "restAtRest": int(NEEDS["restAtRest"]),
            "ration": int(NEEDS["rationMilliPerPerson"]),
        },
        "events": [describe(command, statuses[len(prefix) + index]) for index, command in enumerate(commands)],
    }


def describe(command: str, status: int | None) -> dict:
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
    if kind == "craft" and len(parts) == 3:
        answer["person"] = int(parts[1])
        answer["recipe"] = int(parts[2])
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
                "days": DAYS,
                "ticksPerDay": TICKS_PER_DAY,
                "foodPerDayMilli": FOOD_PER_DAY,
                "foodResource": KERNEL["foodResource"],
                "storeId": STORE_ID,
                "bushId": BUSH_ID,
                "foodId": FOOD_RESOURCE,
                "display": RESOURCE_DISPLAY,
                "needs": NEEDS,
                "rooms": ROOM_RULES,
                "branchId": RESOURCE_IDS["branch"],
                "stoneId": RESOURCE_IDS["stone"],
                "workSites": WORK_SITES,
                "recipes": RECIPES,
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
                bush_id=BUSH_ID, store_id=STORE_ID, food_resource=FOOD_RESOURCE,
                branch_resource=RESOURCE_IDS["branch"], stone_resource=RESOURCE_IDS["stone"],
                tree_id=next((item["id"] for item in SITES if item["type"] == "tree"), 0),
                fire_id=FIRE_ID,
                recipe_id=RECIPE_BY_CONTENT["chop_log"]["id"],
                axe_resource=RESOURCE_IDS["stone_axe"],
                store_type=SITE_IDS["store_tent"],
                tree_type=SITE_IDS["tree"],
            )})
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
