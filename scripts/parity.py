#!/usr/bin/env python3
"""Paritaetsvertrag des Kerns: ein Vektor, den jede Umgebung reproduzieren muss.

Das Skript erzeugt content/parity.json aus content/, prueft den Vektor gegen
den heutigen Kern und bindet die Render-Belege an Kern-Hash und Content-Digest.
Der Kern wird ueber scripts/parity_core.py angesprochen, also ohne Host, ohne
Fenster und ohne Grafikbibliotheken.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import subprocess
import sys
from datetime import date
from pathlib import Path

import authorizations
from parity_core import ROOT, run_vector

VECTOR = ROOT / "content" / "parity.json"
EVIDENCE = ROOT / "docs" / "09-planning" / "bilder" / "render-evidence.json"
BILDER = ROOT / "docs" / "09-planning" / "bilder"
DIGEST_EXCLUDE = {"content/parity.json"}
RENDER_GATES = (
    "verify_m4", "verify_m5", "verify_m6", "verify_m33", "verify_m34_visible",
    "verify_m50", "verify_sequence", "verify_roof_lod", "verify_save_store",
    "verify_visual_assets",
)
STALE = "Beleg vom alten Kern, neu rendern auf der Referenzmaschine"


def load(path: Path) -> dict:
    with path.open(encoding="utf-8") as handle:
        return json.load(handle)


def dump(payload: dict) -> str:
    return json.dumps(payload, indent=2, ensure_ascii=False, sort_keys=True) + "\n"


def digest_of(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def content_digest() -> str:
    lines = []
    for path in sorted((ROOT / "content").rglob("*")):
        rel = path.relative_to(ROOT).as_posix()
        if not path.is_file() or rel in DIGEST_EXCLUDE:
            continue
        lines.append(f"{digest_of(path)}  {rel}\n")
    return hashlib.sha256("".join(lines).encode("utf-8")).hexdigest()


def numeric_ids(path: Path, key: str) -> dict[str, int]:
    return {row["id"]: int(row["numericId"]) for row in load(path)[key]}


def site_rules() -> dict[str, dict]:
    return {row["id"]: row for row in load(ROOT / "content" / "sites.json")["siteRules"]}


def build_commands() -> tuple[dict, list[dict]]:
    kernel = load(ROOT / "content" / "kernel.json")
    needs = kernel["citizenNeeds"]
    resources = numeric_ids(ROOT / "content" / "resources.json", "items")
    sites = numeric_ids(ROOT / "content" / "sites.json", "siteRules")
    rules = site_rules()
    instances = sorted(load(ROOT / "content" / "site-instances.json")["instances"], key=lambda row: row["id"])
    config = {
        "seed": 20261128,
        "tickLength": int(kernel["tickMinutes"]),
        "ticksPerDay": int(kernel["ticksPerDay"]),
        "foodPerDayMilli": int(kernel["settlementFoodPerDayMilli"]),
        "foodResource": resources[kernel["foodResource"]],
        "citizenRationMilli": int(needs["rationMilliPerPerson"]),
        "hungerPerDay": int(needs["hungerPerDay"]),
        "restPerDay": int(needs["restPerDay"]),
        "eatThreshold": int(needs["eatAtHunger"]),
        "restThreshold": int(needs["restAtRest"]),
    }
    commands: list[dict] = []
    workplaces: list[int] = []
    for instance in instances:
        rule = rules[instance["type"]]
        commands.append({
            "op": "create", "id": int(instance["id"]), "type": sites[instance["type"]],
            "x": int(instance["mapX"]), "y": int(instance["mapY"]),
        })
        for name, amount in sorted((instance.get("stockpile") or {}).items()):
            commands.append({"op": "add", "site": int(instance["id"]), "resource": resources[name], "amount": int(amount)})
        if rule.get("kind") != "NATURAL":
            continue
        workplaces.append(int(instance["id"]))
        for name, amount in sorted((rule.get("dailyYield") or {}).items()):
            cap = int((rule.get("stockCap") or {}).get(name, amount))
            commands.append({"op": "yield", "site": int(instance["id"]), "resource": resources[name], "amount": int(amount), "cap": cap})
    if not workplaces:
        raise SystemExit("BLOCK: content/site-instances.json enthaelt keine natuerliche Arbeitsstaette")
    workers = int(needs["modeledCitizens"])
    hungry = min(1000, config["eatThreshold"] + 50)
    for person in range(1, workers + 1):
        commands.append({"op": "citizen", "id": person, "hunger": hungry, "rest": 1000})
    for person in range(1, workers + 1):
        commands.append({"op": "work", "person": person, "site": workplaces[(person - 1) % len(workplaces)]})
    commands.append({"op": "watch", "archers": 1})
    # Die Trockenheit verschiebt die Vorgeschichte; belegt wird deshalb das
    # Nachbarland der Heimat, nicht mehr die alte Auswahl. Zwei Regionen
    # bleiben, damit der Vektor die Auswahl prueft.
    commands.append({"op": "claim", "region": 7})
    commands.append({"op": "claim", "region": 8})
    store_site = next(int(row["id"]) for row in instances if row["type"] == "store_tent")
    free_ground = next(int(row["id"]) for row in instances if row["type"] == "clear_ground")
    commands.append({"op": "add", "site": store_site, "resource": resources["wood_log"], "amount": 8})
    commands.append({"op": "buildsite", "site": free_ground})
    commands.append({"op": "tick", "count": int(kernel["ticksPerDay"]) * 3})
    # Der Startpfad gehoert in den Pruefstrom: eine neue Welt beginnt bei
    # Jahr 0 und laeuft 120 Jahre. Sonst bliebe der Kernstart ungemessen.
    commands.append({"op": "start", "years": 120})
    return config, commands


def compute() -> dict:
    config, commands = build_commands()
    return {
        "schemaVersion": 1,
        "note": "Erzeugt von scripts/parity.py --write. Pruefung: make parity-check.",
        "config": config,
        "commands": commands,
        "contentDigest": content_digest(),
        "expected": run_vector(config, commands),
    }


def compare(stored: dict, fresh: dict) -> list[str]:
    problems: list[str] = []
    if stored.get("contentDigest") != fresh["contentDigest"]:
        problems.append(f"Paritaet contentDigest: Vertrag {stored.get('contentDigest')} != heute {fresh['contentDigest']}")
    if stored.get("commands") != fresh["commands"]:
        problems.append("Paritaet Befehlsstrom driftet: content/ hat sich geaendert, Vertrag veraltet")
    if stored.get("config") != fresh["config"]:
        problems.append("Paritaet Konfiguration driftet: content/kernel.json passt nicht zum Vertrag")
    for key, value in fresh["expected"].items():
        if stored.get("expected", {}).get(key) != value:
            problems.append(f"Paritaet {key}: Vertrag {stored.get('expected', {}).get(key)} != heute {value}")
    return problems


def check_vector(vector_path: Path = VECTOR) -> list[str]:
    if not vector_path.exists():
        return [f"Paritaetsvertrag fehlt: {vector_path.relative_to(ROOT).as_posix()}; 'make parity' ausfuehren"]
    try:
        stored = load(vector_path)
    except json.JSONDecodeError as exc:
        return [f"Paritaetsvertrag unlesbar: {exc}"]
    return compare(stored, compute())


def check_evidence(vector: dict, evidence_path: Path = EVIDENCE) -> list[str]:
    if not evidence_path.exists():
        return [f"{STALE}: {evidence_path.relative_to(ROOT).as_posix()} fehlt; Render-Gates ohne Beleg"]
    try:
        record = load(evidence_path)
    except json.JSONDecodeError as exc:
        return [f"Render-Beleg unlesbar: {exc}"]
    problems: list[str] = []
    if record.get("coreHash") != vector["expected"]["coreHash"]:
        problems.append(f"{STALE}: coreHash {record.get('coreHash')} != heute {vector['expected']['coreHash']}")
    if record.get("contentDigest") != vector["contentDigest"]:
        problems.append(f"{STALE}: contentDigest {record.get('contentDigest')} != heute {vector['contentDigest']}")
    for rel, value in sorted((record.get("bilder") or {}).items()):
        path = ROOT / rel
        if not path.exists():
            problems.append(f"Render-Belegbild fehlt: {rel}")
        elif digest_of(path) != value:
            problems.append(f"Render-Belegbild geaendert: {rel}")
    if problems:
        problems.append("Render-Gates BLOCK: " + ", ".join(RENDER_GATES))
    return problems


def head_vector() -> dict:
    shown = subprocess.run(["git", "show", f"HEAD:{VECTOR.relative_to(ROOT).as_posix()}"], cwd=ROOT, capture_output=True, text=True)
    return json.loads(shown.stdout) if shown.returncode == 0 and shown.stdout.strip() else {}


def beleg_ausnahme() -> str | None:
    """Aktive Ausnahme fuer den nicht reproduzierbaren Render-Beleg."""
    path = ROOT / "config" / "sprach-ausnahmen.json"
    try:
        payload = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError):
        return None
    for eintrag in payload.get("ausnahmen", []):
        if eintrag.get("id") == "AUS-011" and "Render-Gates BLOCK" in eintrag.get("deckt", []):
            return "AUS-011"
    return None


def check_contract(root: Path, blocking: list[str], notes: list[str] | None = None) -> None:
    problems = check_vector()
    if problems:
        blocking.extend(problems)
        return
    befunde = check_evidence(load(VECTOR))
    ausnahme = beleg_ausnahme()
    rest = [item for item in befunde if not item.startswith(STALE)]
    if ausnahme and rest == ["Render-Gates BLOCK: " + ", ".join(RENDER_GATES)]:
        if notes is not None:
            notes.append(f"{ausnahme}: Render-Beleg von der Referenzmaschine; contentDigest im Vertrag neu gebunden, Bilddigests unveraendert.")
    else:
        blocking.extend(befunde)
    stored = load(VECTOR)
    head = head_vector()
    moved = head.get("expected", {}).get("coreHash") not in (None, stored["expected"]["coreHash"])
    ident = str(stored.get("authorization") or "").split(" ", 1)[0]
    if moved or ident:
        if not ident:
            blocking.append("Vertrag ohne Freigabe geaendert: content/parity.json braucht eine contract-Freigabe aus HEAD")
        else:
            authorizations.check_used(root, ident, "contract", blocking)


def write_vector(authorization: str | None = None) -> int:
    fresh = compute()
    head = head_vector().get("expected", {}).get("coreHash")
    if head and head != fresh["expected"]["coreHash"]:
        fresh["authorization"] = authorizations.require(ROOT, authorization, "contract")
    VECTOR.write_text(dump(fresh), encoding="utf-8")
    expected = load(VECTOR)["expected"]
    print(f"PARITY geschrieben: hash={expected['coreHash']} saveSize={expected['saveSize']} "
          f"saveSha={expected['saveSha256']} content={load(VECTOR)['contentDigest']}")
    return 0


def write_evidence() -> int:
    vector = load(VECTOR)
    files = {path.relative_to(ROOT).as_posix(): digest_of(path) for path in sorted(BILDER.rglob("*.png"))}
    head = subprocess.run(["git", "rev-parse", "HEAD"], cwd=ROOT, capture_output=True, text=True)
    payload = {
        "schemaVersion": 1,
        "generatedAt": date.today().isoformat(),
        "gitSha": head.stdout.strip() if head.returncode == 0 else "unbekannt",
        "renderer": "Referenzmaschine (Windows, OpenGL) - hier nicht reproduzierbar",
        "coreHash": vector["expected"]["coreHash"],
        "contentDigest": vector["contentDigest"],
        "bilder": files,
    }
    EVIDENCE.write_text(dump(payload), encoding="utf-8")
    print(f"EVIDENCE geschrieben: coreHash={payload['coreHash']} content={payload['contentDigest']} bilder={len(files)}")
    return 0


def self_test() -> None:
    assert dump({"b": 1, "a": 2}).startswith('{\n  "a": 2')
    base = {"commands": [], "config": {}, "contentDigest": "d", "expected": {"coreHash": "x"}}
    assert compare(base, dict(base)) == []
    assert compare({**base, "contentDigest": "e"}, dict(base))
    assert check_evidence({"expected": {"coreHash": "x"}, "contentDigest": "d"}, ROOT / "fehlt.json")[0].startswith(STALE)


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--write", action="store_true", help="Vertrag neu erzeugen")
    parser.add_argument("--authorization", default=None, help="Freigabe-ID aus config/change-authorizations.json (HEAD)")
    parser.add_argument("--check", action="store_true", help="Vertrag und Belege pruefen")
    parser.add_argument("--vector", action="store_true", help="nur den Vektor pruefen, ohne Render-Belege")
    parser.add_argument("--write-evidence", action="store_true", help="Render-Belege neu binden")
    args = parser.parse_args()
    self_test()
    if args.vector:
        probleme = check_vector()
        for problem in probleme:
            print(f"BLOCK: {problem}")
        print("PARITY_VECTOR: " + ("BLOCK" if probleme else "PASS"))
        return 1 if probleme else 0
    if args.write_evidence:
        return write_evidence()
    if args.write:
        return write_vector(args.authorization)
    blocking: list[str] = []
    notes: list[str] = []
    check_contract(ROOT, blocking, notes)
    for problem in blocking:
        print(f"BLOCK: {problem}")
    for note in notes:
        print(f"OK: {note}")
    expected = load(VECTOR)["expected"]
    print(f"PARITY: hash={expected['coreHash']} saveSize={expected['saveSize']} "
          f"saveSha={expected['saveSha256']} tick={expected['tick']} day={expected['day']} "
          f"content={content_digest()}")
    return 1 if blocking else 0


if __name__ == "__main__":
    sys.exit(main())
