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
                discovery_ids: dict, discovery_display: dict) -> dict | None:
    """Ein Rezept, das an einer Sammelstätte mit Werkzeug läuft. Nur diese Familie
    gehört zur Arbeit am Ort; alles andere ist Herstellung an einem anderen Ort."""
    outputs = item.get("outputs") or []
    if item.get("site") not in work_types or not item.get("tool") or len(outputs) != 1:
        return None
    inputs = item.get("inputs") or []
    material = inputs[0] if inputs else None
    return {
        "id": number,
        "contentId": item["id"],
        "display": item["display"],
        "site": item["site"],
        "siteTypeId": site_type_ids[item["site"]],
        "siteDisplay": work_types[item["site"]],
        "tool": resource_ids[item["tool"]],
        "toolDisplay": resource_display[item["tool"]],
        "input": resource_ids[material["id"]] if material else -1,
        "inputAmount": int(material["count"]) * 1000 if material else 0,
        "inputDisplay": resource_display[material["id"]] if material else "",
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
                  discovery_display: dict | None = None) -> list[dict]:
    domains = domains or {}
    discovery_ids = discovery_ids or {}
    discovery_display = discovery_display or {}
    """Nur die Familie mit Sammelstätte, Werkzeug und genau einem Ergebnis."""
    return [
        recipe for recipe in (
            work_recipe(item, index + 1, work_types, site_type_ids, resource_ids,
                        resource_display, domains, discovery_ids, discovery_display)
            for index, item in enumerate(load_items())
        ) if recipe
    ]
