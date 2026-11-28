"""Randprüfungen zu Arbeit am Ort, Rezept, Auswahl und Bau.

Jede Zahl kommt aus dem Kern; die Datei liest nur Snapshots. Eigene Datei, damit
`checks.py` lesbar bleibt.
"""
from __future__ import annotations


def lot(state: dict, site_id: int, resource: str) -> int:
    """Bestand einer Stätte aus dem Snapshot, ohne eigene Rechnung."""
    for site in state.get("sites", []):
        if site.get("id") == site_id:
            return (site.get("lots") or {}).get(resource, 0)
    return 0


def work_cases(seed, base, *, replay, run_script, seed_script, ticks_per_day,
               store_id, tree_id, fire_id, recipe_id, axe_resource, store_type,
               tree_type, branch_resource, boundary):
    """Arbeit, Rezept, Auswahl und Bau: dieselben Befehle wie im Spiel."""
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
    # Der Rand steht in `content/sites.json`? Nein: er kommt aus dem Kern.
    edge_col = int(base["region"]["cols"]) - 2
    edge_row = int(base["region"]["rows"]) - 2
    edge = replay(seed, [f"build 1 1 {edge_col} {edge_row}"])
    budget = int(base["store"].get("branch") or 0)
    # Vorrat aufbrauchen, dann bauen: das Material entscheidet, nicht das Gelände.
    spent = replay(seed, [f"consume {store_id} {branch_resource} {budget}", "build 1 0 20 20"])
    build_save, build_problem = run_script(
        seed_script(seed) + ["build 1 0 20 20", "build 2 2 24 20", "savecheck"]
    )
    build_save = next((item for item in build_save if "equal" in item), {})

    return [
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
            "detail": f"Acker bei Spalte {edge_col}: Status {(edge['events'] or [{}])[0].get('status')}",
        },
        {
            "label": "Ohne Material wächst kein Raum",
            "ok": (spent["events"] or [{}, {}])[-1].get("status") == -6
            and not spent.get("rooms"),
            "detail": f"ohne Zweige im Lager: Status {(spent['events'] or [{}])[-1].get('status')}, kein Raum",
        },
        {
            "label": "Gebaute Räume überleben Save und Load",
            "ok": bool(build_save.get("equal")) and bool(build_save.get("size")),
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
    ]
