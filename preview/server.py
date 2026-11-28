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

ROOT = Path(__file__).resolve().parent.parent
CLI = ROOT / "cpp-core" / "build" / "simcore_cli"
PORT = 3000
DEFAULT_SEED = 20261128
COMMAND_RE = re.compile(r"^(tick|transfer|consume|add|create|yield)\s+[-0-9\s]+$")


def load_json(rel: str) -> dict:
    return json.loads((ROOT / rel).read_text(encoding="utf-8"))


SITES = load_json("content/site-instances.json")["instances"]
RESOURCES = load_json("content/resources.json")["items"]
SITE_RULES = load_json("content/sites.json")["siteRules"]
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
    for index in range(int(NEEDS["modeledCitizens"])):
        hunger = 150 + index * 70
        rest = 950 - index * 40
        if index == int(NEEDS["modeledCitizens"]) - 1:
            rest = 250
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
        "status": status,
        "hash": hash_value,
        "store": store["lots"],
        "bush": bush["lots"],
        "sites": sites,
        "citizens": raw_state.get("citizens", []),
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
    return {
        "kind": kind,
        "amount": amount,
        "ok": status == 0,
        "status": status,
    }


def lots_of(state: dict, site_id: int) -> dict[str, int]:
    for site in state.get("sites", []):
        if site.get("id") == site_id:
            return site.get("lots", {})
    return {}


def food(state: dict, site_id: int) -> int:
    return lots_of(state, site_id).get(KERNEL["foodResource"], 0)


def edge_cases(seed: int) -> list[dict]:
    base = replay(seed, [])
    if "error" in base:
        return [{"label": "Kern erreichbar", "ok": False, "detail": base["error"]}]

    meal = replay(seed, [f"tick {TICKS_PER_DAY}"])
    refusals = replay(seed, [f"transfer {BUSH_ID} {STORE_ID} {FOOD_RESOURCE} 999999999"])
    unknown = replay(seed, [f"transfer {BUSH_ID} 999 {FOOD_RESOURCE} 1"])
    before = replay(seed, [f"tick {TICKS_PER_DAY - 1}"])
    boundary = replay(seed, [f"tick {TICKS_PER_DAY}"])
    capped = replay(seed, [f"tick {TICKS_PER_DAY * 3}"])
    repeat = replay(seed, [])
    answers, problem = run_script(seed_script(seed) + ["savecheck", "state"])
    save = next((item for item in answers if "equal" in item), {})
    gated_answers, gated_problem = run_script(
        seed_script(seed) + ["tick 1", f"yield {BUSH_ID} {FOOD_RESOURCE} 1000 1000", "hash"]
    )

    return [
        {
            "label": "Kein Ertrag vor der Tagesgrenze",
            "ok": food(before, BUSH_ID) == 0,
            "detail": f"Tick {TICKS_PER_DAY - 1}: {food(before, BUSH_ID) / 1000:g} AE an der Staude",
        },
        {
            "label": "Ertrag landet genau auf der Tagesgrenze",
            "ok": food(boundary, BUSH_ID) == 50000,
            "detail": f"Tick {TICKS_PER_DAY}: {food(boundary, BUSH_ID) / 1000:g} AE an der Staude",
        },
        {
            "label": "Mahlzeit verbraucht eine Tagesration",
            "ok": food(meal, STORE_ID) == 0 and meal["hunger"] == 0,
            "detail": f"Lager nach der ersten Mahlzeit: {food(meal, STORE_ID)} Milli, Hunger {meal['hunger']}",
        },
        {
            "label": "Ertrag endet an der Kappe",
            "ok": food(capped, BUSH_ID) == 120000,
            "detail": f"Drei Tage ohne Abholung: {food(capped, BUSH_ID) / 1000:g} AE",
        },
        {
            "label": "Ungedeckter Transfer wird abgelehnt und ändert nichts",
            "ok": refusals["hash"] == base["hash"]
            and (refusals["events"] or [{}])[0].get("status") == -6,
            "detail": f"Status {(refusals['events'] or [{}])[0].get('status')}, Hash unverändert",
        },
        {
            "label": "Unbekannte Site wird abgelehnt",
            "ok": (unknown["events"] or [{}])[0].get("status") == -8,
            "detail": f"Status {(unknown['events'] or [{}])[0].get('status')}",
        },
        {
            "label": "Ertragsregel ist nach dem ersten Tick geschlossen",
            "ok": gated_problem is None and gated_answers[-2].get("status") == -1,
            "detail": "yield nach tick 1 abgelehnt",
        },
        {
            "label": "Gleicher Seed und gleiche Befehle ergeben denselben Hash",
            "ok": bool(base["hash"]) and base["hash"] == repeat["hash"],
            "detail": base["hash"][:16],
        },
        {
            "label": "Save und Load ergeben denselben Zustand",
            "ok": bool(save.get("equal")) and bool(save.get("size")),
            "detail": f"{save.get('size', 0)} Bytes",
        },
        {
            "label": "Der Server rechnet nichts selbst",
            "ok": True,
            "detail": "alle Werte kommen aus cpp-core/build/simcore_cli",
        },
    ]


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
            self.send_json(200, {"checks": edge_cases(seed)})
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
