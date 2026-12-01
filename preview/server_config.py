"""Inhalte aus content/ als Zahlen und Namen für den Server.

   Der Kern kennt keine Namen; hier werden sie einmal gelesen, damit die
   Seite und die Startaufstellung dieselben Zahlen benutzen."""
from __future__ import annotations

import json
from pathlib import Path

from craft_recipes import build_craft_recipes, recipe_budget, recipe_lines
from recipes import build_recipes

ROOT = Path(__file__).resolve().parent.parent


def load_json(rel: str) -> dict:
    return json.loads((ROOT / rel).read_text(encoding="utf-8"))


SITES = load_json("content/site-instances.json")["instances"]
RESOURCES = load_json("content/resources.json")["items"]
SITE_RULES = load_json("content/sites.json")["siteRules"]
ROOM_DEFS = load_json("content/rooms.json")["roomRules"]
ROOM_NAMES = {rule["numericId"]: rule["id"] for rule in ROOM_DEFS}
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
# Sammelstätten, an denen Arbeit am Ort möglich ist; die Namen sind Anzeige.
WORK_TYPES = {"tree": "Wald", "bush": "Staude", "stone_scatter": "Stein",
              "ore_node": "Erz", "coal_node": "Kohle"}
def work_site(item: dict) -> dict:
    """Eine Sammelstätte mit dem, was sie hergibt. Der Name ist Anzeige, die
    Zahl kommt aus dem Kern. `yields` sagt, ob der Kern dort überhaupt etwas
    bucht (Tagesertrag aus content/sites.json); ohne Ertrag ist die Stätte kein
    Arbeitsplatz, sondern nur über ihr Rezept erreichbar."""
    rule = next((entry for entry in SITE_RULES if entry["id"] == item["type"]), {})
    yields = rule.get("dailyYield") or {}
    resource = next(iter(yields), None) or next(iter(item.get("stockpile") or {}), None)
    return {
        "id": item["id"],
        "type": item["type"],
        "display": WORK_TYPES[item["type"]],
        "resource": resource,
        "resourceDisplay": RESOURCE_DISPLAY.get(resource, resource),
        "yields": bool(yields),
    }


WORK_SITES = [work_site(item) for item in SITES if item["type"] in WORK_TYPES]
# Kartenkoordinaten der Stätten: `x`/`y` im Kern sind das M3-Raster, `mapX`/
# `mapY` ist die Stelle in der 128 x 80-Region. Der Host zeichnet auf den
# Kartenwerten (M4, eine Stättenposition). Ohne sie steht die Siedlung im
# Browser am Kartenrand auf Wasser und der Bauplan des Kerns hat rundherum
# kein freies Feld.
SITE_MAP = {item["id"]: [int(item["mapX"]), int(item["mapY"])] for item in SITES}
# Wissen: Domänen in der Reihenfolge von content/practice.json; die Kennung ist
# der Index plus eins, damit 0 „keine Domäne" bleiben kann.
PRACTICE = load_json("content/practice.json")
DOMAIN_NAMES = PRACTICE["domains"]
DOMAIN_IDS = {name: index + 1 for index, name in enumerate(DOMAIN_NAMES)}
DOMAIN_DISPLAY = {
    "FORAGING": "Sammeln", "FARMING": "Ackerbau", "EXTRACTION": "Abbau",
    "SMITHING": "Schmieden", "MECHANICS": "Mechanik", "CRAFTING": "Handwerk",
    "BUILDING": "Bauen", "HAULING": "Tragen", "CARE": "Fürsorge",
    "ADMINISTRATION": "Verwaltung",
}


def build_discoveries() -> list[dict]:
    """Kandidaten aus content/discoveries.json mit Kennungen für den Kern."""
    items = load_json("content/discoveries.json")["items"]
    ids = {item["id"]: index + 1 for index, item in enumerate(items)}
    discoveries = []
    for index, item in enumerate(items):
        inputs = item.get("experimentInputs") or {}
        material = next(iter(inputs), None)
        discoveries.append({
            "id": index + 1,
            "contentId": item["id"],
            "display": item["display"],
            "domain": DOMAIN_IDS.get(item["domain"], 0),
            "domainDisplay": DOMAIN_DISPLAY.get(item["domain"], item["domain"]),
            "threshold": int(item["eligibilityPool"]),
            "half": int(item["halfSaturation"]),
            "requires": ids.get((item.get("requires") or [None])[0], 0),
            "input": RESOURCE_IDS.get(material, -1) if material else -1,
            "inputAmount": int(inputs[material]) * 1000 if material else 0,
            "inputDisplay": RESOURCE_DISPLAY.get(material, "") if material else "",
        })
    return discoveries


DISCOVERIES = build_discoveries()
SITE_TYPE_IDS = {rule["id"]: rule["numericId"] for rule in SITE_RULES}
DISCOVERY_IDS = {item["contentId"]: item["id"] for item in DISCOVERIES}
DISCOVERY_DISPLAY = {item["contentId"]: item["display"] for item in DISCOVERIES}
# Anzeigenamen der Stätten: die Sammelstätten stehen in WORK_TYPES, die
# Werkstätten hier. content/sites.json trägt Kennung und Preise, keine Namen.
SITE_WORD = dict(WORK_TYPES) | {
    "clear_ground": "Freier Boden", "firepit": "Feuerstelle",
    "field": "Feld", "forge": "Schmiede", "engineering_shop": "Mechanikwerkstatt",
}
SITE_DISPLAY = {rule["id"]: SITE_WORD.get(rule["id"], rule["id"]) for rule in SITE_RULES}
RECIPES = build_recipes(
    work_types=WORK_TYPES,
    site_type_ids=SITE_TYPE_IDS,
    resource_ids=RESOURCE_IDS,
    resource_display=RESOURCE_DISPLAY,
    domains=DOMAIN_IDS,
    discovery_ids=DISCOVERY_IDS,
    discovery_display=DISCOVERY_DISPLAY,
    site_display=SITE_DISPLAY,
)
RECIPE_BY_CONTENT = {recipe["contentId"]: recipe for recipe in RECIPES}
# Werkzeugrezepte vom Lagerplatz: derselbe Kern, nur ohne Werkzeug im Rezept.
CRAFT_RECIPES = build_craft_recipes(
    site_type_ids=SITE_TYPE_IDS,
    resource_ids=RESOURCE_IDS,
    resource_display=RESOURCE_DISPLAY,
    domains=DOMAIN_IDS,
    discovery_ids=DISCOVERY_IDS,
    discovery_display=DISCOVERY_DISPLAY,
    limit=recipe_budget() - len(RECIPES),
)
CRAFT_RECIPE_LINES = recipe_lines(CRAFT_RECIPES)
FIRE_ID = next(item["id"] for item in SITES if item["type"] == "firepit")
STORE_ID = next(item["id"] for item in SITES if item["type"] == "store_tent")
BUSH_ID = next(item["id"] for item in SITES if item["type"] == "bush")


