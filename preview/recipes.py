"""Rezepte für die Arbeit am Ort: Sammelstätte plus Werkzeug ergibt ein Ergebnis.

Die Zahlen kommen aus den thematischen Teilen unter `content/recipes/`, die `content/recipes.json` als Index nennt; die Kennungen vergibt die Reihenfolge.
Der Kern prüft Ort, Werkzeug und Material; hier wird nur übersetzt.
"""
from __future__ import annotations

import json
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent


def load_items() -> list[dict]:
    """Rezepte aus dem geteilten Bestand: content/recipes.json nennt die Teile,
    hier wird die Reihenfolge daraus. Die Position in der Liste ist die Kennung."""
    index = json.loads((ROOT / "content" / "recipes.json").read_text(encoding="utf-8"))
    items: list[dict] = []
    for part in index["parts"]:
        items.extend(json.loads((ROOT / part).read_text(encoding="utf-8"))["items"])
    return items


RECIPE_ITEMS = load_items()


def work_recipe(item: dict, number: int, work_types: dict, site_type_ids: dict,
                resource_ids: dict, resource_display: dict, domains: dict,
                discovery_ids: dict, discovery_display: dict,
                site_display: dict | None = None) -> dict | None:
    """Ein Rezept, das an einer Stätte läuft. Sammelstätten verlangen ein
    Werkzeug, Werkstätten (Schmiede, Feuerstelle) nicht; der freie Boden hat
    mit den Werkzeugrezepten seinen eigenen Weg."""
    outputs = item.get("outputs") or []
    site = item.get("site")
    if site not in site_type_ids or site == "clear_ground" or len(outputs) != 1:
        return None
    if site in work_types and not item.get("tool"):
        return None
    names = site_display or {}
    inputs = item.get("inputs") or []
    material = inputs[0] if inputs else None
    tool = item.get("tool")
    return {
        "id": number,
        "contentId": item["id"],
        "display": item["display"],
        "site": site,
        "siteTypeId": site_type_ids[site],
        "siteDisplay": work_types.get(site) or names.get(site, site),
        "tool": resource_ids[tool] if tool else -1,
        "toolDisplay": resource_display[tool] if tool else "ohne Werkzeug",
        "input": resource_ids[material["id"]] if material else -1,
        "inputAmount": int(material["count"]) * 1000 if material else 0,
        "inputDisplay": resource_display[material["id"]] if material else "",
        # Zusatzmaterial: der Kern prüft und bucht es mit, sonst schmölze Erz
        # ohne Kohle. Reihenfolge wie im Rezeptbuch.
        "extras": [
            {
                "resource": resource_ids[part["id"]],
                "amount": int(part["count"]) * 1000,
                "display": resource_display[part["id"]],
            }
            for part in inputs[1:]
        ],
        "output": resource_ids[outputs[0]["id"]],
        "outputKey": outputs[0]["id"],
        "outputAmount": int(outputs[0]["count"]) * 1000,
        "outputDisplay": resource_display[outputs[0]["id"]],
        "ticks": int(item["ticks"]),
        "domain": domains.get(item.get("practiceDomain") or "", 0),
        # CRAFTABLE-Gate: die Erkenntnis, ohne die das Rezept gesperrt bleibt.
        "requires": discovery_ids.get(item.get("discovery") or "", 0),
        "requiresDisplay": discovery_display.get(item.get("discovery") or "", ""),
    }


def build_recipes(work_types: dict, site_type_ids: dict, resource_ids: dict,
                  resource_display: dict, domains: dict | None = None,
                  discovery_ids: dict | None = None,
                  discovery_display: dict | None = None,
                  site_display: dict | None = None) -> list[dict]:
    domains = domains or {}
    discovery_ids = discovery_ids or {}
    discovery_display = discovery_display or {}
    """Die Rezeptfamilie der Stätten: genau ein Ergebnis je Rezept."""
    return [
        recipe for recipe in (
            work_recipe(item, index + 1, work_types, site_type_ids, resource_ids,
                        resource_display, domains, discovery_ids, discovery_display,
                        site_display)
            for index, item in enumerate(load_items())
        ) if recipe
    ]
