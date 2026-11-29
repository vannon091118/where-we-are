"""Fachliche Inhalts- und Entscheidungsprüfungen für den Preflight."""
from __future__ import annotations

import json
from pathlib import Path

from preflight_kernel_contract import check_kernel_core_contract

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
    assert decision_register_rows("| D-01 | ERSETZT | Stack | Text |") == {"D-01": ("ERSETZT", "Stack")}
    assert decision_register_rows("| ID | Status | Thema | Festlegung |") == {}
    assert decision_sort_key("D-09") == 9
    assert validate_stockpile({"berry": 2}, {"berry"}) == []
    assert validate_stockpile(None, {"berry"}) == ["Startbestand stockpile muss ein Objekt sein"]
    assert any("unbekannte Ressource" in item for item in validate_stockpile({"unknown": 1}, {"berry"}))
    assert any("ungültige Menge" in item for item in validate_stockpile({"berry": -1}, {"berry"}))
    assert any("ungültige Menge" in item for item in validate_stockpile({"berry": True}, {"berry"}))


def load_recipe_items(contents: dict[str, str], blocking: list[str]) -> list[dict]:
    """Rezeptbestand aus dem Index und seinen thematischen Teilen. Fehlt ein
    Teil, ist das eine Blockade; kein Teil wird stillschweigend übersprungen."""
    try:
        index = json.loads(contents["content/recipes.json"])
    except json.JSONDecodeError as exc:
        blocking.append(f"content/recipes.json unlesbar: {exc}")
        return []
    items: list[dict] = []
    for part in index.get("parts", []):
        if part not in contents:
            blocking.append(f"Rezeptteil fehlt: {part}")
            continue
        try:
            items.extend(json.loads(contents[part])["items"])
        except (json.JSONDecodeError, KeyError) as exc:
            blocking.append(f"Rezeptteil unlesbar: {part}: {exc}")
    seen: dict[str, str] = {}
    for part in index.get("parts", []):
        if part not in contents:
            continue
        for item in json.loads(contents[part])["items"]:
            if item["id"] in seen:
                blocking.append(f"Rezept doppelt: {item['id']} in {seen[item['id']]} und {part}")
            seen[item["id"]] = part
    return items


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
        check_kernel_core_contract(kernel, contents, blocking)
        sentence = kernel["phaseOrderSentence"]
        hits = []
        for rel, _ in files:
            if rel.endswith(".md") and rel in contents:
                count = contents[rel].count(sentence)
                if count:
                    hits.append((rel, count))
        if hits != [("docs/04-architecture/simulation-kernel.md", 1)]:
            blocking.append(f"Phasenreihenfolge nicht genau einmal im Kern: {hits}")

        recipe_items = load_recipe_items(contents, blocking)
        recipes = {"items": recipe_items}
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
        modeled = kernel["citizenNeeds"]["modeledCitizens"]
        if modeled != start["adults"] + start["children"]:
            blocking.append(
                f"modeledCitizens ({modeled}) muss Erwachsene plus Kinder sein "
                f"({start['adults']} + {start['children']})"
            )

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

        palette = json.loads(contents["assets/palettes/base-palette.json"])
        colors = set(palette["colors"]) | {palette["transparent"]}
        for index, value in palette["colors"].items():
            if not (isinstance(value, str) and value.startswith("#") and len(value) == 7):
                blocking.append(f"Palettenfarbe {index} ist kein Hex-Wert")

        drawing_paths = sorted(
            path for path in contents
            if path.startswith("assets/drawings/") and path.endswith(".json")
        )
        if not drawing_paths:
            blocking.append("Keine Zeichnungen gefunden")
        drawing_ids = set()
        for path in drawing_paths:
            drawing = json.loads(contents[path])
            drawing_ids.add(drawing.get("id", ""))
            width = drawing["width"]
            height = drawing["height"]
            if not isinstance(width, int) or not isinstance(height, int) or width <= 0 or height <= 0:
                blocking.append(f"Zeichnungsmaße ungültig: {path}")
                continue
            anchor = drawing["anchor"]
            if not (0 <= anchor["x"] <= width and 0 <= anchor["y"] <= height):
                blocking.append(f"Anker außerhalb der Zeichnung: {path}")
            frames = drawing["frames"]
            if not frames:
                blocking.append(f"Zeichnung ohne Frame: {path}")
            for frame_index, frame in enumerate(frames):
                duration = frame.get("durationMs")
                if not isinstance(duration, int) or duration <= 0:
                    blocking.append(f"Frame-Dauer ungültig: {path} Frame {frame_index}")
                rows = frame["pixels"]
                if len(rows) != height:
                    blocking.append(f"Zeichnungshöhe: {path} Frame {frame_index}")
                for row_index, row in enumerate(rows):
                    if len(row) != width:
                        blocking.append(f"Zeichnungsbreite: {path} Frame {frame_index}, Zeile {row_index}")
                    if any(char not in colors for char in row):
                        blocking.append(f"Zeichnungsfarbe: {path} Frame {frame_index}, Zeile {row_index}")

        for rule in site_rules:
            if f"assets/drawings/world/{rule['id']}.json" not in contents:
                blocking.append(f"Zeichnung fehlt für Site {rule['id']}")
        required_animations = (
            "human-worker-idle", "human-worker-walk", "human-worker-carry",
            "human-worker-eat", "human-worker-rest",
        )
        view = "\n".join(
            text for path, text in contents.items()
            if path.startswith("preview/") and path.endswith((".html", ".js"))
        )
        for animation in required_animations:
            if animation not in drawing_ids:
                blocking.append(f"Figurenanimation fehlt: {animation}")
            elif animation not in view:
                blocking.append(f"Animation wird in der Darstellung nicht verwendet: {animation}")

        # Atlas: Kacheln für Gelände, Karte, Stätten und Gebäude.
        atlas_palette = json.loads(contents["assets/atlas/base-palette.json"])
        if palette["colors"] != atlas_palette["colors"] or palette["transparent"] != atlas_palette["transparent"]:
            blocking.append("Die beiden Palettenkopien unterscheiden sich")
        if "assets/atlas/base-palette.json" not in contents:
            blocking.append("Globale Atlas-Palette fehlt")
        atlas_colors = set(atlas_palette["colors"]) | {atlas_palette["transparent"]}
        catalog = json.loads(contents["assets/atlas/catalog.json"])
        cell = catalog["cellSize"]
        catalog_files = {entry["file"] for entry in catalog["drawings"]}
        atlas_ids = set()
        for path in sorted(contents):
            if not path.startswith("assets/atlas/") or not path.endswith(".json"):
                continue
            if path in ("assets/atlas/catalog.json", "assets/atlas/base-palette.json"):
                continue
            if path[len("assets/atlas/"):] not in catalog_files:
                blocking.append(f"Atlaszeichnung steht nicht im Katalog: {path}")
            entry = json.loads(contents[path])
            atlas_ids.add(entry.get("id", ""))
            width, height = entry["width"], entry["height"]
            if width % 8 or height % 8:
                blocking.append(f"Atlaszeichnung liegt nicht auf dem Achterraster: {path}")
            span = entry.get("span") or [1, 1]
            if width < span[0] * cell or height < span[1] * cell:
                blocking.append(f"Atlaszeichnung ist kleiner als ihre Spanne: {path}")
            anchor = entry["anchor"]
            if not (0 <= anchor["x"] <= width and 0 <= anchor["y"] <= height):
                blocking.append(f"Atlasanker außerhalb der Zeichnung: {path}")
            if not entry.get("frames"):
                blocking.append(f"Atlaszeichnung ohne Frame: {path}")
            for frame_index, frame in enumerate(entry["frames"]):
                if not isinstance(frame.get("durationMs"), int) or frame["durationMs"] <= 0:
                    blocking.append(f"Atlasframe ohne Dauer: {path} Frame {frame_index}")
                rows = frame["pixels"]
                if len(rows) != height:
                    blocking.append(f"Atlaszeichnungshöhe: {path} Frame {frame_index}")
                for row_index, row in enumerate(rows):
                    if len(row) != width:
                        blocking.append(f"Atlaszeichnungsbreite: {path} Frame {frame_index}, Zeile {row_index}")
                    if any(char not in atlas_colors for char in row):
                        blocking.append(f"Atlasfarbe unbekannt: {path} Frame {frame_index}, Zeile {row_index}")
        if len(atlas_ids) != len({entry["id"] for entry in catalog["drawings"]}):
            blocking.append("Atlas: Katalog und Dateien tragen nicht dieselben Kennungen")
        for rule in site_rules:
            ids = {entry.get("siteId") for entry in catalog["drawings"]}
            if rule["id"] not in ids:
                blocking.append(f"Atlaszeichnung fehlt für Site {rule['id']}")
        if "assets/atlas" not in view or "/api/atlas" not in view:
            blocking.append("Der Atlas wird in der Darstellung nicht verwendet")
    except (AttributeError, KeyError, TypeError, json.JSONDecodeError) as exc:
        blocking.append(f"Inhaltsvertrag nicht prüfbar: {exc}")


def decision_register_rows(text: str) -> dict[str, tuple[str, str]]:
    rows: dict[str, tuple[str, str]] = {}
    for line in text.splitlines():
        if not line.startswith("| D-"):
            continue
        cells = [cell.strip() for cell in line.strip("|").split("|")]
        if len(cells) >= 3:
            rows[cells[0]] = (cells[1], cells[2])
    return rows


def decision_sort_key(decision_id: str) -> int:
    number = decision_id[2:]
    return int(number) if number.isdigit() else 9999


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

    json_text = contents.get("content/decisions.json")
    if json_text is None:
        blocking.append("content/decisions.json fehlt")
        return
    try:
        items = json.loads(json_text)
    except json.JSONDecodeError as exc:
        blocking.append(f"content/decisions.json unlesbar: {exc}")
        return
    if not isinstance(items, list):
        blocking.append("content/decisions.json muss eine Liste sein")
        return
    json_rows: dict[str, tuple[str, str]] = {}
    for item in items:
        if not isinstance(item, dict) or "id" not in item:
            blocking.append("content/decisions.json enthält einen Eintrag ohne id")
            continue
        json_rows[str(item["id"])] = (str(item.get("status", "")), str(item.get("topic", "")))
    md_rows = decision_register_rows(register)
    for decision_id in sorted(set(md_rows) | set(json_rows), key=decision_sort_key):
        if decision_id not in json_rows:
            blocking.append(f"Entscheidung fehlt in content/decisions.json: {decision_id}")
        elif decision_id not in md_rows:
            blocking.append(f"Entscheidung fehlt im Register: {decision_id}")
        elif md_rows[decision_id] != json_rows[decision_id]:
            blocking.append(
                f"Entscheidung weicht ab: {decision_id} Register={md_rows[decision_id]} JSON={json_rows[decision_id]}"
            )
