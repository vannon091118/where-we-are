"""Atlas aus assets/atlas: Gelände, Karte, Stätten und Gebäude."""
import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
ATLAS_ROOT = ROOT / "assets" / "atlas"
_cache: dict | None = None


def load_atlas() -> dict:
    """Atlas aus assets/atlas: Gelände, Karte, Stätten, Gebäude, Palette."""
    global _cache
    if _cache is not None:
        return _cache
    catalog = json.loads((ATLAS_ROOT / "catalog.json").read_text(encoding="utf-8"))
    palette = json.loads((ATLAS_ROOT / "base-palette.json").read_text(encoding="utf-8"))
    drawings = []
    for entry in catalog["drawings"]:
        drawing = json.loads((ATLAS_ROOT / entry["file"]).read_text(encoding="utf-8"))
        drawings.append({**drawing, "file": entry["file"], "group": entry.get("group"), "span": entry.get("span")})
    # Das Asset-Labor zeigt dieselben generierten Figuren wie der native Atlas.
    scripts = ROOT / "scripts"
    if str(scripts) not in sys.path:
        sys.path.insert(0, str(scripts))
    from build_human_variants import build_assets
    seen = {drawing["id"] for drawing in drawings}
    for drawing in build_assets(ROOT):
        if drawing["id"] in seen:
            continue
        seen.add(drawing["id"])
        drawings.append({**drawing, "file": drawing["source"],
                         "group": "figuren", "span": [1, 1]})
    # Ältere freie Zeichnungen ebenfalls im Labor sichtbar machen. Der
    # Runtime-Atlas nimmt dieselben Dateien nach dem Katalog auf.
    drawing_root = ROOT / "assets" / "drawings"
    for path in sorted(drawing_root.rglob("*.json")):
        drawing = json.loads(path.read_text(encoding="utf-8"))
        if drawing["id"] in seen:
            continue
        seen.add(drawing["id"])
        drawings.append({**drawing, "file": path.relative_to(ROOT).as_posix(),
                         "group": "freie", "span": [1, 1]})
    groups = list(catalog["groups"])
    if not any(group[0] == "figuren" for group in groups):
        groups.append(["figuren", "Figuren"])
    if not any(group[0] == "freie" for group in groups):
        groups.append(["freie", "Weitere Zeichnungen"])
    _cache = {
        "cellSize": catalog["cellSize"],
        "groups": groups,
        "drawings": drawings,
        "palette": palette,
    }
    return _cache


