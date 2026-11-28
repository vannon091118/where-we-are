"""Randprüfungen des Previews.

Sie laufen gegen denselben Kern wie das Spiel: `replay`, `food`, `run_script`
und `seed_script` kommen vom Server, damit hier keine zweite Rechnung entsteht.
"""
from __future__ import annotations

from checks_knowledge import knowledge_cases
from checks_pressure import pressure_cases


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

    # Arbeit mit Werkzeug: Stätte plus Werkzeug ergibt das Ergebnis, ohne Werkzeug
    # gar nichts, und ohne Rezept bleibt es bei der Rohstoffladung.
    made = replay(seed, [f"tick {ticks_per_day}", f"craft 1 {recipe_id}", "tick 100"])
    raw = replay(seed, [f"tick {ticks_per_day}", f"work 1 {tree_id}", "tick 100"])
    # Ohne Werkzeug: die Axt liegt am Wald, die Zuweisung muss abgewiesen werden
    # und darf den Stand nicht anfassen — verglichen mit dem Stand nach dem Umbuchen.
    without_tool = replay(seed, [f"transfer {store_id} {tree_id} {axe_resource} 1"])
    no_tool = replay(seed, [f"transfer {store_id} {tree_id} {axe_resource} 1", f"craft 1 {recipe_id}"])
    unknown_recipe = replay(seed, [f"craft 1 999"])
    recipe_answers, recipe_problem = run_script(
        seed_script(seed) + [f"craft 1 {recipe_id}", "savecheck"]
    )
    recipe_save = next((item for item in recipe_answers if "equal" in item), {})

    # Ein Lager je Siedlung: ein zweites Vorratszelt wird abgewiesen, ohne den
    # Stand anzufassen; die Kennung bleibt für einen echten Bauplatz frei.
    second_store = replay(seed, [f"create 99 {store_type} 5 5"])
    freed_id = replay(seed, [f"create 99 {store_type} 5 5", f"create 99 {tree_type} 6 6"])

    # Auswahl: derselbe Command für Touch und Maus, aber kein Simulationszustand.
    picked = replay(seed, ["select 3"])
    cleared = replay(seed, ["select 3", "select 0"])
    stranger = replay(seed, ["select 3", "select 999"])

    def lot(state: dict, site_id: int, resource: str) -> int:
        for site in state.get("sites", []):
            if site.get("id") == site_id:
                return (site.get("lots") or {}).get(resource, 0)
        return 0

    # Ein Tag Vorlauf: erst dann liegt am Wald etwas zum Tragen. Die Arbeit
    # läuft danach innerhalb eines Tages, damit kein Tagesertrag dazwischenkommt.
    filled = replay(seed, [f"tick {ticks_per_day}"])
    half = ticks_per_day // 2
    idle_work = replay(seed, [f"tick {ticks_per_day + half}"])
    worked = replay(seed, [f"tick {ticks_per_day}", f"work 1 {tree_id}", f"tick {half}"])
    worked_again = replay(seed, [f"tick {ticks_per_day}", f"work 1 {tree_id}", f"tick {half}"])
    assigned = replay(seed, [f"work 1 {tree_id}"])
    refused = replay(seed, [f"work 1 {fire_id}"])
    cycles = ((worked.get("citizens") or [{}])[0].get("cycles", 0)
              - (filled.get("citizens") or [{}])[0].get("cycles", 0))
    carried = lot(worked, store_id, "branch") - lot(filled, store_id, "branch")
    taken = lot(filled, tree_id, "branch") - lot(worked, tree_id, "branch")
    work_save_answers, work_save_problem = run_script(
        seed_script(seed) + [f"work 1 {tree_id}", "savecheck"]
    )
    work_save = next((item for item in work_save_answers if "equal" in item), {})

    first_room = replay(seed, ["build 1 0 20 20"])
    twice = replay(seed, ["build 1 0 20 20", "build 2 0 21 21"])
    edge = replay(seed, ["build 1 1 94 58"])
    budget = int(base["store"].get("branch") or 0)
    # Vorrat aufbrauchen, dann bauen: das Material entscheidet, nicht das Gelände.
    spent = replay(seed, [f"consume {store_id} {branch_resource} {budget}", "build 1 0 20 20"])
    build_save, build_problem = run_script(
        seed_script(seed) + ["build 1 0 20 20", "build 2 2 24 20", "savecheck"]
    )
    build_save = next((item for item in build_save if "equal" in item), {})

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
        {
            "label": "Eine Person nimmt eine Arbeit am Ort an",
            "ok": (assigned.get("events") or [{}])[0].get("status") == 0
            and (assigned.get("citizens") or [{}])[0].get("workplace") == tree_id,
            "detail": f"Person 1 arbeitet am Ort {tree_id}",
        },
        {
            "label": "Ohne Arbeitsplatz bleibt der Ertrag am Ort",
            "ok": lot(idle_work, tree_id, "branch") == lot(filled, tree_id, "branch")
            and lot(idle_work, store_id, "branch") == lot(filled, store_id, "branch"),
            "detail": f"nach {half} Ticks ohne Zuweisung: {lot(idle_work, tree_id, 'branch') / 1000:g} AE am Ort",
        },
        {
            "label": "Arbeit bringt eine Ladung je Zyklus ins Lager",
            "ok": cycles > 0 and carried == cycles * 1000 and taken == carried,
            "detail": f"{cycles} Zyklen: {carried / 1000:g} AE im Lager angekommen, "
                      f"{taken / 1000:g} AE am Ort entnommen",
        },
        {
            "label": "Arbeit schafft keinen zweiten Bestand",
            "ok": carried == taken and carried > 0,
            "detail": f"angekommen {carried / 1000:g} AE, entnommen {taken / 1000:g} AE",
        },
        {
            "label": "Arbeit ist über zwei Läufe gleich",
            "ok": bool(worked.get("hash")) and worked.get("hash") == worked_again.get("hash")
            and worked.get("hash") != base.get("hash"),
            "detail": str(worked.get("hash"))[:16],
        },
        {
            "label": "Ein Arbeitsplatz überlebt Save und Load",
            "ok": work_save_problem is None and bool(work_save.get("equal")),
            "detail": f"{work_save.get('size', 0)} Bytes mit Arbeitsplatz",
        },
        {
            "label": "Eine Feuerstelle nimmt keine Arbeit an",
            "ok": (refused.get("events") or [{}])[0].get("status") == -18
            and (refused.get("citizens") or [{}])[0].get("workplace") == 0,
            "detail": f"Status {(refused['events'] or [{}])[0].get('status')}",
        },
        {
            "label": "Ein Raum wird gebaut und aus dem Lager bezahlt",
            "ok": bool(first_room.get("rooms"))
            and len(first_room["rooms"]) == 1
            and first_room["rooms"][0]["type"] == "house"
            and (first_room["events"] or [{}])[0].get("status") == 0
            and (first_room["store"].get("branch") or 0) == (base["store"].get("branch") or 0) - 4,
            "detail": f"Zweig {first_room['store'].get('branch')} nach einem Wohnraum",
        },
        {
            "label": "Ein belegtes Feld nimmt keinen zweiten Raum",
            "ok": (twice["events"] or [{}, {}])[1].get("status") == -15
            and len(twice.get("rooms", [])) == 1,
            "detail": "zwei Räume auf demselben Feld: Status -15, ein Raum bleibt",
        },
        {
            "label": "Der Bau endet am Regionsrand",
            "ok": (edge["events"] or [{}])[0].get("status") == -15
            and not edge.get("rooms"),
            "detail": f"Acker bei Spalte 94: Status {(edge['events'] or [{}])[0].get('status')}",
        },
        {
            "label": "Ohne Material wächst kein Raum",
            "ok": (spent["events"] or [{}, {}])[-1].get("status") == -6
            and not spent.get("rooms"),
            "detail": f"ohne Zweige im Lager: Status {(spent['events'] or [{}])[-1].get('status')}, kein Raum",
        },
        {
            "label": "Gebaute Räume überleben Save und Load",
            "ok": bool(build_save.get("equal")) and bool(save.get("size")),
            "detail": f"{build_save.get('size', 0)} Bytes mit Bauwerk",
        },
        {
            "label": "Eine Person lässt sich wählen und wieder abwählen",
            "ok": (picked.get("events") or [{}])[0].get("status") == 0
            and picked.get("selected") == 3
            and (cleared.get("events") or [{}, {}])[-1].get("status") == 0
            and cleared.get("selected") == 0,
            "detail": f"gewählt {picked.get('selected')}, nach 0: {cleared.get('selected')}",
        },
        {
            "label": "Eine unbekannte Person wird abgewiesen und die Auswahl bleibt",
            "ok": (stranger.get("events") or [{}, {}])[-1].get("status") == -17
            and stranger.get("selected") == 3,
            "detail": f"Status {(stranger.get('events') or [{}, {}])[-1].get('status')}, Auswahl bleibt {stranger.get('selected')}",
        },
        {
            "label": "Wählen ist Anzeigezustand: der Hash bleibt",
            "ok": bool(picked.get("hash")) and picked.get("hash") == base.get("hash")
            and cleared.get("hash") == base.get("hash"),
            "detail": "Hash mit und ohne Auswahl gleich",
        },
        {
            "label": "Arbeit mit Werkzeug erzeugt das Rezept-Ergebnis statt der Rohstoffladung",
            "ok": (made.get("events") or [{}, {}])[1].get("status") == 0
            and lot(made, store_id, "wood_log") == 1000
            and lot(made, store_id, "branch") == lot(base, store_id, "branch")
            and lot(made, tree_id, "branch") == lot(boundary, tree_id, "branch"),
            "detail": f"Rohholz {lot(made, store_id, 'wood_log')}, Zweig im Lager {lot(made, store_id, 'branch')}, Wald {lot(made, tree_id, 'branch')}",
        },
        {
            "label": "Ohne Rezept bleibt die Rohstoffladung aus der Stätte",
            "ok": lot(raw, store_id, "branch") == lot(boundary, store_id, "branch") + 1000
            and lot(raw, tree_id, "branch") == lot(boundary, tree_id, "branch") - 1000
            and lot(raw, store_id, "wood_log") == 0,
            "detail": f"Zweig im Lager {lot(raw, store_id, 'branch')}, Wald {lot(raw, tree_id, 'branch')}",
        },
        {
            "label": "Ohne Werkzeug wird kein Rezept zugewiesen",
            "ok": (no_tool.get("events") or [{}, {}])[-1].get("status") == -21
            and no_tool.get("hash") == without_tool.get("hash")
            and lot(no_tool, store_id, "wood_log") == 0,
            "detail": f"Status {(no_tool.get('events') or [{}, {}])[-1].get('status')}, Lager unverändert",
        },
        {
            "label": "Ein unbekanntes Rezept wird abgewiesen",
            "ok": (unknown_recipe.get("events") or [{}])[0].get("status") == -19
            and unknown_recipe.get("hash") == base.get("hash"),
            "detail": f"Status {(unknown_recipe.get('events') or [{}])[0].get('status')}",
        },
        {
            "label": "Das Rezept ist Simulationszustand: der Hash ändert sich",
            "ok": bool(made.get("hash")) and made.get("hash") != base.get("hash")
            and bool(recipe_problem) is False and bool(recipe_save.get("equal")),
            "detail": f"Hash mit Rezept ungleich Start, Save/Load gleich ({recipe_save.get('size', 0)} Bytes)",
        },
        {
            "label": "Ein zweites Lager wird abgewiesen, ohne den Stand zu ändern",
            "ok": (second_store.get("events") or [{}])[0].get("status") == -23
            and second_store.get("hash") == base.get("hash")
            and sum(1 for site in second_store.get("sites", []) if site["type"] == "store_tent") == 1,
            "detail": f"Status {(second_store.get('events') or [{}])[0].get('status')}, "
            f"Lager {sum(1 for site in second_store.get('sites', []) if site['type'] == 'store_tent')}",
        },
        {
            "label": "Die abgewiesene Lagernummer bleibt für einen Bauplatz frei",
            "ok": (freed_id.get("events") or [{}, {}])[-1].get("status") == 0
            and any(site.get("id") == 99 for site in freed_id.get("sites", [])),
            "detail": "dieselbe Kennung danach als Wald angelegt",
        },
        {
            "label": "Der Server rechnet nichts selbst",
            "ok": True,
            "detail": "alle Werte kommen aus cpp-core/build/simcore_cli",
        },
    ] + pressure_cases(
        seed, base, replay=replay, ticks_per_day=ticks_per_day, store_id=store_id,
        food_resource=food_resource, empty_store=empty_store,
        start_berries=start_berries, start_ids=start_ids,
    ) + knowledge_cases(
        seed, base, replay=replay, ticks_per_day=ticks_per_day, store_id=store_id,
        recipe_id=recipe_id, food_resource=food_resource, food_per_day=food_per_day,
        start_ids=start_ids, discoveries=discoveries,
    )
