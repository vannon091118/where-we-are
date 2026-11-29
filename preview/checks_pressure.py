"""Prüfungen zu Expansionsdruck, Stagnationsdruck und Eroberung.

Alle Zahlen kommen aus dem Kern; die Prüfungen lesen nur `pressure` und `status`
aus dem Snapshot des Servers. Eigene Datei, damit `checks.py` lesbar bleibt.
"""


def pressure_cases(seed, base, *, replay, ticks_per_day, store_id, food_resource,
                   empty_store, start_berries, start_ids):
    stones = base.get("store", {}).get("stone", 0)
    claimable = next((region for region in base.get("world", {}).get("regions", [])
                      if region["faction"] != 1 and region["neighbour"]
                      and region["garrison"] <= len(start_ids)
                      and region["claimCost"] <= stones), None)
    claimed = replay(seed, [f"claim {claimable['id']}"]) if claimable else {}
    idle_days = replay(seed, [f"tick {ticks_per_day * 9}"])
    rearmed = replay(seed, [f"tick {ticks_per_day * 6}"])
    starving = replay(seed, empty_store + [f"tick {ticks_per_day * 6}"])
    fed = [f"add {store_id} {food_resource} {start_berries * 200}"]
    # Besatzung ist ein Zustand, aber kein Schutz vor dem Überfall. Ein
    # 60-Tage-Lauf ohne Wache tötet alle fünf Bürger; dann ist gameOver wahr,
    # weil niemand mehr lebt (D-73), nicht weil die Heimat besetzt ist. Für die
    # Besatzung prüfen wir deshalb einen 60-Tage-Lauf mit einer überlebenden
    # Siedlung: nach dem Besatzungswechsel werden Siedler aufgenommen und als
    # Wache gebunden. Status und gameOver kommen aus dem Kern; die Bürgerzahl
    # wird nicht in Python nachgezählt.
    siege = {}
    if claimable:
        settlers = 2 * len(start_ids)
        guarded = replay(seed, fed + [f"claim {claimable['id']}",
                                      f"tick {ticks_per_day * 10}",
                                      f"migrate {settlers}"])
        guard = len(guarded.get("citizens") or [])
        siege = replay(seed, fed + [f"claim {claimable['id']}",
                                    f"tick {ticks_per_day * 10}",
                                    f"migrate {settlers}", f"watch {guard}",
                                    f"tick {ticks_per_day * 50}"])
    quiet = replay(seed, fed + [f"tick {ticks_per_day * 60}"])

    def strongest(state):
        return max((region["garrison"] for region in state.get("world", {}).get("regions", [])),
                   default=0)

    def pressure(state):
        return state.get("pressure") or {}

    return [
        {
            "label": "Expansion erzeugt Druck",
            "ok": bool(claimed) and (claimed.get("events") or [{}])[0].get("status") == 0
            and pressure(claimed).get("claims") == 1
            and pressure(claimed).get("expansion", 0) >= 1,
            "detail": f"Stufe {pressure(claimed).get('expansion')} bei Garnison "
                      f"{pressure(claimed).get('threat')} gegen Verteidigung "
                      f"{pressure(claimed).get('defense')}",
        },
        {
            "label": "Stagnation eskaliert mit den Tagen",
            "ok": pressure(idle_days).get("stagnation") == 3
            and pressure(idle_days).get("idle") == 9,
            "detail": f"Stufe {pressure(idle_days).get('stagnation')} nach "
                      f"{pressure(idle_days).get('idle')} Tagen ohne Region",
        },
        {
            "label": "Zurückbleiben lässt Nachbarn aufrüsten",
            "ok": strongest(rearmed) > strongest(base),
            "detail": f"stärkste Garnison {strongest(base)} vorher, {strongest(rearmed)} nach sechs Tagen",
        },
        {
            "label": "Vorrat leer und Tod beenden nichts",
            "ok": starving.get("status") == "playing"
            and int(starving.get("day", 0)) >= 2
            and (starving.get("provisions") or {}).get("deaths", 0) >= 1,
            "detail": f"{starving.get('status')} am Tag {starving.get('day', 0)}, "
                      f"{(starving.get('provisions') or {}).get('deaths', 0)} tot",
        },
        {
            "label": "Ohne Expansion wird niemand erobert",
            "ok": quiet.get("status") == "playing",
            "detail": f"Status {quiet.get('status')} nach 60 Tagen ohne Anspruch",
        },
        {
            "label": "Besatzung ist kein Spielende",
            "ok": siege.get("status") == "conquered"
            and siege.get("gameOver") is False
            and 2 <= int((siege.get("conquest") or {}).get("by", 0) or 0) <= 4,
            "detail": f"Status {siege.get('status')}, Macht {(siege.get('conquest') or {}).get('by')}, "
                      f"{len(siege.get('citizens') or [])} Bürger, gameOver {siege.get('gameOver')}",
        },
    ]
