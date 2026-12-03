#!/usr/bin/env python3
"""M3.4 headless: S5 (Hunger/Essen/Ruhen) und S6 (Holz/Stein/Eisen).

Es gibt keinen Fenster- oder GPU-Pfad in dieser Prüfung. Der echte Kern läuft
über `simcore_cli`; jede Ressource entsteht aus Startbestand, Arbeit oder einem
Rezept mit geprüften Materialposten. Die Belege sind JSON-Zustände, keine
gerenderten Bilder. S1–S3 und ihre PNGs bleiben unberührt.
"""
from __future__ import annotations

import argparse
import json
import sys

from m34_runner import (
    BUSH, CITIZEN_IDS, FOOD, OUT, SEED, STONE, STORE, TREE,
    begin, citizen, lots, pool, release_recipe, require, run_until, store, trim,
)

import m34_content as m34  # noqa: E402
import server_config as sc  # noqa: E402


def run_s5() -> dict:
    cli = begin()
    try:
        start = cli.state()
        start_hash = cli.hash()
        require(start["tick"] == 0, "S5: Start nicht Tick 0")
        require(len(start["citizens"]) == 5, "S5: nicht fünf Personen")
        require(store(start, FOOD) == 42000, "S5: Startnahrung")

        cli.tick(10)
        early = cli.state()
        fifth = citizen(early, 5)
        require(fifth["action"] == 4, f"S5: Person 5 ruht nicht: {fifth}")
        require(fifth["rest"] > 300, "S5: Ruhe steigt nicht")

        cli.tick(80)
        hungry = cli.state()
        actions = [c["action"] for c in hungry["citizens"]]
        require(any(a in (1, 2) for a in actions),
                f"S5: niemand geht zum Essen: {actions}")
        require(hungry["provisions"]["fed"] > 0, "S5: keine Mahlzeit gebucht")
        require(store(hungry, FOOD) < 42000, "S5: Nahrung sinkt nicht")

        cli.tick(10)
        fed = cli.state()
        require(fed["day"] == 0, "S5: Tageswechsel unerwartet")
        require(fed["provisions"]["fed"] == 4375,
                f"S5: gefüttert {fed['provisions']['fed']} statt 4375")
        require(store(fed, FOOD) == 37625,
                f"S5: Lager {store(fed, FOOD)} statt 37625")
        require(all(c["hunger"] < 700 for c in fed["citizens"]),
                "S5: eine Mahlzeit blieb aus")
        fed_hash = cli.hash()
        require(fed_hash != start_hash, "S5: Zustand unverändert")
        return {
            "sequence": "S5",
            "seed": SEED,
            "startHash": start_hash,
            "hash": fed_hash,
            "start": trim(start),
            "ruhe": trim(early),
            "essen": trim(hungry),
            "gesaettigt": trim(fed),
        }
    finally:
        cli.close()


def run_s6() -> dict:
    cli = begin()
    try:
        start = cli.state()
        start_hash = cli.hash()
        require(lots(start, TREE)[0] == 24000, "S6: Startvorrat am Baum")
        recipes = {recipe["contentId"]: recipe for recipe in m34.M34_RECIPES}
        pick = recipes["stone_pick"]
        anvil = recipes["anvil"]
        charcoal = recipes["charcoal"]
        bar = recipes["iron_bar"]
        flint = recipes["hand_gather_flint"]
        shaft = next(recipe for recipe in sc.RECIPES
                     if recipe["contentId"] == "timbered_shaft")

        # Nahrung zuerst durch echte Arbeit am Busch: kein Startgeschenk.
        for citizen_id in CITIZEN_IDS:
            cli.command(f"work {citizen_id} {BUSH}")
        cli.tick(1000)
        fed_store = cli.state()
        require(store(fed_store, FOOD) == 86125,
                "S6: Buscharbeit liefert nicht 86.125 Beeren")

        # Rohstoffe wirklich sammeln: Ast und Stein von ihren Stätten tragen,
        # Feuerstein über das Rezept am Stein. Kein Startgeschenk.
        cli.command(f"work 1 {TREE}")
        cli.command(f"work 2 {STONE}")
        cli.command(f"craft 3 {flint['id']}")
        gathered = run_until(
            cli,
            lambda s: (store(s, 0) >= 2000 and store(s, 2) >= 6000
                       and store(s, 3) >= 1000),
            "S6: Rohstoffe sammeln", step=5, max_ticks=500,
        )
        require(store(gathered, 0) >= 2000, "S6: zu wenig Äste")
        require(store(gathered, 2) >= 6000, "S6: zu wenig Stein")
        require(store(gathered, 3) >= 1000, "S6: zu wenig Feuerstein")

        # Herstellen: Spitzhacke, Amboss, zwei Holzstämme.
        cli.command(f"craft 1 {pick['id']}")
        cli.command(f"craft 2 {anvil['id']}")
        cli.command(f"craft 3 10")
        made = run_until(
            cli,
            lambda s: (store(s, pick["output"]) >= 1000
                       and store(s, anvil["output"]) >= 1000
                       and store(s, 1) >= 2000),
            "S6: Hacke/Amboss/Holz", step=5, max_ticks=400,
        )
        require(store(made, 0) == store(gathered, 0) - 2000,
                "S6: Astverbrauch Hacke+Amboss+Holz")
        require(lots(made, TREE)[0] == lots(gathered, TREE)[0] - 2000,
                "S6: Astverbrauch am Baum")
        require(store(made, 2) == store(gathered, 2) - 6000,
                "S6: Steinverbrauch Hacke+Amboss")
        require(store(made, 3) == store(gathered, 3) - 1000,
                "S6: Feuersteinverbrauch")

        # Holzkohle aus zwei Holzstämmen.
        release_recipe(cli, 1)
        cli.command(f"craft 1 {charcoal['id']}")
        coal_state = run_until(
            cli, lambda s: store(s, charcoal["output"]) >= 1000,
            "S6: Holzkohle", step=5, max_ticks=300,
        )
        require(store(coal_state, 1) == 0, "S6: Holz nicht verbraucht")

        # Erz mit der gebauten Spitzhacke hauen: zwei Erze für einen Barren.
        release_recipe(cli, 3)
        cli.command(f"craft 3 12")
        ore_state = run_until(
            cli, lambda s: store(s, 7) >= 2000,
            "S6: Eisenerz", step=5, max_ticks=300,
        )
        require(store(ore_state, 15) >= 1000, "S6: Spitzhacke fehlt")

        # Barren an der Schmiede: Erz, Holzkohle und Amboss. Die Erzgräber
        # ruhen, sonst wächst der Vorrat während der Buchung weiter.
        release_recipe(cli, 1)
        release_recipe(cli, 3)
        cli.command(f"craft 1 {bar['id']}")
        bar_state = run_until(
            cli, lambda s: store(s, bar["output"]) >= 1000,
            "S6: Eisenbarren", step=5, max_ticks=300,
        )
        require(store(bar_state, 7) == 0, "S6: Erz nicht verbraucht")
        require(store(bar_state, 8) == 0, "S6: Holzkohle nicht verbraucht")
        require(store(bar_state, 17) >= 1000, "S6: Amboss fehlt")
        require(store(bar_state, 9) >= 1000, "S6: kein Eisenbarren")

        # Wissen: drei Extraktionsarbeiter, zwei Nahrungsarbeiter. Kein Pool
        # wird gesetzt; er wächst nur aus Arbeit.
        cli.command(f"craft 1 10")
        release_recipe(cli, 2)
        cli.command(f"craft 2 12")
        release_recipe(cli, 3)
        cli.command(f"craft 3 12")
        cli.command(f"work 4 {BUSH}")
        cli.command(f"work 5 {BUSH}")
        require(pool(bar_state, 3) >= 0, "S6: Wissen negativ")

        discovery_state = bar_state
        for _ in range(40):
            if (pool(discovery_state, 3) >= 8000
                    and store(discovery_state, 1) >= 6000
                    and discovery_state["knowledge"]["known"] > 0):
                break
            cli.tick(100)
            discovery_state = cli.state()
        require(lots(discovery_state, TREE)[0] == 0,
                "S6: Baum am Ende nicht leer")
        require(pool(discovery_state, 3) >= 8000,
                f"S6: Extraktionspool {pool(discovery_state, 3)} unter 8000")
        require(store(discovery_state, 1) >= 6000,
                "S6: kein Holz für den Tageswurf")
        for _ in range(12):
            if discovery_state["knowledge"]["known"] > 0:
                break
            cli.tick(144)
            discovery_state = cli.state()
        require(discovery_state["knowledge"]["known"] > 0,
                "S6: keine Erkenntnis nach zwölf Tagen")

        unlocked = next((r for r in discovery_state["recipes"]
                         if r["id"] == shaft["id"]), None)
        require(unlocked is not None and unlocked["unlocked"] == 1,
                "S6: Verzimmerter Schacht nicht freigeschaltet")
        knowledge = cli.knowledge()

        # Freigeschaltetes Rezept wirklich benutzen: sechs Holz zu zwei Erz.
        # Die Erzgräber ruhen, damit die Buchung eindeutig bleibt.
        release_recipe(cli, 2)
        release_recipe(cli, 3)
        cli.command(f"work 2 {BUSH}")
        cli.command(f"work 3 {BUSH}")
        wood_before = store(discovery_state, 1)
        ore_before = store(discovery_state, 7)
        cli.command(f"craft 1 {shaft['id']}")
        shaft_state = run_until(
            cli, lambda s: store(s, 7) >= ore_before + 2000,
            "S6: Verzimmerter Schacht", step=5, max_ticks=300,
        )
        require(store(shaft_state, 1) == wood_before - 6000,
                "S6: Schacht hat kein Holz verbraucht")
        return {
            "sequence": "S6",
            "seed": SEED,
            "startHash": start_hash,
            "hash": cli.hash(),
            "start": trim(start),
            "nahrung": trim(fed_store),
            "rohstoffe": trim(gathered),
            "hackeAmbossHolz": trim(made),
            "holzkohle": trim(coal_state),
            "erz": trim(ore_state),
            "barren": trim(bar_state),
            "wissen": trim(discovery_state),
            "schacht": trim(shaft_state),
            "knowledge": knowledge,
        }
    finally:
        cli.close()


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--repeat", action="store_true",
                        help="beide Läufe wiederholen und Bytegleichheit prüfen")
    args = parser.parse_args()
    OUT.mkdir(parents=True, exist_ok=True)
    s5 = run_s5()
    s6 = run_s6()
    paths = {
        "S5": OUT / "m34-s5-headless.json",
        "S6": OUT / "m34-s6-headless.json",
    }
    for name, data in (("S5", s5), ("S6", s6)):
                # Einzeilig: der Beleg bleibt vollständig, die Hotzone zählt eine
        # nichtleere Zeile je Datei. Gelesen wird er mit json.load.
        paths[name].write_text(json.dumps(data, ensure_ascii=False,
                                             sort_keys=True,
                                             separators=(",", ":")) + "\n",
                                encoding="utf-8")
        print(f"{name}: tick={data['schacht']['tick'] if name == 'S6' else data['gesaettigt']['tick']} "
              f"hash={data['hash']}")
    if args.repeat:
        s5b = run_s5()
        s6b = run_s6()
        for name, first, second in (("S5", s5, s5b), ("S6", s6, s6b)):
            if json.dumps(first, sort_keys=True) != json.dumps(second, sort_keys=True):
                raise AssertionError(f"{name}: Wiederholung nicht byte-identisch")
        print("Wiederholung: byte-identisch")
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except Exception as exc:
        import traceback
        print(f"BLOCK: {exc}", file=sys.stderr)
        traceback.print_exc()
        raise SystemExit(1)
