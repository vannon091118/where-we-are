"""M3.4-Inhalte: die physische Kette für Holz, Stein und Eisen.

Die Zahlen kommen ausschließlich aus `content/`. Dieses Modul liest dieselbe
Recipe-Quelle wie der Host und liefert die vier Herstellungsrezepte, die der
Arbeitskern zusätzlich zu den Sammelrezepten braucht:

* `stone_pick` — Ast, Stein und Feuerstein werden zu einer Spitzhacke.
* `anvil` — Stein und Ast werden zu einem Amboss.
* `charcoal` — zwei Holzstämme werden am Feuer zu Holzkohle.
* `iron_bar` — zwei Eisenerze und Holzkohle werden an der Schmiede zum Barren.

Jedes Rezept nennt sein Hauptmaterial und bis zu drei Zusatzposten. Der Kern
prüft und bucht alle Posten gemeinsam; es gibt keinen freien Ertrag.
"""
from __future__ import annotations

import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "preview"))

import recipes  # noqa: E402
import server_config as sc  # noqa: E402

# Vier Rezepte ergänzen die vier Sammelrezepte aus HOST_RECIPES zu acht.
M34_CONTENT_IDS = ("stone_pick", "anvil", "charcoal", "iron_bar",
                   "hand_gather_flint")
# Die M3.4-Welt braucht kein Kohle-Rezept; der freie Platz gehört dem
# Feuerstein-Sammeln. Die Basiswelt und S1–S3 behalten alle vier Rezepte.
M34_BASE_SKIP_IDS = (13,)
M34_FORGE_ID = 10
M34_FORGE_X = 6
M34_FORGE_Y = 1

_ITEMS = {item["id"]: item for item in recipes.RECIPE_ITEMS}


def _amount(value: int) -> int:
    return int(value) * 1000


def build_recipes() -> list[dict]:
    base_id = max(recipe["id"] for recipe in sc.RECIPES) + 1
    result: list[dict] = []
    for offset, content_id in enumerate(M34_CONTENT_IDS):
        item = _ITEMS[content_id]
        inputs = item.get("inputs") or []
        if len(inputs) > 1 + 3:
            raise ValueError(f"{content_id}: mehr als drei Zusatzposten")
        output = (item.get("outputs") or [None])[0]
        if not output:
            raise ValueError(f"{content_id}: kein Ergebnis")
        primary = inputs[0] if inputs else None
        extras = inputs[1:]
        recipe = {
            "id": base_id + offset,
            "contentId": content_id,
            "display": item["display"],
            "site": item["site"],
            "siteTypeId": int(sc.SITE_TYPE_IDS[item["site"]]),
            "tool": int(sc.RESOURCE_IDS[item["tool"]]) if item.get("tool") else -1,
            "inputs": [
                {"resource": int(sc.RESOURCE_IDS[part["id"]]),
                 "amount": _amount(part["count"])}
                for part in inputs
            ],
            "primary": int(sc.RESOURCE_IDS[primary["id"]]) if primary else -1,
            "primaryAmount": _amount(primary["count"]) if primary else 0,
            "output": int(sc.RESOURCE_IDS[output["id"]]),
            "outputAmount": _amount(output["count"]),
            "domain": int(sc.DOMAIN_IDS[item["practiceDomain"]]),
            "requires": 0,
        }
        result.append(recipe)
    return result


M34_RECIPES = build_recipes()
M34_BY_CONTENT = {recipe["contentId"]: recipe for recipe in M34_RECIPES}


def recipe_lines() -> list[str]:
    """Acht Rezepte als CLI-Zeilen, inklusive Zusatzmaterial."""
    lines: list[str] = []
    for recipe in sc.RECIPES:
        if recipe["id"] in M34_BASE_SKIP_IDS:
            continue
        lines.append(
            "recipe %d %d %d %d %d %d %d %d %d" % (
                recipe["id"], recipe["siteTypeId"], recipe["tool"],
                recipe["input"], recipe["inputAmount"], recipe["output"],
                recipe["outputAmount"], recipe["domain"], recipe["requires"],
            )
        )
    for recipe in M34_RECIPES:
        lines.append(
            "recipe %d %d %d %d %d %d %d %d %d" % (
                recipe["id"], recipe["siteTypeId"], recipe["tool"],
                recipe["primary"], recipe["primaryAmount"], recipe["output"],
                recipe["outputAmount"], recipe["domain"], recipe["requires"],
            )
        )
        for part in recipe["inputs"][1:]:
            lines.append(
                "recipe_input %d %d %d" % (
                    recipe["id"], part["resource"], part["amount"],
                )
            )
    return lines


def forge_site_line() -> str:
    return "create %d %d %d %d" % (
        M34_FORGE_ID, int(sc.SITE_TYPE_IDS["forge"]), M34_FORGE_X, M34_FORGE_Y,
    )
