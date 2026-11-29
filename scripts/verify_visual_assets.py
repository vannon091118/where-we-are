#!/usr/bin/env python3
"""Prüft die Visual-Asset-Quelle und ihre Browser-/Raylib-Verdrahtung."""
from __future__ import annotations

import json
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

    palette = json.loads(read("assets/atlas/base-palette.json"))["colors"]
    catalog = json.loads(read("assets/atlas/catalog.json"))
    catalog_by_id = {entry["id"]: entry for entry in catalog["drawings"]}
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
    host_view = read("host/world_view.c")
    host_demo = read("host/assets_demo.c")
    host_entry = read("host/sim_host.c")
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
        f"{len(REQUIRED)} neue Tiles | "
        "Browser + Raylib + 32-Bit-Variantenhash verdrahtet"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
