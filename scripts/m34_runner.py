#!/usr/bin/env python3
"""Gemeinsamer CLI-Runner und Zustandshelfer für die M3.4-Prüfung.

Der Runner startet `simcore_cli`, baut die M3.4-Welt aus `content/` und liest
die Zustände. Er enthält keine eigene Spielregel; S5/S6 und die Erwartungen
stehen in `verify_m34.py`.
"""
from __future__ import annotations

import argparse
import json
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "preview"))
sys.path.insert(0, str(ROOT / "scripts"))

import server_config as sc  # noqa: E402
import m34_content as m34  # noqa: E402

CLI = ROOT / "cpp-core" / "build" / ("simcore_cli.exe" if sys.platform == "win32"
                                     else "simcore_cli")
OUT = ROOT / "docs" / "09-planning" / "bilder"
SEED = 20261128
FOOD = int(sc.FOOD_RESOURCE)
BUSH = next(site["id"] for site in sc.SITES if site["type"] == "bush")
STONE = next(site["id"] for site in sc.SITES if site["type"] == "stone_scatter")
ORE = next(site["id"] for site in sc.SITES if site["type"] == "ore_node")
TREE = next(site["id"] for site in sc.SITES if site["type"] == "tree")
STORE = next(site["id"] for site in sc.SITES if site["type"] == "store_tent")

CITIZEN_IDS = [1, 2, 3, 4, 5]


class Cli:
    def __init__(self) -> None:
        if not CLI.exists():
            raise RuntimeError(f"CLI fehlt: {CLI}")
        self.process = subprocess.Popen(
            [str(CLI)], stdin=subprocess.PIPE, stdout=subprocess.PIPE,
            stderr=subprocess.PIPE, text=True, bufsize=1, encoding="utf-8",
        )

    def close(self) -> None:
        if self.process.poll() is None:
            assert self.process.stdin is not None
            self.process.stdin.write("quit\n")
            self.process.stdin.flush()
            try:
                self.process.wait(timeout=5)
            except subprocess.TimeoutExpired:
                self.process.kill()
        if self.process.returncode not in (0, None):
            raise RuntimeError(f"CLI Exit {self.process.returncode}: "
                               f"{self.process.stderr.read()}")

    def _line(self, command: str) -> dict:
        assert self.process.stdin is not None
        assert self.process.stdout is not None
        self.process.stdin.write(command + "\n")
        self.process.stdin.flush()
        line = self.process.stdout.readline()
        if not line:
            error = self.process.stderr.read() if self.process.stderr else ""
            raise RuntimeError(f"CLI endet bei {command!r}: {error}")
        try:
            return json.loads(line)
        except ValueError as exc:
            raise RuntimeError(f"CLI-Antwort {command!r}: {line[:200]!r}") from exc

    def command(self, command: str) -> dict:
        result = self._line(command)
        if result.get("status") != 0:
            raise RuntimeError(f"Command {command!r} -> {result}")
        return result

    def tick(self, count: int) -> None:
        self.command(f"tick {count}")

    def state(self) -> dict:
        result = self._line("state")
        if "tick" not in result:
            raise RuntimeError(f"state -> {result}")
        return result

    def knowledge(self) -> dict:
        result = self._line("knowledge")
        if "knowledge" not in result:
            raise RuntimeError(f"knowledge -> {result}")
        return result["knowledge"]

    def hash(self) -> str:
        result = self._line("hash")
        if "hash" not in result:
            raise RuntimeError(f"hash -> {result}")
        return result["hash"]


def setup_lines() -> list[str]:
    dist = sc.START["startDistribution"]
    lines = [
        "init %d %d %d %d %d %d %d %d %d %d" % (
            SEED, int(sc.KERNEL["tickMinutes"]), int(sc.TICKS_PER_DAY),
            int(sc.FOOD_PER_DAY), FOOD, int(sc.NEEDS["rationMilliPerPerson"]),
            int(sc.NEEDS["hungerPerDay"]), int(sc.NEEDS["restPerDay"]),
            int(sc.NEEDS["eatAtHunger"]), int(sc.NEEDS["restAtRest"]),
        )
    ]
    lines.extend(m34.recipe_lines())
    for discovery in sc.DISCOVERIES:
        lines.append("discovery %d %d %d %d %d %d %d" % (
            discovery["id"], discovery["domain"], discovery["threshold"],
            discovery["half"], discovery["requires"], discovery["input"],
            discovery["inputAmount"],
        ))
    for site in sc.SITES:
        lines.append("create %d %d %d %d" % (
            site["id"], sc.SITE_IDS[site["type"]], site["x"], site["y"],
        ))
        for resource, amount in sorted((site.get("stockpile") or {}).items()):
            lines.append("add %d %d %d" % (
                site["id"], sc.RESOURCE_IDS[resource], int(amount),
            ))
        rule = next(rule for rule in sc.SITE_RULES if rule["id"] == site["type"])
        for resource, amount in sorted((rule.get("dailyYield") or {}).items()):
            cap = (rule.get("stockCap") or {}).get(resource, amount)
            lines.append("yield %d %d %d %d" % (
                site["id"], sc.RESOURCE_IDS[resource], int(amount), int(cap),
            ))
    lines.append(m34.forge_site_line())
    for index in range(int(sc.NEEDS["modeledCitizens"])):
        hunger = dist["hungerBase"] + (index * dist["hungerStep"]) % dist["hungerModulo"]
        rest = (dist["lastRest"] if index == int(sc.NEEDS["modeledCitizens"]) - 1
                else dist["restBase"] - (index * dist["restStep"]) % dist["restModulo"])
        lines.append("citizen %d %d %d" % (index + 1, hunger, rest))
    return lines


def begin() -> Cli:
    cli = Cli()
    for line in setup_lines():
        cli.command(line)
    return cli


def lots(state: dict, site: int) -> list[int]:
    for entry in state["sites"]:
        if entry["id"] == site:
            return entry["lots"]
    raise AssertionError(f"Site {site} fehlt")


def store(state: dict, resource: int) -> int:
    return lots(state, STORE)[resource]


def citizen(state: dict, citizen_id: int) -> dict:
    for entry in state["citizens"]:
        if entry["id"] == citizen_id:
            return entry
    raise AssertionError(f"Person {citizen_id} fehlt")


def pool(state: dict, domain: int) -> int:
    return state["knowledge"]["pools"][domain - 1]


def require(condition: bool, message: str) -> None:
    if not condition:
        raise AssertionError(message)


def release_recipe(cli: Cli, citizen_id: int) -> None:
    cli.command(f"craft {citizen_id} 0")


def run_until(cli: Cli, predicate, label: str, step: int = 5,
              max_ticks: int = 1200) -> dict:
    state = cli.state()
    ticks = 0
    while not predicate(state):
        if ticks >= max_ticks:
            raise AssertionError(f"{label}: nach {ticks} Ticks nicht erfüllt")
        cli.tick(step)
        state = cli.state()
        ticks += step
        require(state["provisions"]["citizens"] == 5, f"{label}: Bürgerzahl")
        require(state["status"]["gameOver"] == 0, f"{label}: Spielende")
        require(store(state, FOOD) > 0, f"{label}: Lager ohne Nahrung")
    return state


def trim(state: dict) -> dict:
    return {
        "tick": state["tick"],
        "day": state["day"],
        "provisions": state["provisions"],
        "citizens": state["citizens"],
        "store": lots(state, STORE),
        "knowledge": state["knowledge"],
        "recipes": state["recipes"],
    }
