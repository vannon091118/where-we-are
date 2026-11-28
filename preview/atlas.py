"""Atlas aus assets/atlas: Gelände, Karte, Stätten und Gebäude."""
import json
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
    _cache = {
        "cellSize": catalog["cellSize"],
        "groups": catalog["groups"],
        "drawings": drawings,
        "palette": palette,
    }
    return _cache


