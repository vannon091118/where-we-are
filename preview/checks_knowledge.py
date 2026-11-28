"""Prüfungen zu Wissenspool und Erkenntnis.

Alle Zahlen kommen aus dem Kern: die Prüfungen lesen nur `knowledge` aus dem
Snapshot. Eigene Datei, damit `checks.py` lesbar bleibt.
"""


def knowledge_cases(seed, base, *, replay, ticks_per_day, store_id, recipe_id,
                    food_resource, food_per_day, start_ids, discoveries,
                    locked_recipe_id=0, locked_display=""):
    """Wissen wächst aus Arbeit, bleibt in seiner Domäne und kommt als Erkenntnis
    erst am Tageswechsel."""
    feed = f"add {store_id} {food_resource} {food_per_day * 40}"
    work = [f"craft {person} {recipe_id}" for person in start_ids]

    def pools(state):
        return (state.get("knowledge") or {}).get("pools") or []

    def knowledge(state):
        return state.get("knowledge") or {}

    def name_of(identifier):
        return next((item["display"] for item in discoveries if item["id"] == identifier),
                    str(identifier))

    idle = replay(seed, [f"tick {ticks_per_day * 3}"])
    worked = replay(seed, [feed] + work + [f"tick {ticks_per_day * 3}"])
    learned = replay(seed, [feed] + work + [f"tick {ticks_per_day * 14}"])
    worked_pools = pools(worked)
    learned_pools = pools(learned)
    last = knowledge(learned).get("last", 0)
    skills = knowledge(worked).get("skill") or []

    def recipe_state(state):
        return next((item for item in (state.get("recipes") or [])
                     if item.get("id") == locked_recipe_id), None)

    def last_status(state):
        return ((state.get("events") or [{}])[-1] or {}).get("status")

    return [
        {
            "label": "Ohne Arbeit bleibt der Wissenspool leer",
            "ok": not any(pools(idle)) and knowledge(idle).get("known") == 0,
            "detail": f"höchster Pool {max(pools(idle) or [0])} nach drei Tagen ohne Auftrag",
        },
        {
            "label": "Arbeit mehrt den Pool ihrer Domäne",
            "ok": len(worked_pools) == 10 and worked_pools[2] > 0
            and sum(worked_pools) == worked_pools[2],
            "detail": f"Abbau {worked_pools[2] if len(worked_pools) > 2 else 0}, "
                      f"alle anderen Domänen zusammen "
                      f"{sum(worked_pools) - (worked_pools[2] if len(worked_pools) > 2 else 0)}",
        },
        {
            "label": "Können wächst nur aus Arbeit",
            "ok": len(skills) == 10 and skills[2] > 0 and not any(knowledge(idle).get("skill") or []),
            "detail": f"Können Abbau {skills[2] if len(skills) > 2 else 0} nach drei Tagen Arbeit, "
                      f"ohne Auftrag 0",
        },
        {
            "label": "Ohne Erkenntnis ist das Rezept gesperrt",
            "ok": last_status(replay(seed, [f"craft {start_ids[0]} {locked_recipe_id}"]))
            == -29
            and (recipe_state(worked) or {}).get("unlocked", 1) == 0
            and (recipe_state(worked) or {}).get("requires", 0) != 0,
            "detail": f"{locked_display or locked_recipe_id} wird mit -29 abgewiesen, "
                      f"Sperre im Zustand gemeldet",
        },
        {
            "label": "Die Erkenntnis schaltet die Herstellung frei",
            "ok": (recipe_state(learned) or {}).get("requires", 0) == last
            and (recipe_state(learned) or {}).get("unlocked", 0) == 1
            and (recipe_state(learned) or {}).get("ability", 0) > 0,
            "detail": f"Erkenntnis {name_of(last)} öffnet {locked_display or locked_recipe_id} "
                      f"mit Fähigkeit {(recipe_state(learned) or {}).get('ability', 0)}",
        },
        {
            "label": "Der Pool wird zur Erkenntnis, nicht verbraucht",
            "ok": knowledge(learned).get("known", 0) >= 1
            and knowledge(learned).get("events", 0) == knowledge(learned).get("known", 0)
            and learned_pools[2] > worked_pools[2],
            "detail": f"erkannt: {name_of(last)}, Abbau {learned_pools[2] if len(learned_pools) > 2 else 0} "
                      f"({knowledge(learned).get('events', 0)} Erkenntnisse)",
        },
    ]
