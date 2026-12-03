#!/usr/bin/env python3
"""M4-Belege prüfen: Atlas, Feldkarte, Weltbild und HUD.

Der Host wird nicht neu gestartet. Geprüft werden die geschriebenen PNGs und
JSONs: Maße, Kern-Digest, Hash-Stabilität, Sichten, Klick und die HUD-Texte aus
`content/strings.json`. Die Feldkarte ist materialisierter Kernzustand; P2 und
P4 müssen denselben Digest melden.

Jedes committete Belegbild hängt an einem Pixel-SHA über dekodiertes RGBA
(`PIXEL_SHA`). Ein abweichendes Bild ist ein BLOCK. Erneuerung ist bewusst ein
eigener Schritt:

1. Belege mit dem festen Beleg-Takt neu erzeugen (`--assets`, `--map`,
   `--world`, `--hud`; Takt aus `host/evidence_time.h`).
2. Zwei Läufe hintereinander byte-gleich prüfen.
3. Die neuen Pixel-SHAs hier eintragen und den Beleg im selben Commit
   nachziehen. Niemals den Hash abschwächen oder die Prüfung überspringen.
"""
from __future__ import annotations

import json
import hashlib
import re
import struct
import sys
from pathlib import Path
from m32_geometry import decode_rgba

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "docs/09-planning/bilder"
P1 = OUT / "raylib-p1-assets.json"
P2 = OUT / "raylib-p2-map.json"
P4 = OUT / "raylib-p4-world.json"
P5 = OUT / "raylib-p5-hud.json"

# Pixel-SHA (dekodiertes RGBA) aller committeten Belegbilder mit ihren Maßen.
# Die statischen Modi zeichnen mit HOST_EVIDENCE_SECONDS; die Bilder sind
# deshalb byte-reproduzierbar. Die Hashes bleiben trotzdem festgenagelt, damit
# eine unbemerkte Aenderung an Atlas, Kamera, Layout oder Takt auffaellt.
PIXEL_SHA = {
    "raylib-p1-assets.png":
        ((960, 540),
         "ebe6fcc4d716d4c5f52ddcce6e9aed4491a2bb309e50f0afa8cf9b3ba424b114"),
    "raylib-visual-foundation-anim.png":
        ((960, 540),
         "09678f3d989cd62a5a65783eb14a234375164f37c92fb531e5f844ad1b6546a6"),
    "raylib-p2-map.png":
        ((960, 540),
         "70323d503b12f6fa941612080e29bf87ae9ca7c46d5d0b6140229f17013fdcce"),
    "raylib-p4-world-20.png":
        ((1280, 720),
         "32e1832b59bd8d51906b9256c85a3263b03a4e53fb56a368b1bdb7cd50ced730"),
    "raylib-p4-world-100.png":
        ((1280, 720),
         "e3ce961ed092e2735be9a486ab3550f4f4a72e4e1b56cfb78a67d34fb25ce998"),
    "raylib-p4-world-450.png":
        ((1280, 720),
         "c918b030ae433c9fdaba348e9f61e060c95d40ed0e78277886767bb97280d9a6"),
    "raylib-p4-select.png":
        ((1280, 720),
         "904341037572539d655712d0b2e8d415022d227fa5e03f9552cbd6ac44121840"),
    "raylib-p4-dusk.png":
        ((1280, 720),
         "5f4ab37600a44df30168d01487cbbc2316aa7957fe24d1cefa7f80cc73145f01"),
    "raylib-p5-hud-2x.png":
        ((1280, 720),
         "06b36d1ecad6b0b2e1aa6436a3fbb8bc6f0492210234e52b30b9f7ed30a83ed9"),
    "raylib-p5-hud-4x.png":
        ((1920, 1080),
         "c2f9a43b8295907e5131075ee0e7460a3cac46476727f872758497a91250ead5"),
}
M32_START = "1e6982f9228f232135747bd2b4b18557d7c14e113bee0e8f47c52a62c29e41f6"
ANCHOR = (64, 40)
CLOCK = re.compile(r"#define HOST_EVIDENCE_SECONDS ([\d.]+)f")
ANIM_CLOCK = re.compile(r"#define HOST_EVIDENCE_ANIM_SECONDS ([\d.]+)f")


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


def evidence_clock() -> tuple[float, float]:
    header = (ROOT / "host/evidence_time.h").read_text(encoding="utf-8")
    clock = CLOCK.search(header)
    anim = ANIM_CLOCK.search(header)
    if not clock or not anim:
        fail("host/evidence_time.h: Beleg-Takt nicht gefunden")
    return float(clock.group(1)), float(anim.group(1))


def check_pixels() -> None:
    for name, (size, expected) in PIXEL_SHA.items():
        path = OUT / name
        try:
            width, height, rgba = decode_rgba(path)
        except (OSError, ValueError) as exc:
            fail(f"Belegbild {name}: {exc}")
            continue
        if (width, height) != size:
            fail(f"Belegbild {name} ist {width}x{height} statt {size[0]}x{size[1]}")
        colors = {rgba[index:index + 3] for index in range(0, len(rgba), 4)}
        if len(colors) < 3:
            fail(f"Belegbild {name}: nur {len(colors)} Farben, Bild ist leer oder einfarbig")
        if hashlib.sha256(rgba).hexdigest() != expected:
            fail(f"Belegbild {name}: Pixel-SHA weicht ab (Bild veraltet oder geaendert)")


def check_coverage(p1: dict, p5: dict) -> None:
    """Jedes in P1/P2/P5 genannte Belegbild braucht einen Pixel-SHA."""
    names = ["raylib-p1-assets.png", "raylib-p2-map.png"]
    names.extend(Path(item).name for item in p5.get("pngs") or [])
    capture = p1.get("animationCapture")
    if capture:
        names.append(Path(capture).name)
    missing = [name for name in names if name not in PIXEL_SHA]
    if missing:
        fail(f"Belegbild ohne Pixel-SHA: {', '.join(missing)}")


def main() -> int:
    clock, anim_clock = evidence_clock()

    p1 = load(P1)
    if p1.get("drawings") != 226:
        fail("P1: Zeichnungszahl nicht 226")
    if png_size(OUT / "raylib-p1-assets.png") != (960, 540):
        fail("P1: PNG nicht 960x540")
    if [round(float(value), 2) for value in p1.get("clock") or []] != [
            round(clock, 2), round(anim_clock, 2)]:
        fail("P1: Beleg-Takt weicht von host/evidence_time.h ab")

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
    if round(float(p4.get("clock") or -1), 2) != round(clock, 2):
        fail("P4: Beleg-Takt weicht von host/evidence_time.h ab")
    if [view["zoom"] for view in p4.get("views", [])] != [0.2, 1.0, 4.5]:
        fail("P4: Sichtleiter ist nicht 20/100/450")
    for view in p4.get("views", []):
        camera_x, camera_y = view.get("camera", (0, 0))
        if abs(camera_x - ANCHOR[0] * 32) > 96 or abs(camera_y - ANCHOR[1] * 32) > 96:
            fail(f"P4: Kamera {view['name']} steht nicht an der Siedlung")
    if p4.get("click", {}).get("site") != 1:
        fail("P4: Klick trifft nicht das Lager")

    p5 = load(P5)
    if p5.get("scales") != [2, 4] or not p5.get("sameHash"):
        fail("P5: Maßstab oder Hash falsch")
    if round(float(p5.get("clock") or -1), 2) != round(clock, 2):
        fail("P5: Beleg-Takt weicht von host/evidence_time.h ab")
    if png_size(OUT / "raylib-p5-hud-2x.png") != (1280, 720):
        fail("P5: 2x-PNG ist nicht 1280x720")
    if png_size(OUT / "raylib-p5-hud-4x.png") != (1920, 1080):
        fail("P5: 4x-PNG ist nicht 1920x1080")
    if p5.get("selectedSite") != 1:
        fail("P5: Auswahl fehlt")
    if tuple(p5.get("windows") or ()) != ("1280x720", "1920x1080"):
        fail("P5: Fenstermaße fehlen")
    header = (ROOT / "host/generated_content.h").read_text(encoding="utf-8")
    for key in ("ui.hud.selected", "ui.hud.citizens", "ui.site.store_tent"):
        if key not in header:
            fail(f"P5: String fehlt im generierten Header: {key}")

    check_coverage(p1, p5)
    check_pixels()

    print("M4 PASS  P1 Atlas 226 Zeichnungen, PNG 960x540")
    print("M4 PASS  P2 Feldkarte 128x80 v1, Anker", ANCHOR, "Digest", digest)
    print("M4 PASS  P3 Kern-Digest gleich P2, Hash stabil", p4["hashBefore"])
    print("M4 PASS  P4 Sichten 20/100/450, Klick Site", p4["click"]["site"])
    print("M4 PASS  P5 HUD 2x/4x, Strings aus Content, Hash stabil")
    print("M4 PASS  Beleg-Takt", f"{clock:.2f}s, Animationsvergleich",
          f"{anim_clock:.2f}s; --world-live bleibt Wanduhr")
    print("M4 PASS  Pixel-SHA", len(PIXEL_SHA), "Belegbilder gebunden")
    return 0


if __name__ == "__main__":
    sys.exit(main())
