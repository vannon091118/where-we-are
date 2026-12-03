#!/usr/bin/env python3
"""Prüft die Visual-Asset-Quelle und ihre Browser-/Raylib-Verdrahtung."""
from __future__ import annotations

import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
REQUIRED = {
    "grass-wildflower": 1,
    "forest-floor-roots": 1,
    "sand-pebbles": 1,
    "grass-wind": 4,
    "water-glint": 4,
}


def require(condition: bool, message: str) -> None:
    if not condition:
        raise SystemExit(f"BLOCK: {message}")


def read(path: str) -> str:
    target = ROOT / path
    require(target.is_file(), f"Datei fehlt: {path}")
    return target.read_text(encoding="utf-8")


def main() -> int:
    sys.path.insert(0, str(ROOT / "scripts"))
    import gelaende_tiles
    import build_human_variants
    from build_asset_atlas import collect_drawings

    palette = json.loads(read("assets/atlas/base-palette.json"))["colors"]
    catalog = json.loads(read("assets/atlas/catalog.json"))
    catalog_by_id = {entry["id"]: entry for entry in catalog["drawings"]}
    require(len(catalog_by_id) == len(catalog["drawings"]),
            "catalog.json enthält doppelte Asset-IDs")
    require(any(group[0] == "figuren" for group in catalog["groups"]),
            "Asset-Labor-Gruppe Figuren fehlt")
    generated_figures = build_human_variants.build_assets(ROOT)
    figure_ids = {drawing["id"] for drawing in generated_figures}
    require(len(generated_figures) == 96,
            f"96 Figuren-Assets erwartet, {len(generated_figures)} gefunden")
    atlas_drawings = collect_drawings()
    atlas_ids = {drawing["id"] for drawing in atlas_drawings}
    require(figure_ids <= atlas_ids, "Figuren fehlen im nativen Atlas")
    asset_limit_match = re.search(
        r"#define HOST_ASSET_MAX (\d+)", read("host/assets.h")
    )
    require(asset_limit_match is not None, "HOST_ASSET_MAX fehlt")
    host_asset_limit = int(asset_limit_match.group(1))
    require(len(atlas_drawings) <= host_asset_limit,
            f"Atlas {len(atlas_drawings)} überschreitet Host-Limit {host_asset_limit}")
    for drawing in generated_figures:
        require(drawing["width"] == 16 and drawing["height"] == 24,
                f"{drawing['id']} ist kein 16x24-Figurensprite")
        require((ROOT / drawing.get("source", "")).is_file(),
                f"{drawing['id']} hat keine echte Pixelquelle")
        require((ROOT / drawing.get("generator", "")).is_file(),
                f"{drawing['id']} hat keinen echten Varianten-Generator")
        require(1 <= len(drawing["frames"]) <= 16,
                f"{drawing['id']} hat ungültige Framezahl")
        rows = [row for frame in drawing["frames"] for row in frame["pixels"]]
        require(all(len(row) == drawing["width"] for row in rows),
                f"{drawing['id']} enthält falsch breite Pixelzeilen")
        require(set("".join(rows)) <= (set(palette) | {"."}),
                f"{drawing['id']} verwendet unbekannte Palettenschlüssel")
    generated = {drawing["id"]: drawing for drawing in gelaende_tiles.drawings()}

    for asset_id, expected_frames in REQUIRED.items():
        entry = catalog_by_id.get(asset_id)
        require(entry is not None, f"{asset_id} fehlt im Asset-Katalog")
        require(entry.get("group") == "gelaende", f"{asset_id} liegt nicht in gelaende")
        asset_path = f"assets/atlas/{entry['file']}"
        drawing = json.loads(read(asset_path))
        require(drawing["id"] == asset_id, f"ID weicht ab: {asset_path}")
        require(drawing["width"] == 16 and drawing["height"] == 16,
                f"{asset_id} ist nicht 16x16")
        require(len(drawing["frames"]) == expected_frames,
                f"{asset_id}: {expected_frames} Frames erwartet, {len(drawing['frames'])} gefunden")
        require(drawing == generated.get(asset_id),
                f"{asset_id} weicht von scripts/gelaende_tiles.py ab")
        frame_shapes = set()
        for frame in drawing["frames"]:
            require(frame["durationMs"] > 0, f"{asset_id} hat eine ungültige Frame-Dauer")
            rows = frame["pixels"]
            require(len(rows) == 16 and all(len(row) == 16 for row in rows),
                    f"{asset_id} hat kein vollständiges 16x16-Raster")
            symbols = set("".join(rows))
            require(symbols <= (set(palette) | {"."}),
                    f"{asset_id} verwendet unbekannte Palettenschlüssel")
            frame_shapes.add(tuple(rows))
        if expected_frames > 1:
            minimum_unique = 3 if asset_id == "grass-wind" else expected_frames
            require(len(frame_shapes) >= minimum_unique,
                    f"{asset_id} hat zu wenige unterschiedliche Animationsframes")
            transparent = sum(row.count(".") for frame in drawing["frames"]
                              for row in frame["pixels"])
            total = expected_frames * 16 * 16
            require(transparent / total >= 0.75,
                    f"{asset_id} ist kein transparentes Overlay")

    terrain_js = read("preview/lib/terrain.js")
    scene_js = read("preview/lib/scene.js")
    host_chunks = read("host/world_chunks.c")
    # Das Weltbild liegt seit dem Figurensplit in drei Dateien; die Pruefung
    # gilt dem Zeichenpfad, nicht dem Dateinamen.
    host_view = (read("host/world_view.c") + read("host/world_entities.c")
                 + read("host/world_actors.c"))
    host_demo = read("host/assets_demo.c")
    host_entry = read("host/sim_host.c")
    host_actions = read("host/live_actions.c")
    generated_header = read("host/generated_content.h")
    animation_files = {entry["file"] for entry in
                       json.loads(read("content/animations/manifest.json"))["clips"]}
    require(len(animation_files) == 24,
            f"24 Animationsclips erwartet, {len(animation_files)} gefunden")
    sprite_direction = {
        "north": "up", "east": "right", "south": "down", "west": "left",
    }
    for action in ("idle", "walk", "carry", "work", "eat", "rest"):
        for direction, sprite_dir in sprite_direction.items():
            filename = f"human-worker-{action}-{direction}.json"
            require(filename in animation_files, f"Clip {action}/{direction} fehlt")
            clip = json.loads(read(f"content/animations/{filename}"))
            require(clip["direction"] == direction and clip["action"] == action,
                    f"Clip {action}/{direction} hat falsche Richtung/Aktion")
            require(clip["asset"] == f"human-worker-{action}-{sprite_dir}",
                    f"Clip {action}/{direction} zeigt auf falsches Sprite")
            require(clip["id"] in generated_header,
                    f"Clip {action}/{direction} fehlt im generierten Host-Header")
    require('case SIMCORE_CITIZEN_WORK: return "work"' in host_view,
            "Raylib stellt Arbeit nicht mit dem Werkzeug-Frame dar")
    require("agent.id % 4u" in host_view and '"%s-v%u"' in host_view,
            "Raylib verwendet die vier Bürger-Outfits nicht stabil")
    require("figureSet()" not in read("preview/game.js"),
            "Browser überschreibt die gemeinsamen Atlas-Figuren mit einer Zweitquelle")

    for enum_name, asset_id in (
        ("SIMCORE_SITE_TREE", "tree"),
        ("SIMCORE_SITE_STONE_SCATTER", "stone-scatter"),
        ("SIMCORE_SITE_BUSH", "bush-berry"),
        ("SIMCORE_SITE_ORE_NODE", "ore-node"),
        ("SIMCORE_SITE_COAL_NODE", "coal-node"),
        ("SIMCORE_SITE_CLEAR_GROUND", "clear-ground"),
        ("SIMCORE_SITE_FIELD", "field"),
        ("SIMCORE_SITE_FIREPIT", "firepit"),
        ("SIMCORE_SITE_STORE_TENT", "store-tent"),
        ("SIMCORE_SITE_FORGE", "forge"),
        ("SIMCORE_SITE_ENGINEERING_SHOP", "engineering-shop"),
    ):
        require(enum_name in host_view, f"Raylib-Site-Mapping fehlt: {enum_name}")
        require(asset_id in catalog_by_id, f"Site-Asset fehlt im Katalog: {asset_id}")
    require("simcore_get_site_count" in host_view
            and "simcore_get_site_at" in host_view
            and "site_cache_valid" in host_view,
            "Raylib-Stätten werden nicht dynamisch aus der Kernkarte gelesen")
    require("SIMCORE_MAX_CITIZENS" in host_view,
            "Raylib begrenzt die gezeichneten Bürger nicht auf den Kernvertrag")
    require("citizen_clip_direction(world, i, &agent)" in host_view,
            "Raylib-Bürger nutzen keine vier Richtungsclips")
    require("agent.id % 4u" in host_view and '"%s-v%u"' in host_view,
            "Raylib-Bürger nutzen keine stabilen Figurenvarianten")
    require("i < 5u" not in host_actions and "simcore_get_agent" in host_actions,
            "Bürgerauswahl nutzt nicht die tatsächlichen Agentenpositionen")
    for prop in ("tree-bare", "bush-berry", "pile-stone", "pile-wood"):
        require(f'"{prop}"' in host_chunks,
                f"Vorhandene Weltzeichnung wird nicht in Streuung verwendet: {prop}")
    require("build_human_variants" in read("preview/atlas.py"),
            "Asset-Labor zeigt die Figurenquelle nicht")
    preview_atlas = read("preview/atlas.py")
    freie_quelle = ('"assets" / "drawings"' in preview_atlas
                    or "assets/drawings" in preview_atlas)
    require(freie_quelle and '"group": "freie"' in preview_atlas,
            "Asset-Labor blendet freie Zeichnungen aus")
    room_view = read("host/world_rooms_view.c")
    for furniture in ("raum-bett", "raum-kiste", "raum-amboss"):
        require(furniture in room_view,
                f"Raum-Innenausstattung fehlt: {furniture}")
    build_view = read("host/live_build.c")
    require("simcore_get_room_type" in build_view and "room_type.width" in build_view
            and "room_type.height" in build_view,
            "Raylib-Bau-Ghost nutzt nicht die autoritativen Raummaße")
    require('"raum-geruest"' in build_view and '"raum-belegt"' in build_view,
            "Raylib-Bau-Ghost nutzt Gerüst-/Belegungs-Assets nicht")
    require("SIMCORE_ROOM_TYPE_COUNT" in build_view,
            "Raylib-Auswahl durchläuft nicht alle Kern-Raumtypen")
    require("state->hover_col = -1" in build_view
            and "state->plan_status = SIMCORE_ERR_INVALID_ARG" in build_view,
            "Raylib zeigt vor dem ersten Cursor-Feld eine veraltete Bauvorschau")
    roof_view = read("host/world_roof_view.c")
    for detail in ("dach-schornstein", "dach-luke"):
        require(f'"{detail}"' in roof_view,
                f"Dachdetail wird nicht gerendert: {detail}")
    lab_html = read("preview/asset-lab.html")
    lab_js = read("preview/asset-lab.js")
    server = read("preview/server.py")

    for token in ("drawAnimatedTerrain", "water-glint", "grass-wind",
                  "Math.imul(x >>> 0, 374761393)", "visualHash(x, y, 607)"):
        require(token in terrain_js, f"Browser-Terrainpfad fehlt: {token}")
    require("drawAnimatedTerrain(ctx, performance.now())" in scene_js,
            "Browser-Szene ruft den dynamischen Terrain-Pass nicht auf")
    for token in ("host_world_chunks_draw_animated", "water-glint", "grass-wind",
                  "x * 374761393u", "mix((uint32_t)x, (uint32_t)y, 607u)"):
        require(token in host_chunks, f"Raylib-Terrainpfad fehlt: {token}")
    require("host_world_chunks_draw_animated(view, &field, elapsed_seconds)" in host_view,
            "Raylib-Weltansicht ruft den dynamischen Terrain-Pass nicht auf")
    require("host_world_chunks_draw_animated" in read("host/world_chunks.h"),
            "Header deklariert den dynamischen Terrain-Pass nicht")
    require("--world-live" in host_entry and "host_run_world_live()" in host_entry,
            "Raylib-Live-Ansicht ist nicht erreichbar")
    require("HOST_EVIDENCE_SECONDS" in read("host/evidence_time.h"),
            "Fester Beleg-Takt fehlt")
    world_demo = read("host/world_demo.c")
    require("host_world_view_draw(view, world, HOST_EVIDENCE_SECONDS)" in world_demo,
            "P4-Beleg zeichnet nicht mit dem festen Beleg-Takt")
    require("host_world_view_draw(&view, world, (float)GetTime())" in world_demo,
            "Live-Ansicht nutzt nicht die Wanduhr")
    for path, call in (("host/hud_demo.c", "host_world_view_draw(view, world, HOST_EVIDENCE_SECONDS)"),
                       ("host/assets_demo.c", "HOST_EVIDENCE_ANIM_SECONDS")):
        require(call in read(path), f"fester Beleg-Takt fehlt in {path}")
    for asset_id in REQUIRED:
        require(asset_id in host_demo, f"Nativer Asset-Beleg prüft {asset_id} nicht")
    require("/asset-lab" in server and "/asset-lab.js" in server,
            "Browser-Server stellt das Tile-Labor nicht bereit")
    require("requestAnimationFrame(animate)" in lab_js and "/api/atlas" in lab_js,
            "Tile-Labor lädt/animiert den echten Atlas nicht")
    require('href="/asset-lab"' in read("preview/index.html"),
            "Tile-Labor ist von der Browser-Preview nicht erreichbar")
    require("TEXTURE_FILTER_POINT" in read("host/assets.c"),
            "Raylib-Atlas nutzt keinen Point-Filter")

    print(
        "Visual Asset Foundation: PASS | "
        f"{len(catalog['drawings'])} Katalogzeichnungen | "
        f"{len(generated_figures)} Figuren-Assets | "
        f"{len(REQUIRED)} Gelände-Checks | "
        "Browser + Raylib + dynamische Stätten + Figuren-LOD verdrahtet"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
