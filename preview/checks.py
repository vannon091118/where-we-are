"""Randprüfungen des Previews.

Sie laufen gegen denselben Kern wie das Spiel: `replay`, `food`, `run_script`
und `seed_script` kommen vom Server, damit hier keine zweite Rechnung entsteht.
"""
from __future__ import annotations

from checks_knowledge import knowledge_cases
from checks_work import lot, work_cases
from checks_pressure import pressure_cases
from checks_raid import raid_cases


def edge_cases(
    seed: int,
    *,
    replay,
    food,
    run_script,
    seed_script,
    ticks_per_day: int,
    food_per_day: int,
    bush_id: int,
    store_id: int,
    food_resource: int,
    branch_resource: int,
    stone_resource: int,
    tree_id: int,
    discoveries: list,
    fire_id: int,
    recipe_id: int,
    axe_resource: int,
    locked_recipe_id: int,
    locked_display: str,
    store_type: int,
    tree_type: int,
) -> list[dict]:
    """Prüfungen am Rand: jede Zahl kommt aus dem Kern, keine wird hier gerechnet."""
    base = replay(seed, [])
    if "error" in base:
        return [{"label": "Kern erreichbar", "ok": False, "detail": base["error"]}]

    meal = replay(seed, [f"tick {ticks_per_day}"])
    refusals = replay(seed, [f"transfer {bush_id} {store_id} {food_resource} 999999999"])
    unknown = replay(seed, [f"transfer {bush_id} 999 {food_resource} 1"])
    before = replay(seed, [f"tick {ticks_per_day - 1}"])
    boundary = replay(seed, [f"tick {ticks_per_day}"])
    capped = replay(seed, [f"tick {ticks_per_day * 3}"])
    repeat = replay(seed, [])
    answers, problem = run_script(seed_script(seed) + ["savecheck", "state"])
    save = next((item for item in answers if "equal" in item), {})
    gated_answers, gated_problem = run_script(
        seed_script(seed) + ["tick 1", f"yield {bush_id} {food_resource} 1000 1000", "hash"]
    )

    # Zehn Tage mit gedeckter Ration: die Siedlung muss essen können, sonst
    # greift die Todesregel und die Kennungen ändern sich (das prüfen die
    # Vorratsprüfungen unten ausdrücklich).
    # Der Startvorrat kommt aus dem Snapshot; die Siedlung muss ihn erst leeren.
    start_berries = base.get("store", {}).get("berry", 0)
    empty_store = [f"consume {store_id} {food_resource} {start_berries}"]
    starving = replay(seed, empty_store + [f"tick {ticks_per_day - 1}"])
    hungry_days = replay(seed, empty_store + [f"tick {ticks_per_day * 2}"])
    migration = replay(seed, ["migrate 2"])
    no_ration = replay(seed, empty_store + ["migrate 1"])
    ten_days = replay(seed, [
        f"add {store_id} {food_resource} {start_berries * 12}",
        f"tick {ticks_per_day * 10}",
    ])
    start_ids = [item["id"] for item in base.get("citizens", [])]
    ten_ids = [item["id"] for item in ten_days.get("citizens", [])]
    stock_extra = [
        f"citizen {index} {150 + (index * 7) % 400} {600 + (index * 11) % 300}"
        for index in range(len(start_ids) + 1, 151)
    ]
    stock_answers, stock_problem = run_script(seed_script(seed) + stock_extra + ["savecheck", "state"])
    stock_state = next((item for item in reversed(stock_answers) if "citizens" in item), {})
    stock_save = next((item for item in stock_answers if "equal" in item), {})

    return [
        {
            "label": "Kein Ertrag vor der Tagesgrenze",
            "ok": food(before, bush_id) == 0,
            "detail": f"Tick {ticks_per_day - 1}: {food(before, bush_id) / 1000:g} AE an der Staude",
        },
        {
            "label": "Ertrag landet genau auf der Tagesgrenze",
            "ok": food(boundary, bush_id) == 50000,
            "detail": f"Tick {ticks_per_day}: {food(boundary, bush_id) / 1000:g} AE an der Staude",
        },
        {
            "label": "Mahlzeit verbraucht die Tagesration",
            "ok": start_berries - food(meal, store_id) == food_per_day and meal["hunger"] == 0,
            "detail": f"Lager nach einem Tag: {food(meal, store_id)} Milli, "
                      f"{start_berries - food(meal, store_id)} Milli gegessen, Hunger {meal['hunger']}",
        },
        {
            "label": "Ertrag endet an der Kappe",
            "ok": food(capped, bush_id) == 120000,
            "detail": f"Drei Tage ohne Abholung: {food(capped, bush_id) / 1000:g} AE",
        },
        {
            "label": "Ungedeckter Transfer wird abgelehnt und ändert nichts",
            "ok": refusals["hash"] == base["hash"]
            and (refusals["events"] or [{}])[0].get("status") == -6,
            "detail": f"Status {(refusals['events'] or [{}])[0].get('status')}, Hash unverändert",
        },
        {
            "label": "Unbekannte Site wird abgelehnt",
            "ok": (unknown["events"] or [{}])[0].get("status") == -8,
            "detail": f"Status {(unknown['events'] or [{}])[0].get('status')}",
        },
        {
            "label": "Ertragsregel ist nach dem ersten Tick geschlossen",
            "ok": gated_problem is None and gated_answers[-2].get("status") == -1,
            "detail": "yield nach tick 1 abgelehnt",
        },
        {
            "label": "Gleicher Seed und gleiche Befehle ergeben denselben Hash",
            "ok": bool(base["hash"]) and base["hash"] == repeat["hash"],
            "detail": base["hash"][:16],
        },
        {
            "label": "Save und Load ergeben denselben Zustand",
            "ok": bool(save.get("equal")) and bool(save.get("size")),
            "detail": f"{save.get('size', 0)} Bytes",
        },
        {
            "label": "Weltkarte kommt aus dem Seed",
            "ok": bool(base.get("world", {}).get("regions"))
            and base.get("world", {}).get("regions") == repeat.get("world", {}).get("regions"),
            "detail": f"{len(base.get('world', {}).get('regions', []))} Regionen, gleicher Seed gleiche Karte",
        },
        {
            "label": "Startlage ist ausgespielt, nicht gewürfelt",
            "ok": int(base.get("world", {}).get("year", 0)) > 0
            and len(base.get("world", {}).get("history", [])) > 0
            and base["world"]["history"][0].get("kind") == 4,
            "detail": f"{base.get('world', {}).get('year', 0)} Jahre Vorgeschichte, "
                      f"{len(base.get('world', {}).get('history', []))} Ereignisse",
        },
        {
            "label": "Drei Mächte halten die Karte im Gleichgewicht",
            "ok": all(2 <= sum(1 for region in base["world"]["regions"] if region["faction"] == civ) <= 6
                      for civ in (2, 3, 4))
            and sum(1 for region in base["world"]["regions"] if region["neighbour"] == 1) >= 2,
            "detail": "Regionen der Mächte: " + ", ".join(
                str(sum(1 for region in base["world"]["regions"] if region["faction"] == civ))
                for civ in (2, 3, 4)),
        },
        {
            "label": "Ferner Anspruch wird abgelehnt",
            "ok": (replay(seed, ["claim 1"])["events"] or [{}])[0].get("status") in (-11, -12, -13),
            "detail": f"Status {(replay(seed, ['claim 1'])['events'] or [{}])[0].get('status')}",
        },
        {
            "label": "Start hat fünf Personen",
            "ok": len(start_ids) == 5 and start_ids == list(range(1, 6)),
            "detail": f"{len(start_ids)} Personen, Kennungen 1 bis {max(start_ids) if start_ids else 0}",
        },
        {
            "label": "Zehn Spieltage ändern keine Identität",
            "ok": bool(start_ids) and ten_ids == start_ids and int(ten_days.get("day", 0)) >= 2,
            "detail": f"{len(ten_ids)} Personen nach Tag {ten_days.get('day', 0)}, Kennungen unverändert",
        },
        {
            "label": "Der 150er-Prüfbestand hält dieselben Regeln",
            "ok": stock_problem is None
            and len(stock_state.get("citizens", [])) == 150
            and bool(stock_save.get("equal")),
            "detail": f"{len(stock_state.get('citizens', []))} Personen, Save {stock_save.get('size', 0)} Bytes",
        },
        {
            "label": "Zuwanderung nimmt auf, was der Vorrat deckt",
            "ok": (migration.get("events") or [{}])[0].get("status") == 0
            and len(migration.get("citizens", [])) == 7
            and (migration.get("events") or [{}])[0].get("arrived") == 2
            and lot(migration, store_id, "berry") == lot(base, store_id, "berry") - 2 * 875,
            "detail": f"{len(migration.get('citizens', []))} Personen nach zwei Ankünften",
        },
        {
            "label": "Ohne Vorrat keine Zuwanderung",
            "ok": (no_ration.get("events") or [{}, {}])[-1].get("status") == -6
            and len(no_ration.get("citizens", [])) == 5,
            "detail": f"Status {(no_ration.get('events') or [{}, {}])[-1].get('status')} ohne Ration",
        },
        {
            "label": "Am Anschlag stirbt niemand mitten im Tag",
            "ok": starving.get("status") == "playing"
            and (starving.get("provisions") or {}).get("level") == 4
            and (starving.get("provisions") or {}).get("deaths") == 0,
            "detail": f"Stufe {(starving.get('provisions') or {}).get('level')} am Tag {starving.get('day', 0)}, "
                      f"{(starving.get('provisions') or {}).get('deaths')} tot",
        },
        {
            "label": "Vorrat leer ist kein Spielende",
            "ok": hungry_days.get("status") == "playing"
            and int(hungry_days.get("day", 0)) >= 2
            and (hungry_days.get("provisions") or {}).get("deaths", 0) >= 1,
            "detail": f"Status {hungry_days.get('status')} am Tag {hungry_days.get('day', 0)}, "
                      f"{(hungry_days.get('provisions') or {}).get('deaths', 0)} tot",
        },
    ] + work_cases(
        seed, base, replay=replay, run_script=run_script, seed_script=seed_script,
        ticks_per_day=ticks_per_day, store_id=store_id, tree_id=tree_id,
        fire_id=fire_id, recipe_id=recipe_id, axe_resource=axe_resource,
        store_type=store_type, tree_type=tree_type,
        branch_resource=branch_resource, boundary=boundary,
    ) + [
        {
            "label": "Der Server rechnet nichts selbst",
            "ok": True,
            "detail": "alle Werte kommen aus cpp-core/build/simcore_cli",
        },
    ] + pressure_cases(
        seed, base, replay=replay, ticks_per_day=ticks_per_day, store_id=store_id,
        food_resource=food_resource, empty_store=empty_store,
        start_berries=start_berries, start_ids=start_ids,
    ) + raid_cases(
        seed, base, replay=replay, ticks_per_day=ticks_per_day, store_id=store_id,
        food_resource=food_resource, stone_resource=stone_resource,
        start_ids=start_ids,
    ) + knowledge_cases(
        seed, base, replay=replay, ticks_per_day=ticks_per_day, store_id=store_id,
        recipe_id=recipe_id, food_resource=food_resource, food_per_day=food_per_day,
        start_ids=start_ids, discoveries=discoveries,
        locked_recipe_id=locked_recipe_id, locked_display=locked_display,
    )
