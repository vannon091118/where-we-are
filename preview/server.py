#!/usr/bin/env python3
"""Spielserver: führt den echten SimCore-Kern aus und liefert den Spielzustand.

Der Server rechnet nicht. Er baut die Kommandozeilen aus `content/` und schickt
sie an `cpp-core/build/simcore_cli`. Jede Zahl auf der Seite ist ein Ergebnis
des C-Kerns. Ein Tag endet, wenn der Kern seine Tagesregel ausführt.
"""
from __future__ import annotations

import json
import os
import re
import subprocess
import sys
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

from atlas import load_atlas
from recipes import build_recipes
from seed import seed_script
from server_config import (
    SITES, RESOURCES, SITE_RULES, ROOM_DEFS, ROOM_NAMES, KERNEL, START, RESOURCE_IDS, RESOURCE_NAMES, RESOURCE_DISPLAY, SITE_IDS, SITE_NAMES, SITE_MAP, TICKS_PER_DAY, NEEDS, FOOD_PER_DAY, FOOD_RESOURCE, PEOPLE, WORK_TYPES, WORK_SITES, SITE_TYPE_IDS, RECIPES, RECIPE_BY_CONTENT, CRAFT_RECIPES, DISCOVERIES, DOMAIN_DISPLAY, DOMAIN_NAMES, FIRE_ID, STORE_ID, BUSH_ID, load_json, work_site,
)
from checks import edge_cases
from longterm import MAX_YEARS, world_age
from snapshot import ensure_binary, food, replay, run_script

ROOT = Path(__file__).resolve().parent.parent
CLI = ROOT / "cpp-core" / "build" / "simcore_cli"
PORT = int(os.environ.get("PORT", "3000"))
HOST = os.environ.get("HOST", "127.0.0.1")
DEFAULT_SEED = 20261128
COMMAND_RE = re.compile(
    r"^((tick|transfer|consume|add|create|yield|claim|build|buildsite|work|select|craft|recipe|fire|migrate|watch)\s+[-0-9\s]+|(peace|anschluss))$"
)


def load_assets() -> dict:
    """Zeichnungen und Palette sind die einzige Bildquelle. Die Seite rät keine Farben."""
    drawings = []
    for path in sorted((ROOT / "assets" / "drawings").rglob("*.json")):
        drawings.append(json.loads(path.read_text(encoding="utf-8")))
    return {"palette": load_json("assets/palettes/base-palette.json"), "drawings": drawings}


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


# Stätten, die aus freiem Boden entstehen; der Name ist Anzeige wie bei WORK_TYPES.
STRUCTURE_TYPES = {"forge": "Schmiede"}


def core_structures() -> list[dict]:
    """Was der Kern bauen lässt, mit seinem Preis. content/sites.json nennt nur
    Kennung, Bauplatz und Reihenfolge; die Kosten kommen aus dem Kern, wie die
    Raumpreise — sonst stünde in der Leiste ein anderer Preis als im Kern."""
    answers, problem = run_script(seed_script(DEFAULT_SEED) + ["sitecosts"])
    if problem or not answers or "siteCosts" not in answers[-1]:
        print(f"Staettenkosten aus dem Kern fehlen: {problem or 'keine Antwort'}", file=sys.stderr)
        return []
    rules = {rule["numericId"]: rule for rule in SITE_RULES}
    structures = []
    for entry in answers[-1]["siteCosts"]:
        rule = rules.get(entry["type"], {})
        cells = int(rule.get("footprintCells") or 1)
        side = int(round(cells ** 0.5))
        structures.append({
            "id": rule.get("id", f"staette-{entry['type']}"),
            "siteTypeId": entry["type"],
            "display": STRUCTURE_TYPES.get(rule.get("id", ""), rule.get("id", "Stätte")),
            "span": [side, side] if side * side == cells else [1, 1],
            "placementCost": {"stone": entry["stone"], "wood_log": entry["wood"]},
            "requiresSite": rule.get("requiresSite"),
        })
    return structures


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
        if self.path in ("/asset-lab", "/asset-lab.html"):
            self.send_payload(200, (ROOT / "preview" / "asset-lab.html").read_bytes(), "text/html; charset=utf-8")
            return
        if self.path == "/asset-lab.js":
            self.send_payload(200, (ROOT / "preview" / "asset-lab.js").read_bytes(), "text/javascript; charset=utf-8")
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
                "structures": core_structures(),
                "branchId": RESOURCE_IDS["branch"],
                "stoneId": RESOURCE_IDS["stone"],
                "workSites": WORK_SITES,
                "siteMap": SITE_MAP,
                "recipes": RECIPES,
                "craftRecipes": CRAFT_RECIPES,
                "discoveries": DISCOVERIES,
                # In Kennungsreihenfolge: Index 0 ist Domäne 1.
                "domains": [DOMAIN_DISPLAY[name] for name in DOMAIN_NAMES],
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
                locked_recipe_id=RECIPE_BY_CONTENT["timbered_shaft"]["id"],
                locked_display=RECIPE_BY_CONTENT["timbered_shaft"]["display"],
                axe_resource=RESOURCE_IDS["stone_axe"],
                store_type=SITE_IDS["store_tent"],
                tree_type=SITE_IDS["tree"],
            )})
            return
        if self.path == "/api/longterm":
            years = payload.get("years", 250)
            if not isinstance(years, int) or isinstance(years, bool) or not 1 <= years <= MAX_YEARS:
                self.send_json(400, {"error": f"Weltalter: 1 bis {MAX_YEARS} Jahre."})
                return
            result = world_age(seed, years)
            if "error" in result:
                self.send_json(502, result)
                return
            self.send_json(200, result)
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
    server = ThreadingHTTPServer((HOST, PORT), Handler)
    sys.stderr.write(f"Spielserver auf http://{HOST}:{PORT}\n")
    server.serve_forever()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
