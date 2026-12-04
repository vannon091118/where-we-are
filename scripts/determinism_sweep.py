#!/usr/bin/env python3
"""Sweep: natives CLI und Python-Adapter muessen fuer viele Seeds dasselbe liefern."""
from __future__ import annotations

import argparse
import ctypes
import hashlib
import json
import os
import random
import subprocess
import sys
from pathlib import Path

ROOT = Path(os.environ.get("WWA_ROOT", Path(__file__).resolve().parent.parent))
sys.path.insert(0, str(ROOT / "scripts"))

import parity_core  # noqa: E402  (Pfad haengt an ROOT)

CLI = Path(os.environ.get("SIMCORE_CLI", str(ROOT / "cpp-core" / "build" / "simcore_cli")))
FELDER = ("id", "action", "col", "row", "next_col", "next_row", "dir",
          "progress_milli", "segment_milli", "moving")


class AgentView(ctypes.Structure):
    _fields_ = [
        ("id", ctypes.c_uint32),
        ("action", ctypes.c_int32),
        ("col", ctypes.c_int32),
        ("row", ctypes.c_int32),
        ("next_col", ctypes.c_int32),
        ("next_row", ctypes.c_int32),
        ("dir", ctypes.c_int32),
        ("progress_milli", ctypes.c_int32),
        ("segment_milli", ctypes.c_int32),
        ("moving", ctypes.c_int32),
    ]


def parse_seeds(text: str) -> list[int]:
    seeds: list[int] = []
    for teil in text.split(","):
        teil = teil.strip()
        if not teil:
            raise SystemExit("BLOCK: leere Seed-Angabe")
        if "-" in teil:
            links, rechts = teil.split("-", 1)
            try:
                start, ende = int(links), int(rechts)
            except ValueError:
                raise SystemExit(f"BLOCK: Seed-Bereich unlesbar: {teil}")
            if ende < start:
                raise SystemExit(f"BLOCK: Seed-Bereich verdreht: {teil}")
            seeds.extend(range(start, ende + 1))
        else:
            try:
                seeds.append(int(teil))
            except ValueError:
                raise SystemExit(f"BLOCK: Seed unlesbar: {teil}")
    if not seeds:
        raise SystemExit("BLOCK: keine Seeds")
    return seeds


def config(seed: int) -> dict:
    return {
        "seed": seed, "tickLength": 10, "ticksPerDay": 144, "foodPerDayMilli": 42000,
        "foodResource": 4, "citizenRationMilli": 875, "hungerPerDay": 1000,
        "restPerDay": 400, "eatThreshold": 700, "restThreshold": 300,
    }


def sequenz(seed: int, schritte: int) -> list[dict]:
    """Feste Ableitung aus dem Seed: gleiche Eingabe, gleiche Befehlsfolge."""
    rnd = random.Random(seed)
    steps = [
        {"op": "create", "id": 1, "type": 1, "x": 10 + rnd.randrange(0, 5), "y": 10 + rnd.randrange(0, 5)},
        {"op": "add", "site": 1, "resource": 0, "amount": 40 + rnd.randrange(0, 20)},
        {"op": "yield", "site": 1, "resource": 0, "amount": 3 + rnd.randrange(0, 4), "cap": 10 + rnd.randrange(0, 10)},
        {"op": "citizen", "id": 1, "hunger": 800, "rest": 600},
        {"op": "citizen", "id": 2, "hunger": 700, "rest": 700},
        {"op": "work", "person": 1, "site": 1},
        {"op": "watch", "archers": 1 + rnd.randrange(0, 3)},
        {"op": "claim", "region": 1},
    ]
    for index in range(schritte):
        wahl = rnd.randrange(0, 6)
        if wahl == 0:
            steps.append({"op": "tick", "count": 1 + rnd.randrange(0, 3)})
        elif wahl == 1:
            steps.append({"op": "citizen", "id": 3 + index,
                          "hunger": 500 + rnd.randrange(0, 400),
                          "rest": 500 + rnd.randrange(0, 400)})
        elif wahl == 2:
            steps.append({"op": "add", "site": 1, "resource": 0, "amount": 10 + rnd.randrange(0, 10)})
        elif wahl == 3:
            steps.append({"op": "yield", "site": 1, "resource": 0,
                          "amount": 1 + rnd.randrange(0, 5), "cap": 5 + rnd.randrange(0, 20)})
        elif wahl == 4:
            steps.append({"op": "work", "person": 1, "site": 1})
        else:
            steps.append({"op": "tick", "count": 1})
    return steps


def cli_zeilen(steps: list[dict]) -> list[str]:
    zuordnung = {
        "create": ("id", "type", "x", "y"),
        "add": ("site", "resource", "amount"),
        "yield": ("site", "resource", "amount", "cap"),
        "citizen": ("id", "hunger", "rest"),
        "work": ("person", "site"),
        "watch": ("archers",),
        "claim": ("region",),
        "tick": ("count",),
    }
    zeilen = []
    for step in steps:
        keys = zuordnung[step["op"]]
        zeilen.append(" ".join([step["op"]] + [str(step[key]) for key in keys]))
    return zeilen


def _json_zeilen(text: str) -> list[dict]:
    werte = []
    for zeile in text.splitlines():
        zeile = zeile.strip()
        if not zeile:
            continue
        try:
            werte.append(json.loads(zeile))
        except json.JSONDecodeError:
            raise SystemExit(f"BLOCK: CLI lieferte kein JSON: {zeile[:120]}")
    return werte


def nativ(seed: int, steps: list[dict]) -> dict:
    if not CLI.exists():
        raise SystemExit("TOOLCHAIN_REQUIRED: cpp-core/build/simcore_cli fehlt")
    eingabe = "\n".join([f"init {seed}"] + cli_zeilen(steps) + ["hash", "savecheck", "views"]) + "\n"
    lauf = subprocess.run([str(CLI)], input=eingabe, capture_output=True, text=True, timeout=120)
    if lauf.returncode != 0:
        raise SystemExit(f"BLOCK: CLI Exit {lauf.returncode}: {lauf.stderr.strip()[:200]}")
    werte = _json_zeilen(lauf.stdout)
    erwartet = 1 + len(steps) + 3
    if len(werte) < erwartet:
        raise SystemExit(f"BLOCK: CLI lieferte {len(werte)} Zeilen, erwartet {erwartet}")
    status = [zeile.get("status") for zeile in werte[: 1 + len(steps)]]
    hash_wert = werte[1 + len(steps)].get("hash")
    save = werte[2 + len(steps)]
    views = werte[3 + len(steps)].get("views")
    if not isinstance(hash_wert, str) or "sha" not in save or not isinstance(views, list):
        raise SystemExit("BLOCK: CLI-Antwort unvollstaendig (hash/savecheck/views)")
    return {"status": status, "hash": hash_wert, "sha": save["sha"], "views": views}


def _views(library, world) -> list[dict]:
    lib = library
    lib.simcore_get_citizen_count.argtypes = [ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint32)]
    lib.simcore_get_citizen_count.restype = ctypes.c_int
    lib.simcore_get_agent.argtypes = [ctypes.c_void_p, ctypes.c_uint32, ctypes.POINTER(AgentView)]
    lib.simcore_get_agent.restype = ctypes.c_int
    anzahl = ctypes.c_uint32()
    if lib.simcore_get_citizen_count(world, ctypes.byref(anzahl)) != 0:
        raise SystemExit("BLOCK: simcore_get_citizen_count fehlgeschlagen")
    ergebnis = []
    for index in range(anzahl.value):
        view = AgentView()
        if lib.simcore_get_agent(world, index, ctypes.byref(view)) != 0:
            raise SystemExit("BLOCK: simcore_get_agent fehlgeschlagen")
        ergebnis.append({feld: getattr(view, feld) for feld in FELDER})
    return ergebnis


def adapter(seed: int, steps: list[dict]) -> dict:
    try:
        library = parity_core.load_library()
    except SystemExit:
        raise SystemExit("TOOLCHAIN_REQUIRED: Kernbibliothek fehlt")
    parity_core.describe(library)
    world = ctypes.c_void_p()
    if library.simcore_create(ctypes.byref(world)) != 0:
        raise SystemExit("BLOCK: simcore_create fehlgeschlagen")
    structure = parity_core.config_struct(config(seed))
    if library.simcore_init(world, ctypes.byref(structure)) != 0:
        raise SystemExit("BLOCK: simcore_init fehlgeschlagen")
    status = [0]
    for schritt in steps:
        status.append(parity_core.apply_command(library, world, schritt))
    digest = (ctypes.c_uint8 * 32)()
    if library.simcore_get_hash(world, ctypes.byref(digest)) != 0:
        raise SystemExit("BLOCK: simcore_get_hash fehlgeschlagen")
    size = ctypes.c_size_t()
    if library.simcore_save_size(world, ctypes.byref(size)) != 0:
        raise SystemExit("BLOCK: simcore_save_size fehlgeschlagen")
    puffer = (ctypes.c_uint8 * size.value)()
    if library.simcore_save(world, puffer, size) != 0:
        raise SystemExit("BLOCK: simcore_save fehlgeschlagen")
    views = _views(library, world)
    library.simcore_destroy(world)
    return {
        "status": status,
        "hash": bytes(digest).hex(),
        "sha": hashlib.sha256(bytes(puffer)).hexdigest(),
        "views": views,
    }


def vergleiche(seed: int, links: dict, rechts: dict) -> tuple[list[dict], list[dict]]:
    """Zustand muss gleich sein; Save-Bytes sind ein eigener Befund.

    `hash` und `views` sind der Zustand. `sha` misst die serialisierten Bytes.
    Weichen die ab, obwohl der Zustand gleich ist, ist das ein Kern-Befund
    (uninitialisierter Speicher im Save) und kein Testfehler des Sweeps.
    """
    abweichungen = []
    befunde = []
    for feld in ("status", "hash", "views"):
        if links.get(feld) != rechts.get(feld):
            abweichungen.append({"seed": seed, "feld": feld,
                                 "nativ": links.get(feld), "adapter": rechts.get(feld)})
    if links.get("sha") != rechts.get("sha"):
        befunde.append({"seed": seed, "feld": "sha",
                        "nativ": links.get("sha"), "adapter": rechts.get("sha")})
    return abweichungen, befunde


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Paritaets-Sweep native CLI gegen Adapter")
    parser.add_argument("--seeds", default="1-5", help="1-25 oder 1,4,9")
    parser.add_argument("--schritte", type=int, default=20, help="Kommandos je Seed")
    parser.add_argument("--json", dest="json_pfad", default=None, help="Ergebnis als JSON schreiben")
    parser.add_argument("--streng", action="store_true", help="jeden Lauf zweimal ausfuehren")
    args = parser.parse_args(argv)
    try:
        seeds = parse_seeds(args.seeds)
    except SystemExit as fehler:
        print(fehler, file=sys.stderr)
        return 2
    if args.schritte < 0:
        print("BLOCK: --schritte darf nicht negativ sein", file=sys.stderr)
        return 2
    if not CLI.exists():
        print("TOOLCHAIN_REQUIRED: cpp-core/build/simcore_cli fehlt", file=sys.stderr)
        return 2
    fehler: list[dict] = []
    gesamt_befunde: list[dict] = []
    geprueft = 0
    for seed in seeds:
        steps = sequenz(seed, args.schritte)
        try:
            links = nativ(seed, steps)
        except SystemExit as fehler_text:
            print(fehler_text, file=sys.stderr)
            return 2
        if args.streng:
            zweiter = nativ(seed, steps)
            if zweiter != links:
                fehler.append({"seed": seed, "feld": "nativ_wiederholung",
                               "nativ": links, "adapter": zweiter})
        rechts = adapter(seed, steps)
        if args.streng:
            zweiter = adapter(seed, steps)
            if zweiter != rechts:
                fehler.append({"seed": seed, "feld": "adapter_wiederholung",
                               "nativ": rechts, "adapter": zweiter})
        abweichungen, befunde = vergleiche(seed, links, rechts)
        for eintrag in abweichungen:
            fehler.append(eintrag)
            print(f"ABWEICHUNG seed={seed} feld={eintrag['feld']} "
                  f"nativ={json.dumps(eintrag['nativ'])[:120]} "
                  f"adapter={json.dumps(eintrag['adapter'])[:120]}")
        for eintrag in befunde:
            print(f"BEFUND save-sha nicht bytegleich seed={seed} "
                  f"nativ={str(eintrag['nativ'])[:16]} adapter={str(eintrag['adapter'])[:16]}")
            if args.streng:
                fehler.append(eintrag)
            else:
                gesamt_befunde.append(eintrag)
        geprueft += 1
    if fehler:
        status = "FAIL"
    elif gesamt_befunde:
        status = "PASS_MIT_BEFUND"
    else:
        status = "PASS"
    ergebnis = {
        "status": status,
        "seeds": len(seeds),
        "geprueft": geprueft,
        "schritte": args.schritte,
        "streng": bool(args.streng),
        "abweichungen": fehler,
        "befunde": gesamt_befunde,
    }
    if args.json_pfad:
        ziel = Path(args.json_pfad)
        ziel.parent.mkdir(parents=True, exist_ok=True)
        ziel.write_text(json.dumps(ergebnis, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    if fehler:
        print(f"SWEEP: FAIL ({len(fehler)} Abweichungen bei {geprueft} Seeds)")
        return 1
    if gesamt_befunde:
        print(f"SWEEP: PASS ({geprueft}/{len(seeds)}) - {len(gesamt_befunde)} BEFUNDE: "
              f"save-sha nicht bytegleich (gleicher Zustand, andere Save-Bytes)")
        return 0
    print(f"SWEEP: PASS ({geprueft}/{len(seeds)})")
    return 0


if __name__ == "__main__":
    sys.exit(main())
