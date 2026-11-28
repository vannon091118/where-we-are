"""Inhalte aus content/ als Zahlen und Namen für den Server.

   Der Kern kennt keine Namen; hier werden sie einmal gelesen, damit die
   Seite und die Startaufstellung dieselben Zahlen benutzen."""
from __future__ import annotations

import json
from pathlib import Path

from recipes import build_recipes

ROOT = Path(__file__).resolve().parent.parent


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


