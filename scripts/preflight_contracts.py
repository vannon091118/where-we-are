"""Fachliche Inhalts- und Entscheidungsprüfungen für den Preflight."""
from __future__ import annotations

import json
from pathlib import Path

BANNED = ("ENTSCIEDEN", "DORMANT", "Math.random", "OPEN-", "Neues Spiel", "10 Phasen", "zehn Phasen")
ALLOWED_DECISION_STATUSES = {
    "VORGESCHLAGEN", "IN_PRUEFUNG", "ENTSCHIEDEN", "PRAEZISIERT", "ABGELEHNT", "ERSETZT"
}


def validate_stockpile(stockpile: object, resources: set[str]) -> list[str]:
    if not isinstance(stockpile, dict):
        return ["Startbestand stockpile muss ein Objekt sein"]
    issues = []
    for resource_id, amount in stockpile.items():
        if resource_id not in resources:
            issues.append(f"Startbestand unbekannte Ressource: {resource_id}")
        if type(amount) is not int or amount < 0:
            issues.append(f"Startbestand ungültige Menge: {resource_id}={amount}")
    return issues


def self_test() -> None:
    assert validate_stockpile({"berry": 2}, {"berry"}) == []
    assert validate_stockpile(None, {"berry"}) == ["Startbestand stockpile muss ein Objekt sein"]
    assert any("unbekannte Ressource" in item for item in validate_stockpile({"unknown": 1}, {"berry"}))
    assert any("ungültige Menge" in item for item in validate_stockpile({"berry": -1}, {"berry"}))
    assert any("ungültige Menge" in item for item in validate_stockpile({"berry": True}, {"berry"}))


def check_content_contracts(root: Path, files: list[tuple[str, Path]], contents: dict[str, str], blocking: list[str]) -> None:
    required = [
        "content/kernel.json", "content/recipes.json", "content/resources.json",
        "content/discoveries.json", "content/start-state.json", "content/sites.json", "content/site-instances.json",
        "assets/drawings/examples/human-worker-idle.json", "assets/palettes/base-palette.json",
    ]
    missing = [rel for rel in required if rel not in contents]
    if missing:
        blocking.extend(f"Pflichtdatei fehlt: {rel}" for rel in missing)
        return

    try:
        kernel = json.loads(contents["content/kernel.json"])
        sentence = kernel["phaseOrderSentence"]
        hits = []
        for rel, _ in files:
            if rel.endswith(".md") and rel in contents:
                count = contents[rel].count(sentence)
                if count:
                    hits.append((rel, count))
        if hits != [("docs/04-architecture/simulation-kernel.md", 1)]:
            blocking.append(f"Phasenreihenfolge nicht genau einmal im Kern: {hits}")

        recipes = json.loads(contents["content/recipes.json"])
        resources = {item["id"] for item in json.loads(contents["content/resources.json"])["items"]}
        discoveries = json.loads(contents["content/discoveries.json"])
        start = json.loads(contents["content/start-state.json"])
        site_rules = json.loads(contents["content/sites.json"])["siteRules"]
        site_instances = json.loads(contents["content/site-instances.json"])["instances"]
        recipe_ids = {item["id"] for item in recipes["items"]}
        discovery_ids = {item["id"] for item in discoveries["items"]}
        site_type_ids = {item["id"] for item in site_rules}
        site_rules_by_id = {item["id"]: item for item in site_rules}
        for rule in site_rules:
            if rule.get("renewable") is False:
                quantity = rule.get("quantity")
                if type(quantity) is not int or quantity < 0:
                    blocking.append(
                        f"Site-Regel {rule.get('id')} ist nicht-renewable, aber "
                        f"sites.json hat keine gueltige quantity"
                    )
        resource_numeric_ids = [item["numericId"] for item in json.loads(contents["content/resources.json"])["items"]]
        site_numeric_ids = [item["numericId"] for item in site_rules]
        if set(resource_numeric_ids) != set(range(len(resource_numeric_ids))) or len(resource_numeric_ids) != 23:
            blocking.append("Ressourcen numericId muss lückenlos 0..22 sein (C-Kernkapazität)")
        if set(site_numeric_ids) != set(range(len(site_numeric_ids))) or len(site_numeric_ids) != 11:
            blocking.append("Site numericId muss lückenlos 0..10 sein (C-Kernkapazität)")

        for item in recipes["items"]:
            for slot in item["inputs"] + item["outputs"]:
                if slot["id"] not in resources:
                    blocking.append(f"Rezept {item['id']} nennt unbekannte Ressource {slot['id']}")
            if item["tool"] and item["tool"] not in resources:
                blocking.append(f"Werkzeug fehlt: {item['tool']}")
            if item.get("site") and item["site"] not in site_type_ids:
                blocking.append(f"Rezept {item['id']} nennt unbekannten Site-Typ {item['site']}")
            if item["discovery"] and item["discovery"] not in discovery_ids:
                blocking.append(f"Erkenntnis fehlt: {item['discovery']}")
        for recipe_id in start["knownRecipeIds"]:
            if recipe_id not in recipe_ids:
                blocking.append(f"Startrezept unbekannt: {recipe_id}")
        if start.get("siteInstancesFile") != "/content/site-instances.json":
            blocking.append("Startzustand muss auf /content/site-instances.json zeigen")
        if len(site_instances) > 32:
            blocking.append("Zu viele Site-Instanzen: C-Kern unterstützt maximal 32")
        seen_site_ids = set()
        for site in site_instances:
            site_id = site.get("id")
            if type(site_id) is not int or site_id <= 0 or site_id > 0xFFFFFFFF or site_id in seen_site_ids:
                blocking.append(f"Site-Instanz hat ungültige oder doppelte ID: {site_id}")
            seen_site_ids.add(site_id)
            if site.get("type") not in site_type_ids:
                blocking.append(f"Site-Instanz {site_id} hat unbekannten Typ: {site.get('type')}")
            if type(site.get("x")) is not int or type(site.get("y")) is not int or not (-0x80000000 <= site.get("x", 0) <= 0x7FFFFFFF) or not (-0x80000000 <= site.get("y", 0) <= 0x7FFFFFFF):
                blocking.append(f"Site-Instanz {site_id} hat ungültige Koordinaten")
            blocking.extend(validate_stockpile(site.get("stockpile", {}), resources))
            rule = site_rules_by_id.get(site.get("type"))
            if rule is not None and rule.get("renewable") is False:
                quantity = rule.get("quantity")
                remaining = site.get("remaining")
                if type(quantity) is not int or quantity < 0:
                    blocking.append(
                        f"Site-Regel {site.get('type')} ist nicht-renewable ohne gueltige quantity in sites.json"
                    )
                elif type(remaining) is not int or remaining < 0:
                    blocking.append(
                        f"Site-Instanz {site_id} vom nicht-renewable Typ {site.get('type')} hat keine gueltige Restmenge (remaining)"
                    )
                elif remaining != quantity:
                    blocking.append(
                        f"Site-Instanz {site_id} remaining {remaining} weicht von quantity {quantity} der Site-Regel ab"
                    )
        for discovery_id in start.get("knownDiscoveryIds", []):
            if discovery_id not in discovery_ids:
                blocking.append(f"Startentdeckung unbekannt: {discovery_id}")
        for item in discoveries["items"]:
            if item["recipe"] not in recipe_ids:
                blocking.append(f"Entdeckungsrezept fehlt: {item['id']} -> {item['recipe']}")
            for requirement in item["requires"]:
                if requirement not in discovery_ids:
                    blocking.append(f"Voraussetzung fehlt: {requirement}")

        drawing = json.loads(contents["assets/drawings/examples/human-worker-idle.json"])
        palette = json.loads(contents["assets/palettes/base-palette.json"])
        colors = set(palette["colors"]) | {palette["transparent"]}
        for frame_index, frame in enumerate(drawing["frames"]):
            rows = frame["pixels"]
            if len(rows) != drawing["height"]:
                blocking.append(f"Zeichnungshöhe in Frame {frame_index}")
            for row_index, row in enumerate(rows):
                if len(row) != drawing["width"]:
                    blocking.append(f"Zeichnungsbreite in Frame {frame_index}, Zeile {row_index}")
                if any(char not in colors for char in row):
                    blocking.append(f"Zeichnungsfarbe in Frame {frame_index}, Zeile {row_index}")
    except (AttributeError, KeyError, TypeError, json.JSONDecodeError) as exc:
        blocking.append(f"Inhaltsvertrag nicht prüfbar: {exc}")


def check_decision_register(contents: dict[str, str], blocking: list[str]) -> None:
    register = contents.get("docs/09-planning/decision-register.md")
    open_decisions = contents.get("docs/09-planning/open-decisions.md")
    if register is None or open_decisions is None:
        blocking.append("Entscheidungsregister oder offene Entscheidungen fehlen")
        return
    open_ids = set()
    for line in open_decisions.splitlines():
        if line.startswith("| D-"):
            cells = [cell.strip() for cell in line.strip("|").split("|")]
            if cells:
                open_ids.add(cells[0])
    for line in register.splitlines():
        if not line.startswith("| D-"):
            continue
        cells = [cell.strip() for cell in line.strip("|").split("|")]
        if len(cells) < 2:
            blocking.append(f"Registerzeile ungültig: {line}")
            continue
        decision_id, status = cells[0], cells[1]
        if status not in ALLOWED_DECISION_STATUSES:
            blocking.append(f"unbekannter Entscheidungsstatus {decision_id}: {status}")
        if status in {"VORGESCHLAGEN", "IN_PRUEFUNG"} and decision_id not in open_ids:
            blocking.append(f"offene Entscheidung fehlt in open-decisions.md: {decision_id}")
    for decision_id in open_ids:
        matching = [line for line in register.splitlines() if line.startswith(f"| {decision_id} |")]
        if not matching:
            blocking.append(f"Offene Entscheidung fehlt im Register: {decision_id}")
        else:
            cells = [cell.strip() for cell in matching[0].strip("|").split("|")]
            if len(cells) >= 2 and cells[1] not in {"VORGESCHLAGEN", "IN_PRUEFUNG"}:
                blocking.append(f"offene Entscheidung hat nicht offenen Status: {decision_id} ({cells[1]})")
