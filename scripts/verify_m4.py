#!/usr/bin/env python3
"""M4-Belege prüfen: Atlas, Kern-Gelände, Stätten, Weltbild und HUD.

Der Host wird nicht neu gestartet. Geprüft werden die geschriebenen PNGs,
JSONs und ein echter CLI-Lauf für die Stättenposition.
"""
from __future__ import annotations

import json
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "docs/09-planning/bilder"
P1 = OUT / "raylib-p1-assets.json"
P2 = OUT / "raylib-p2-map.json"
P3 = OUT / "raylib-m3-run.json"
P3_PNG = OUT / "raylib-p3-preview.png"
P4 = OUT / "raylib-p4-world.json"
P5 = OUT / "raylib-p5-hud.json"
P4_PNGS = [OUT / f"raylib-p4-world-{name}.png" for name in ("20", "100", "450")]
P5_PNGS = [OUT / "raylib-p5-hud-2x.png", OUT / "raylib-p5-hud-4x.png"]


def fail(message: str) -> None:
    raise SystemExit(f"BLOCK: {message}")


def png_size(path: Path) -> tuple[int, int]:
    data = path.read_bytes()
    if data[:8] != b"\x89PNG\r\n\x1a\n" or data[12:16] != b"IHDR":
        fail(f"{path.relative_to(ROOT)} ist kein PNG")
    return struct.unpack(">II", data[16:24])


def load(path: Path) -> dict:
    if not path.exists():
        fail(f"fehlt: {path.relative_to(ROOT)}")
    return json.loads(path.read_text(encoding="utf-8"))


def main() -> int:
    p1 = load(P1)
    if p1.get("drawings") != 125:
        fail("P1: Zeichnungszahl nicht 125")
    if png_size(OUT / "raylib-p1-assets.png") != (960, 540):
        fail("P1: PNG nicht 960x540")

    p2 = load(P2)
    if p2.get("width") != 128 or p2.get("height") != 80:
        fail("P2: Feldmaße falsch")
    if p2.get("digest") != "f471a9e4b199e8c4af00066507668e492f2058d50d55d4e9f6f1983490d6289f":
        fail("P2: Digest weicht ab")
    if png_size(OUT / "raylib-p2-map.png") != (960, 540):
        fail("P2: PNG nicht 960x540")

    run = load(P3)
    if run.get("endHash") != "99138aeb26d5190103e5fb00c2ba154e6d93a78381737ddd6cf727f830707232":
        fail("P3: M3-Endhash weicht ab")
    if png_size(P3_PNG)[0] < 480:
        fail("P3: Preview-PNG fehlt oder ist zu klein")

    sys.path.insert(0, str(ROOT / "preview"))
    import snapshot  # noqa: E402

    state = snapshot.replay(20261128, [])
    sites = state.get("sites", [])
    if len(sites) != 9:
        fail(f"P3: CLI liefert {len(sites)} Stätten statt 9")
    expected = {
        "store_tent": (62, 38), "tree": (58, 36), "stone_scatter": (74, 42),
        "bush": (65, 41), "ore_node": (70, 34), "coal_node": (72, 34),
        "clear_ground": (68, 42), "firepit": (67, 41), "field": (58, 47),
    }
    for site in sites:
        if expected.get(site["type"]) != (site["x"], site["y"]):
            fail(f"P3: Position {site['type']} weicht ab")
    terrain = state.get("terrain") or {}
    if not terrain.get("digest"):
        fail("P3: Preview liefert keinen Gelände-Digest")

    def span(site_type: str) -> int:
        return 2 if site_type in ("store_tent", "field") else 1

    cli_hit = None
    for site in sites:
        if site["x"] <= 63 < site["x"] + span(site["type"]) \
                and site["y"] <= 39 < site["y"] + span(site["type"]):
            cli_hit = site["id"]

    p4 = load(P4)
    if not p4.get("sameHash"):
        fail("P4: Kamera/Auswahl ändert den Hash")
    if p4.get("terrainDigest") != terrain.get("digest"):
        fail(f"P4: Host-Digest {p4.get('terrainDigest')} != Preview-Digest {terrain.get('digest')}")
    if [view["zoom"] for view in p4.get("views", [])] != [0.2, 1.0, 4.5]:
        fail("P4: Sichtleiter ist nicht 20/100/450")
    if p4.get("click", {}).get("site") != cli_hit or cli_hit != 1:
        fail(f"P4: Klick {p4.get('click')} != CLI-Stätte {cli_hit}")
    for path in P4_PNGS:
        if png_size(path) != (1280, 720):
            fail(f"P4: {path.name} ist nicht 1280x720")

    p5 = load(P5)
    if p5.get("scales") != [2, 4] or not p5.get("sameHash"):
        fail("P5: Maßstab oder Hash falsch")
    if png_size(P5_PNGS[0]) != (1280, 720):
        fail("P5: 2x-PNG ist nicht 1280x720")
    if png_size(P5_PNGS[1]) != (1920, 1080):
        fail("P5: 4x-PNG ist nicht 1920x1080")
    if p5.get("selectedSite") != 1:
        fail("P5: Auswahl fehlt")
    header = (ROOT / "host/generated_content.h").read_text(encoding="utf-8")
    for key in ("ui.hud.selected", "ui.hud.citizens", "ui.site.store_tent"):
        if key not in header:
            fail(f"P5: String fehlt im generierten Header: {key}")

    print("M4 PASS  P1 Atlas 125 Zeichnungen, P1-PNG 960x540")
    print("M4 PASS  P2 Gelände 128x80, Digest", p2["digest"])
    print("M4 PASS  P3 9 Stätten, Preview-Digest gleich, M3-Endhash", run["endHash"])
    print("M4 PASS  P4 Sichten 20/100/450, Klick Site", cli_hit,
          "Hash stabil", p4["hashAfter"])
    print("M4 PASS  P5 HUD 2x/4x, Strings aus Content, Hash stabil")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
