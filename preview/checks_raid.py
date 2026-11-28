"""Prüfungen zum Überfall: Zug auf der Karte, Ankunft und Wachen.

Alle Zahlen kommen aus dem Kern (`threat`, `provisions`, `citizens`); hier wird
nichts nachgerechnet. Eigene Datei, damit `checks.py` lesbar bleibt.
"""


def raid_cases(seed, base, *, replay, ticks_per_day, store_id, food_resource,
               start_ids):
    citizens = len(base.get("citizens") or [])
    stones = base.get("store", {}).get("stone", 0)
    start_berries = base.get("store", {}).get("berry", 0)
    claimable = next((region for region in base.get("world", {}).get("regions", [])
                      if region["faction"] != 1 and region["neighbour"]
                      and region["garrison"] <= len(start_ids)
                      and region["claimCost"] <= stones), None)
    fed = [f"add {store_id} {food_resource} {start_berries * 200}"]
    quiet = base.get("threat") or {}

    if not claimable:
        return [{
            "label": "Überfall braucht eine Region zum Nehmen",
            "ok": True,
            "detail": "keine beanspruchbare Nachbarregion im Startbild",
        }]

    claimed = replay(seed, fed + [f"claim {claimable['id']}"])
    plan = claimed.get("threat") or {}
    march_day = max(3, int(plan.get("arrivesDay", 3)))
    marching = replay(seed, fed + [f"claim {claimable['id']}", f"tick {ticks_per_day * 3}"])
    arrived = replay(seed, fed + [f"claim {claimable['id']}",
                                  f"tick {ticks_per_day * march_day}"])
    strength = int(plan.get("strength", 0))
    held = replay(seed, fed + [f"claim {claimable['id']}", f"watch {strength}",
                               f"tick {ticks_per_day * march_day}"])
    refused = replay(seed, [f"watch {len(start_ids) + 5}"])

    def threat_of(state):
        return state.get("threat") or {}

    def deaths(state):
        return (state.get("provisions") or {}).get("deaths", 0)

    march = threat_of(marching)
    arrive = threat_of(arrived)
    hold = threat_of(held)
    return [
        {
            "label": "Ohne Land steht der Zug am Rand",
            "ok": int(quiet.get("active", 1)) == 0 and int(quiet.get("state", 9)) == 0
            and int(quiet.get("distance", 0)) > 0,
            "detail": f"Zustand {quiet.get('state')}, {quiet.get('distance')} Schritte bis zur Heimat",
        },
        {
            "label": "Mit Land und Tag drei zieht der Zug los",
            "ok": int(march.get("active", 0)) == 1 and int(march.get("state", 9)) == 1
            and march.get("region") == march.get("from"),
            "detail": f"Zustand {march.get('state')} in Region {march.get('region')}",
        },
        {
            "label": "Am Ankunftstag fordert der Zug seine Toten",
            "ok": int(arrive.get("state", 0)) == 2
            and citizens - len(arrived.get("citizens") or []) == int(arrive.get("losses", 0))
            and deaths(arrived) == int(arrive.get("losses", 0)),
            "detail": f"{arrive.get('losses')} Bürger tot, Bilanz {deaths(arrived)}",
        },
        {
            "label": "Wachen halten den Zug ab",
            "ok": int(hold.get("state", 0)) == 3 and deaths(held) == 0
            and len(held.get("citizens") or []) == citizens,
            "detail": f"Zustand {hold.get('state')} bei {hold.get('archers')} Wachen, "
                      f"Bilanz {deaths(held)}",
        },
        {
            "label": "Mehr Wachen als Bürger weist der Kern ab",
            "ok": (refused.get("events") or [{}])[0].get("status") == -25,
            "detail": f"Status {(refused.get('events') or [{}])[0].get('status')}",
        },
    ]
