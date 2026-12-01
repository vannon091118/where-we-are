"""Startaufstellung als Befehlsfolge für den Kern.

   Dieselben Zahlen wie content/; der Kern führt sie aus. Keine Zufallszahl,
   damit Hash und Replay über Läufe gleich bleiben."""
from server_config import SITES, SITE_RULES, RECIPES, CRAFT_RECIPE_LINES, DISCOVERIES, RESOURCE_IDS, NEEDS, TICKS_PER_DAY, FOOD_PER_DAY, FOOD_RESOURCE, SITE_IDS, START


def seed_script(seed: int) -> list[str]:
    lines = [
        f"init {seed} 10 {TICKS_PER_DAY} {FOOD_PER_DAY} {FOOD_RESOURCE} "
        f"{int(NEEDS['rationMilliPerPerson'])} {int(NEEDS['hungerPerDay'])} "
        f"{int(NEEDS['restPerDay'])} {int(NEEDS['eatAtHunger'])} {int(NEEDS['restAtRest'])}"
    ]
    # Rezepte vor den Stätten: der Kern prüft beim Zuweisen, ob der Ort passt.
    for recipe in RECIPES:
        lines.append(
            "recipe {id} {site} {tool} {input} {input_amount} {output} {output_amount} {domain} {requires}".format(
                id=recipe["id"], site=recipe["siteTypeId"], tool=recipe["tool"],
                input=recipe["input"], input_amount=recipe["inputAmount"],
                output=recipe["output"], output_amount=recipe["outputAmount"],
                domain=recipe.get("domain", 0), requires=recipe.get("requires", 0),
            )
        )
        # Zusatzmaterial wie Kohle im Schmelzrezept: der Kern prüft und bucht es
        # zusammen mit dem Hauptmaterial.
        for extra in recipe.get("extras") or []:
            lines.append(
                "recipe_input {id} {resource} {amount}".format(
                    id=recipe["id"], resource=extra["resource"],
                    amount=extra["amount"],
                )
            )
    # Werkzeuge vom Lagerplatz: dieselbe Rezeptfamilie ohne Werkzeug, die
    # Zusatzmaterialien gehen als `recipe_input` hinterher.
    lines.extend(CRAFT_RECIPE_LINES)
    # Wissenskandidaten vor den Stätten: der Kern prüft am Tageswechsel nur, was
    # angemeldet ist. Kennung, Domäne, Schwelle, Halbwert, Bedarf und Material
    # kommen aus content/discoveries.json.
    for discovery in DISCOVERIES:
        lines.append(
            "discovery {id} {domain} {threshold} {half} {requires} {input} {amount}".format(
                id=discovery["id"], domain=discovery["domain"],
                threshold=discovery["threshold"], half=discovery["half"],
                requires=discovery["requires"], input=discovery["input"],
                amount=discovery["inputAmount"],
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
    dist = START["startDistribution"]
    for index in range(count):
        hunger = dist["hungerBase"] + (index * dist["hungerStep"]) % dist["hungerModulo"]
        rest = dist["lastRest"] if index == count - 1 else \
            dist["restBase"] - (index * dist["restStep"]) % dist["restModulo"]
        lines.append(f"citizen {index + 1} {hunger} {rest}")
    return lines


