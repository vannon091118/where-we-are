"""Herstellen am Lagerplatz: Werkzeug aus Material, ohne Werkzeug.

Die Familie steht in content/recipes/ wie die Sammelrezepte (Ort, Material,
Ergebnis), nur ohne Werkzeug. Der Kern fasst hoechstens SIMCORE_MAX_RECIPES
Rezepte; deshalb nimmt diese Liste allein die Werkzeuge vom Lagerplatz
(clear_ground) auf — mehr gibt das Rezeptbuch fuer diesen Platz nicht her.
"""
from __future__ import annotations

import re
from pathlib import Path

from recipes import load_items

CRAFT_SITE = "clear_ground"
CRAFT_SITE_DISPLAY = "Lagerplatz"
MAX_RECIPES_HEADER = (Path(__file__).resolve().parent.parent / "simcore" / "include"
                      / "simcore_types.h")


def recipe_budget() -> int:
    """Wie viele Rezepte der Kern fasst (SIMCORE_MAX_RECIPES). Alles darueber
    lehnt er ab; die Zahl steht im Kern, nicht hier."""
    match = re.search(r"#define SIMCORE_MAX_RECIPES\s+(\d+)",
                      MAX_RECIPES_HEADER.read_text(encoding="utf-8"))
    return int(match.group(1)) if match else 8


def craft_recipe(item: dict, number: int, site_type_ids: dict, resource_ids: dict,
                 resource_display: dict, domains: dict, discovery_ids: dict,
                 discovery_display: dict) -> dict | None:
    """Ein Rezept ohne Werkzeug am Lagerplatz mit genau einem Ergebnis."""
    outputs = item.get("outputs") or []
    inputs = item.get("inputs") or []
    if item.get("site") != CRAFT_SITE or item.get("tool") or not inputs:
        return None
    if len(outputs) != 1:
        return None
    return {
        "id": number,
        "contentId": item["id"],
        "display": item["display"],
        "siteTypeId": site_type_ids[CRAFT_SITE],
        "siteDisplay": CRAFT_SITE_DISPLAY,
        "inputs": [
            {
                "resource": resource_ids[part["id"]],
                "key": part["id"],
                "amount": int(part["count"]),
                "display": resource_display[part["id"]],
            }
            for part in inputs
        ],
        "output": resource_ids[outputs[0]["id"]],
        "outputKey": outputs[0]["id"],
        "outputAmount": int(outputs[0]["count"]),
        "outputDisplay": resource_display[outputs[0]["id"]],
        "ticks": int(item["ticks"]),
        "domain": domains.get(item.get("practiceDomain") or "", 0),
        "requires": discovery_ids.get(item.get("discovery") or "", 0),
        "requiresDisplay": discovery_display.get(item.get("discovery") or "", ""),
    }


def build_craft_recipes(site_type_ids: dict, resource_ids: dict,
                        resource_display: dict, domains: dict,
                        discovery_ids: dict, discovery_display: dict,
                        limit: int | None = None) -> list[dict]:
    """Die Werkzeugrezepte in der Reihenfolge des Rezeptbuchs; die Position ist
    die Kennung, genau wie bei den Sammelrezepten. `limit` ist der Platz, den
    der Kern nach den Sammelrezepten noch frei hat — nur was dort hineinpasst,
    wird angemeldet, sonst entstuenden Tasten ohne Wirkung."""
    found = [
        recipe for recipe in (
            craft_recipe(item, index + 1, site_type_ids, resource_ids,
                         resource_display, domains, discovery_ids,
                         discovery_display)
            for index, item in enumerate(load_items())
        ) if recipe
    ]
    if limit is not None:
        return found[:max(0, limit)]
    return found


def recipe_lines(entries: list[dict]) -> list[str]:
    """Befehle fuer den Kern: ein Hauptmaterial im Rezept, der Rest als Zusatz."""
    lines: list[str] = []
    for entry in entries:
        parts = entry["inputs"]
        first = parts[0]
        lines.append(
            "recipe {id} {site} -1 {input} {amount} {output} {out_amount} "
            "{domain} {requires}".format(
                id=entry["id"], site=entry["siteTypeId"], input=first["resource"],
                amount=first["amount"], output=entry["output"],
                out_amount=entry["outputAmount"], domain=entry["domain"],
                requires=entry["requires"],
            )
        )
        for part in parts[1:]:
            lines.append(
                f"recipe_input {entry['id']} {part['resource']} {part['amount']}"
            )
    return lines
