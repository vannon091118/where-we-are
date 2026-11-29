#!/usr/bin/env python3
"""M4-Belege prüfen: Atlas, Feldkarte, Weltbild und HUD.

Der Host wird nicht neu gestartet. Geprüft werden die geschriebenen PNGs und
JSONs: Maße, Kern-Digest, Hash-Stabilität, Sichten, Klick und die HUD-Texte aus
`content/strings.json`. Die Feldkarte ist materialisierter Kernzustand; P2 und
P4 müssen denselben Digest melden.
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
P4 = OUT / "raylib-p4-world.json"
P5 = OUT / "raylib-p5-hud.json"
P4_PNGS = [OUT / f"raylib-p4-world-{name}.png" for name in ("20", "100", "450")]
P5_PNGS = [OUT / "raylib-p5-hud-2x.png", OUT / "raylib-p5-hud-4x.png"]
M32_START = "6df07a3a9a66e6b456403d91434aaeb450d80f49d2ea78a0689243767e404424"
ANCHOR = (64, 40)


def fail(message: str) -> None:
    raise SystemExit(f"BLOCK: {message}")


def png_size(path: Path) -> tuple[int, int]:
    if not path.exists():
        fail(f"fehlt: {path.relative_to(ROOT)}")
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
    if p2.get("version") != 1:
        fail("P2: Feldversion nicht 1")
    if tuple(p2.get("anchor") or ()) != ANCHOR:
        fail("P2: Siedlungsanker weicht ab")
    digest = p2.get("digest")
    if not digest:
        fail("P2: kein Gelände-Digest")
    counts = p2.get("counts") or []
    if len(counts) != 23 or sum(counts) != 128 * 80:
        fail("P2: Feldzählung passt nicht zur Region")
    if len([value for value in counts if value]) < 5:
        fail("P2: Gelände ist einfarbig")
    if png_size(OUT / "raylib-p2-map.png") != (960, 540):
        fail("P2: PNG nicht 960x540")

    p4 = load(P4)
    if not p4.get("sameHash") or p4.get("hashBefore") != p4.get("hashAfter"):
        fail("P4: Kamera/Auswahl ändert den Hash")
    if p4.get("hashBefore") == M32_START:
        fail("P4: Welt ohne Karte, Hash wie M3.2")
    if p4.get("terrainDigest") != digest:
        fail("P4: Digest weicht von P2 ab")
    if [view["zoom"] for view in p4.get("views", [])] != [0.2, 1.0, 4.5]:
        fail("P4: Sichtleiter ist nicht 20/100/450")
    for view in p4.get("views", []):
        camera_x, camera_y = view.get("camera", (0, 0))
        if abs(camera_x - ANCHOR[0] * 32) > 96 or abs(camera_y - ANCHOR[1] * 32) > 96:
            fail(f"P4: Kamera {view['name']} steht nicht an der Siedlung")
    if p4.get("click", {}).get("site") != 1:
        fail("P4: Klick trifft nicht das Lager")
    for path in P4_PNGS + [OUT / "raylib-p4-select.png", OUT / "raylib-p4-dusk.png"]:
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
    if tuple(p5.get("windows") or ()) != ("1280x720", "1920x1080"):
        fail("P5: Fenstermaße fehlen")
    header = (ROOT / "host/generated_content.h").read_text(encoding="utf-8")
    for key in ("ui.hud.selected", "ui.hud.citizens", "ui.site.store_tent"):
        if key not in header:
            fail(f"P5: String fehlt im generierten Header: {key}")

    print("M4 PASS  P1 Atlas 125 Zeichnungen, PNG 960x540")
    print("M4 PASS  P2 Feldkarte 128x80 v1, Anker", ANCHOR, "Digest", digest)
    print("M4 PASS  P3 Kern-Digest gleich P2, Hash stabil", p4["hashBefore"])
    print("M4 PASS  P4 Sichten 20/100/450, Klick Site", p4["click"]["site"])
    print("M4 PASS  P5 HUD 2x/4x, Strings aus Content, Hash stabil")
    return 0


if __name__ == "__main__":
    sys.exit(main())
