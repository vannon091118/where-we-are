#!/usr/bin/env python3
"""M1-/M2-/M3-Inhalte für den Raylib-Host aus `content/` erzeugen.

Der Generator liest dieselben Daten wie der Preview-Seed und schreibt vier
Ausgaben: `host/generated_content.h` für den C-Host, `host/m1_commands.txt`,
`host/m2_commands.txt` und `host/m3_commands.txt` für `simcore_cli`. Alle
beschreiben dieselbe Startaufstellung; M2 prüft Skalierung/Auswahl, M3 die
UI-Schale mit Arbeit und zwei Spieltagen. Es gibt keine zweiten Zahlen im Host.
"""
from __future__ import annotations

from gen_host_clips import emit_clips, load_clips

import hashlib
import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "preview"))

import server_config as sc  # noqa: E402
import m34_content as m34  # noqa: E402

SEED = 20261128
TICKS = int(sc.TICKS_PER_DAY)
M2_STEP = 12
M2_TICKS = M2_STEP * 2
M3_TICKS = TICKS * 2
M3_CLICKS = M3_TICKS // M2_STEP


def c_string(value: str) -> str:
    return '"' + value.replace("\\", "\\\\").replace('"', '\\"') + '"'


def rule_of(site_type: str) -> dict:
    return next(rule for rule in sc.SITE_RULES if rule["id"] == site_type)


def primary_resource(site: dict) -> int:
    if site["type"] == "store_tent":
        return int(sc.FOOD_RESOURCE)
    rule = rule_of(site["type"])
    yields = sorted((rule.get("dailyYield") or {}).items())
    if yields:
        return int(sc.RESOURCE_IDS[yields[0][0]])
    stock = sorted((site.get("stockpile") or {}).items())
    if stock:
        return int(sc.RESOURCE_IDS[stock[0][0]])
    return -1


sites = list(sc.SITES)
store = next(site for site in sites if site["type"] == "store_tent")
tree = next(site for site in sites if site["type"] == "tree")
bush = next(site for site in sites if site["type"] == "bush")
citizen_count = int(sc.NEEDS["modeledCitizens"])
dist = sc.START["startDistribution"]
citizens = []
for index in range(citizen_count):
    hunger = dist["hungerBase"] + (index * dist["hungerStep"]) % dist["hungerModulo"]
    rest = dist["lastRest"] if index == citizen_count - 1 else \
        dist["restBase"] - (index * dist["restStep"]) % dist["restModulo"]
    citizens.append((index + 1, hunger, rest))

lots: list[tuple[int, int, int]] = []
yields: list[tuple[int, int, int, int]] = []
site_rows = []
for site in sites:
    rule = rule_of(site["type"])
    lot_start = len(lots)
    for resource_id, amount in sorted((site.get("stockpile") or {}).items()):
        lots.append((site["id"], sc.RESOURCE_IDS[resource_id], int(amount)))
    yield_start = len(yields)
    for resource_id, amount in sorted((rule.get("dailyYield") or {}).items()):
        cap = (rule.get("stockCap") or {}).get(resource_id, amount)
        yields.append((site["id"], sc.RESOURCE_IDS[resource_id], int(amount), int(cap)))
    site_rows.append({
        "id": site["id"],
        "type": sc.SITE_IDS[site["type"]],
        "type_key": site["type"],
        "x": site["x"],
        "y": site["y"],
        "map_x": site["mapX"],
        "map_y": site["mapY"],
        "primary": primary_resource(site),
        "lot_start": lot_start,
        "lot_count": len(lots) - lot_start,
        "yield_start": yield_start,
        "yield_count": len(yields) - yield_start,
    })

clips = load_clips(ROOT)

header = []
add = header.append
add("/* Erzeugt von scripts/gen_host_content.py. Nicht von Hand editieren. */")
add("#ifndef HOST_GENERATED_CONTENT_H")
add("#define HOST_GENERATED_CONTENT_H")
add("")
add("#include <stdint.h>")
add("#include <stdbool.h>")
add("#include \"simcore.h\"")
add("#include \"animation_clips.h\"")
add("")
emit_clips(add, c_string, clips)
add(f"#define HOST_SEED {SEED}ULL")
add(f"#define HOST_TICKS {TICKS}")
add(f"#define HOST_M2_STEP {M2_STEP}")
add(f"#define HOST_M2_TICKS {M2_TICKS}")
add(f"#define HOST_M3_STEP {M2_STEP}")
add(f"#define HOST_M3_TICKS {M3_TICKS}")
add(f"#define HOST_M3_CLICKS {M3_CLICKS}")
add(f"#define HOST_M3_WORK_SITE {int(bush['id'])}")
add(f"#define HOST_M3_WORK_CITIZEN {int(citizens[1][0])}")
add(f"#define HOST_TICK_MINUTES {int(sc.KERNEL['tickMinutes'])}")
add(f"#define HOST_TICKS_PER_DAY {TICKS}")
add(f"#define HOST_FOOD_PER_DAY_MILLI {int(sc.FOOD_PER_DAY)}")
add(f"#define HOST_FOOD_RESOURCE {int(sc.FOOD_RESOURCE)}")
add(f"#define HOST_RATION_MILLI {int(sc.NEEDS['rationMilliPerPerson'])}")
add(f"#define HOST_HUNGER_PER_DAY {int(sc.NEEDS['hungerPerDay'])}")
add(f"#define HOST_REST_PER_DAY {int(sc.NEEDS['restPerDay'])}")
add(f"#define HOST_EAT_THRESHOLD {int(sc.NEEDS['eatAtHunger'])}")
add(f"#define HOST_REST_THRESHOLD {int(sc.NEEDS['restAtRest'])}")
add(f"#define HOST_STORE_SITE {int(store['id'])}")
add(f"#define HOST_TREE_SITE {int(tree['id'])}")
add(f"#define HOST_WORK_CITIZEN {int(citizens[0][0])}")
add(f"#define HOST_BRANCH_RESOURCE {int(sc.RESOURCE_IDS['branch'])}")
add("")
def add_struct(name: str, *fields: str) -> None:
    """Eine C-Struktur in einer Zeile je Feld; Ausgabe bleibt Zeile fuer Zeile."""
    add("typedef struct {\n" + "".join(f"    {field};\n" for field in fields)
        + f"}} {name};")
    add("")


add_struct("host_recipe_def_t", "uint32_t id", "int32_t site_type", "int32_t tool", "int32_t input", "int64_t input_amount", "int32_t output", "int64_t output_amount", "int32_t domain", "uint32_t requires", "const char *content_id")
add_struct("host_recipe_input_def_t", "uint32_t recipe", "int32_t resource",
           "int64_t amount")
add_struct("host_discovery_def_t", "uint32_t id", "int32_t domain",
           "int64_t threshold", "int64_t half_saturation", "uint32_t requires",
           "int32_t input", "int64_t input_amount", "const char *display")
add_struct("host_site_def_t", "uint32_t id", "int32_t type", "int32_t x",
           "int32_t y", "int32_t primary_resource", "uint32_t lot_start",
           "uint32_t lot_count", "uint32_t yield_start", "uint32_t yield_count",
           "const char *type_key")
add_struct("host_lot_def_t", "uint32_t site", "int32_t resource", "int64_t amount")
add_struct("host_yield_def_t", "uint32_t site", "int32_t resource",
           "int64_t amount", "int64_t cap")
add_struct("host_citizen_def_t", "uint32_t id", "int32_t hunger", "int32_t rest")
add_struct("host_resource_def_t", "int32_t id", "const char *key",
           "const char *display", "int64_t mass_milli", "int64_t volume_milli")
add_struct("host_string_def_t", "const char *id", "const char *text")
add("static const host_string_def_t HOST_STRINGS[] = {")
for item in json.loads((ROOT / "content/strings.json").read_text(encoding="utf-8"))["items"]:
    add(f"    {{ {c_string(item['id'])}, {c_string(item['text'])} }},")
add("};")
add("#define HOST_STRING_COUNT (sizeof(HOST_STRINGS) / sizeof(HOST_STRINGS[0]))")
add("")
add("static const host_resource_def_t HOST_RESOURCES[] = {")
for item in sc.RESOURCES:
    add(f"    {{ {int(item['numericId'])}, {c_string(item['id'])}, {c_string(item['display'])}, "
        f"{int(item['kgMilli'])}, {int(item['literMilli'])} }},")
add("};")
add("#define HOST_RESOURCE_COUNT (sizeof(HOST_RESOURCES) / sizeof(HOST_RESOURCES[0]))")
add("")
add("static const host_recipe_def_t HOST_RECIPES[] = {")
rows = ["    { %d, %d, %d, %d, %d, %d, %d, %d, %d, %s }," % (r["id"], r["siteTypeId"], r["tool"], r["input"], r["inputAmount"], r["output"], r["outputAmount"], r["domain"], r["requires"], c_string(r["contentId"])) for r in sc.RECIPES]
for start in range(0, len(rows), 3):
    add("    " + " ".join(rows[start:start + 3]))
add("};")
add("#define HOST_RECIPE_COUNT (sizeof(HOST_RECIPES) / sizeof(HOST_RECIPES[0]))")
add("\nstatic const host_recipe_input_def_t HOST_RECIPE_INPUTS[] = {" + "".join(f" {{ {r['id']}, {p['resource']}, {p['amount']} }}," for r in sc.RECIPES for p in r.get("extras") or []) + "};\n#define HOST_RECIPE_INPUT_COUNT (sizeof(HOST_RECIPE_INPUTS) / sizeof(HOST_RECIPE_INPUTS[0]))")
add("\nstatic const host_recipe_def_t HOST_M34_RECIPES[] = {")
for recipe in m34.M34_RECIPES:
    add("    { %d, %d, %d, %d, %d, %d, %d, %d, %d, NULL }," % (
        recipe["id"], recipe["siteTypeId"], recipe["tool"],
        recipe["primary"], recipe["primaryAmount"], recipe["output"],
        recipe["outputAmount"], recipe["domain"], recipe["requires"]))
add("};\n#define HOST_M34_RECIPE_COUNT (sizeof(HOST_M34_RECIPES) / sizeof(HOST_M34_RECIPES[0]))")
add("\nstatic const host_recipe_input_def_t HOST_M34_INPUTS[] = {")
for recipe in m34.M34_RECIPES:
    for part in recipe["inputs"][1:]:
        add(f"    {{ {recipe['id']}, {part['resource']}, {part['amount']} }},")
add("};\n#define HOST_M34_INPUT_COUNT (sizeof(HOST_M34_INPUTS) / sizeof(HOST_M34_INPUTS[0]))\n"
    f"#define HOST_M34_FORGE_SITE {m34.M34_FORGE_ID}\n"
    f"#define HOST_M34_FORGE_X {m34.M34_FORGE_X}\n"
    f"#define HOST_M34_FORGE_Y {m34.M34_FORGE_Y}")
add("")
add("static const host_discovery_def_t HOST_DISCOVERIES[] = {")
for discovery in sc.DISCOVERIES:
    add("    { %d, %d, %d, %d, %d, %d, %d, %s }," % (
        discovery["id"], discovery["domain"], discovery["threshold"],
        discovery["half"], discovery["requires"], discovery["input"],
        discovery["inputAmount"], c_string(discovery["display"])))
add("};")
add("#define HOST_DISCOVERY_COUNT (sizeof(HOST_DISCOVERIES) / sizeof(HOST_DISCOVERIES[0]))")
add("")
add("static const host_site_def_t HOST_SITES[] = {")
for row in site_rows:
    add("    { %d, %d, %d, %d, %d, %d, %d, %d, %d, %s }," % (
        row["id"], row["type"], row["x"], row["y"], row["primary"],
        row["lot_start"], row["lot_count"], row["yield_start"],
        row["yield_count"], c_string(row["type_key"])))
add("};")
add("#define HOST_SITE_COUNT (sizeof(HOST_SITES) / sizeof(HOST_SITES[0]))")
add("")
add("/* M4: absolute Feldkoordinaten der 128x80-Region. Sie stehen neben dem\n   LAYOUT der M3-Schale; beide kommen aus content/site-instances.json. */")
add("static const int32_t HOST_SITE_MAP_X[] = {")
add("    " + ", ".join(str(row["map_x"]) for row in site_rows))
add("};")
add("static const int32_t HOST_SITE_MAP_Y[] = {")
add("    " + ", ".join(str(row["map_y"]) for row in site_rows))
add("};")
add("")
add("static const host_lot_def_t HOST_LOTS[] = {")
for site_id, resource, amount in lots:
    add(f"    {{ {site_id}, {resource}, {amount} }},")
add("};")
add("#define HOST_LOT_COUNT (sizeof(HOST_LOTS) / sizeof(HOST_LOTS[0]))")
add("")
add("static const host_yield_def_t HOST_YIELDS[] = {")
for site_id, resource, amount, cap in yields:
    add(f"    {{ {site_id}, {resource}, {amount}, {cap} }},")
add("};")
add("#define HOST_YIELD_COUNT (sizeof(HOST_YIELDS) / sizeof(HOST_YIELDS[0]))")
add("")
add("static const host_citizen_def_t HOST_CITIZENS[] = {")
for citizen_id, hunger, rest in citizens:
    add(f"    {{ {citizen_id}, {hunger}, {rest} }},")
add("};")
add("#define HOST_CITIZEN_COUNT (sizeof(HOST_CITIZENS) / sizeof(HOST_CITIZENS[0]))")
add("")
add("#endif /* HOST_GENERATED_CONTENT_H */")

setup = [
    f"init {SEED} {int(sc.KERNEL['tickMinutes'])} {TICKS} {int(sc.FOOD_PER_DAY)} "
    f"{int(sc.FOOD_RESOURCE)} {int(sc.NEEDS['rationMilliPerPerson'])} "
    f"{int(sc.NEEDS['hungerPerDay'])} {int(sc.NEEDS['restPerDay'])} "
    f"{int(sc.NEEDS['eatAtHunger'])} {int(sc.NEEDS['restAtRest'])}"
]
for recipe in sc.RECIPES:
    setup.append(
        "recipe %d %d %d %d %d %d %d %d %d" % (
            recipe["id"], recipe["siteTypeId"], recipe["tool"], recipe["input"],
            recipe["inputAmount"], recipe["output"], recipe["outputAmount"],
            recipe["domain"], recipe["requires"]))
for discovery in sc.DISCOVERIES:
    setup.append(
        "discovery %d %d %d %d %d %d %d" % (
            discovery["id"], discovery["domain"], discovery["threshold"],
            discovery["half"], discovery["requires"], discovery["input"],
            discovery["inputAmount"]))
for site in sites:
    setup.append(f"create {site['id']} {sc.SITE_IDS[site['type']]} {site['x']} {site['y']}")
    for resource_id, amount in sorted((site.get("stockpile") or {}).items()):
        setup.append(f"add {site['id']} {sc.RESOURCE_IDS[resource_id]} {int(amount)}")
    rule = rule_of(site["type"])
    for resource_id, amount in sorted((rule.get("dailyYield") or {}).items()):
        cap = (rule.get("stockCap") or {}).get(resource_id, amount)
        setup.append(
            f"yield {site['id']} {sc.RESOURCE_IDS[resource_id]} {int(amount)} {int(cap)}")
for citizen_id, hunger, rest in citizens:
    setup.append(f"citizen {citizen_id} {hunger} {rest}")
setup += [
    f"work {citizens[0][0]} {tree['id']}",
]
commands = setup + [
    "hash",
    f"tick {TICKS}",
    "hash",
    "quit",
]
m2_commands = setup + [
    "hash",
    f"tick {M2_STEP}",
    "hash",
    f"select {citizens[1][0]}",
    f"tick {M2_STEP}",
    "hash",
    "quit",
]
m3_commands = setup + [
    "hash",
    f"select {citizens[1][0]}",
    f"work {citizens[1][0]} {bush['id']}",
    "hash",
] + [f"tick {M2_STEP}"] * M3_CLICKS + [
    "hash",
    "quit",
]
m3_1_commands = [line for line in setup if not line.startswith("work ")] + [
    "hash",
    "quit",
]
# M3.2: S1 zeigt Tagesration und Auswahl, S2 einen vollen Arbeitszyklus am
# Busch. Der Raum wird im Host aus dem Kern gebaut, nicht in der Sequenz.
s1_commands = [
    "# M3.2 S1: Tag 1, Tagesration, Mahlzeit",
    f"tick {TICKS}",
]
s2_commands = [
    "# M3.2 S2: Staude -> Tragen -> Lager, 100-Punkte-Zyklus",
    f"tick {TICKS}",
    f"work {citizens[0][0]} {bush['id']}",
    "tick 50",
]
# M3.3: dieselben Klickpfade wie das Fenster; der Runner loest die Ziele
# ueber die gezeichneten Rects auf und schickt echte Kern-Commands.
s3_commands = [
    "# M3.3 S3: Person 1 an Staude, Weg am Bauplatz 7,0",
    f"select person {citizens[0][0]}",
    "tool work",
    "shot arbeit",
    f"assign {bush['id']}",
    "select build",
    "tool build",
    "shot bau",
    "build",
    "shot raum",
]

out_dir = ROOT / "host"
out_dir.mkdir(exist_ok=True)
header_text = "\n".join(header) + "\n"
command_text = "\n".join(commands) + "\n"
m2_text = "\n".join(m2_commands) + "\n"
m3_text = "\n".join(m3_commands) + "\n"
m3_1_text = "\n".join(m3_1_commands) + "\n"
s1_text = "\n".join(s1_commands) + "\n"
s2_text = "\n".join(s2_commands) + "\n"
s3_text = "\n".join(s3_commands) + "\n"
(out_dir / "generated_content.h").write_text(header_text, encoding="utf-8")
(out_dir / "m1_commands.txt").write_text(command_text, encoding="utf-8"); (out_dir / "m2_commands.txt").write_text(m2_text, encoding="utf-8")
(out_dir / "m3_commands.txt").write_text(m3_text, encoding="utf-8")
(out_dir / "m3_1_commands.txt").write_text(m3_1_text, encoding="utf-8")
(out_dir / "s1_commands.txt").write_text(s1_text, encoding="utf-8")
(out_dir / "s2_commands.txt").write_text(s2_text, encoding="utf-8")
(out_dir / "s3_commands.txt").write_text(s3_text, encoding="utf-8")

print(f"Sites {len(site_rows)}, Clips {len(clips)}, Rezepte {len(sc.RECIPES)}, "
      f"Entdeckungen {len(sc.DISCOVERIES)}, Bürger {len(citizens)}, "
      f"Ticks {TICKS}, M2 {M2_STEP}+{M2_STEP}, M3 {M3_TICKS}")
print("Header", hashlib.sha256(header_text.encode()).hexdigest()[:16])
print("M1-Sequenz", hashlib.sha256(command_text.encode()).hexdigest()[:16])
print("M2-Sequenz", hashlib.sha256(m2_text.encode()).hexdigest()[:16])
print("M3-Sequenz", hashlib.sha256(m3_text.encode()).hexdigest()[:16])
print("M3.1-Sequenz", hashlib.sha256(m3_1_text.encode()).hexdigest()[:16])
print("S1-Sequenz", hashlib.sha256(s1_text.encode()).hexdigest()[:16])
print("S2-Sequenz", hashlib.sha256(s2_text.encode()).hexdigest()[:16])
print("S3-Sequenz", hashlib.sha256(s3_text.encode()).hexdigest()[:16])
