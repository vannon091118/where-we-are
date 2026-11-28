"""Prüfungen zum Überfall: Zug auf der Karte, Ankunft und Wachen.

Alle Zahlen kommen aus dem Kern (`threat`, `provisions`, `citizens`); hier wird
nichts nachgerechnet. Eigene Datei, damit `checks.py` lesbar bleibt.
"""


def raid_cases(seed, base, *, replay, ticks_per_day, store_id, food_resource,
               stone_resource, start_ids):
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
    ] + peace_cases(
        seed, base, claimable, fed, plan, replay=replay, ticks_per_day=ticks_per_day,
        store_id=store_id, stone_resource=stone_resource, start_ids=start_ids,
        citizens=citizens,
    )


def peace_cases(seed, base, claimable, fed, plan, *, replay, ticks_per_day, store_id,
                stone_resource, start_ids, citizens):
    """Anschluss statt Kampf: Tribut, keine Toten, Ablehnung, nächste Welle.

    Ein Tag nach dem Aufbruch wird verhandelt — vor der Ankunft, sonst gäbe es
    nichts zu kaufen. Alle Zahlen liest `threat` und das Lager aus dem Kern.
    """
    arrives = int(plan.get("arrivesDay", 6))
    price = int(plan.get("price", 0))
    period = int(plan.get("periodDays", 10))
    march_day = max(1, arrives - 2)
    lead = [f"claim {claimable['id']}", f"tick {ticks_per_day * march_day}"]
    marching = replay(seed, fed + lead)
    stone_before = (marching.get("store") or {}).get("stone", 0)

    bought = replay(seed, fed + lead + ["peace"])
    bought_threat = bought.get("threat") or {}
    stone_after = (bought.get("store") or {}).get("stone", 0)

    quiet = replay(seed, fed + lead + ["peace", f"tick {ticks_per_day * (arrives - march_day)}"])
    no_raid = replay(seed, ["peace"])

    poor_setup = ([] if stone_before <= 5
                  else [f"consume {store_id} {stone_resource} {stone_before - 5}"])
    poor = replay(seed, fed + lead + poor_setup + ["peace"])
    poor_threat = poor.get("threat") or {}

    # Die nächste Welle bricht einen Tag nach ihrem Aufbruch auf: Ankunft der
    # alten Welle plus Wellenabstand minus Weg dorthin.
    next_wave_start = arrives + period - int(plan.get("distance", 1))
    second = replay(seed, fed + lead + ["peace",
                                        f"tick {ticks_per_day * (next_wave_start + 1 - march_day)}"])
    second_threat = second.get("threat") or {}

    # Abwehr über den Kern-Befehl `watch`: Stärke Wachen halten Stärke Angreifer.
    strength = int(plan.get("strength", 0))
    held = replay(seed, fed + [f"claim {claimable['id']}", f"watch {strength}",
                               f"tick {ticks_per_day * arrives}"])
    held_threat = held.get("threat") or {}

    def deaths(state):
        return (state.get("provisions") or {}).get("deaths", 0)

    return [
        {
            "label": "Anschluss zahlt Tribut und dreht den Zug um",
            "ok": int(bought_threat.get("state", 0)) == 4
            and int(bought_threat.get("paid", 0)) == price
            and stone_before - stone_after == price,
            "detail": f"Zustand {bought_threat.get('state')}, "
                      f"{stone_before - stone_after} Steine Tribut bei Preis {price}",
        },
        {
            "label": "Mit Anschluss stirbt am Ankunftstag niemand",
            "ok": int((quiet.get("threat") or {}).get("state", 0)) == 4
            and deaths(quiet) == 0
            and len(quiet.get("citizens") or []) == citizens,
            "detail": f"Bilanz {deaths(quiet)}, {len(quiet.get('citizens') or [])} Bürger",
        },
        {
            "label": "Ohne Vorrat wird der Anschluss abgelehnt",
            "ok": (poor.get("events") or [{}])[-1].get("status") == -6
            and int(poor_threat.get("paid", 0)) == 0
            and int(poor_threat.get("state", 0)) == 1,
            "detail": f"Status {(poor.get('events') or [{}])[-1].get('status')}, "
                      f"Tribut {poor_threat.get('paid')}, Zug {poor_threat.get('state')}",
        },
        {
            "label": "Der Frieden gilt eine Welle",
            "ok": int(second_threat.get("state", 0)) == 1
            and int(second_threat.get("wave", 0)) == 2,
            "detail": f"Zustand {second_threat.get('state')}, Welle {second_threat.get('wave')}",
        },
        {
            "label": "Ohne Zug kein Anschluss",
            "ok": (no_raid.get("events") or [{}])[0].get("status") == -30,
            "detail": f"Status {(no_raid.get('events') or [{}])[0].get('status')}",
        },
        {
            "label": "Volle Wache wehrt den Zug ab (Zustand 3)",
            "ok": int(held_threat.get("state", 0)) == 3
            and int(held_threat.get("losses", 9)) == 0
            and int(held_threat.get("archers", 0)) == strength
            and deaths(held) == 0,
            "detail": f"Zustand {held_threat.get('state')}, "
                      f"{held_threat.get('archers')} Wachen, Bilanz {deaths(held)}",
        },
    ]
