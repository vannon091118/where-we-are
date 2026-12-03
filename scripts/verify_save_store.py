#!/usr/bin/env python3
"""Phase 6: prueft den Desktop-SaveStore-Beleg und das gerenderte Menue.

Der Host laeuft zweimal gegen dasselbe Datenverzeichnis: der zweite Lauf muss
denselben Hash liefern und die bestehenden Slots atomar ersetzen. Danach werden
alle Flags, die Slot-Dateien, das Menuebild und der eingecheckte Beleg geprueft.
"""
from __future__ import annotations

import json
import os
import subprocess
import sys
import tempfile
from pathlib import Path

from verify_roof_lod import read_png

ROOT = Path(__file__).resolve().parents[1]
HOST = ROOT / "host" / "build" / (
    "where-we-are-host.exe" if sys.platform == "win32" else "where-we-are-host"
)
EVIDENCE = ROOT / "docs" / "09-planning" / "bilder"
JSON_PATH = EVIDENCE / "save-store-check.json"
PNG_PATH = EVIDENCE / "save-store-menu-1920x1080.png"
FLAGS = (
    "saved", "roundtripHash", "citizenCountStable", "secondSaveStable",
    "corruptRejected", "corruptHashStable", "abortRejected", "previousKept",
    "tempRemoved", "missingRejected", "missingHashStable", "staleTempIgnored",
    "menuSave", "menuLoad", "menuTickSynced",
)


def fail(errors: list[str], text: str) -> None:
    errors.append(text)


def build(errors: list[str]) -> None:
    from toolchain import finde_make, make_env
    make_pfad, _, _, _ = finde_make(ROOT)
    if not make_pfad:
        fail(errors, "Build-Toolchain fehlt: make nicht gefunden")
        return
    try:
        result = subprocess.run([make_pfad, "-C", "host"], cwd=ROOT,
                                capture_output=True, text=True, timeout=180,
                                env=make_env(make_pfad))
    except (OSError, subprocess.TimeoutExpired) as exc:
        fail(errors, f"Host-Build nicht ausfuehrbar: {exc}")
        return
    if result.returncode != 0:
        fail(errors, f"Host-Build Exit {result.returncode}: "
                     f"{(result.stderr or result.stdout).strip()[-700:]}")


def load(path: Path, errors: list[str]) -> dict:
    try:
        value = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, ValueError) as exc:
        fail(errors, f"Beleg unlesbar {path}: {exc}")
        return {}
    return value if isinstance(value, dict) else {}


def is_hash(value: object) -> bool:
    return isinstance(value, str) and len(value) == 64 and all(
        ch in "0123456789abcdef" for ch in value)


def check_payload(data: dict, errors: list[str], label: str) -> None:
    if data.get("slice") != "Phase6" or data.get("adapter") != "Desktop":
        fail(errors, f"{label}: Slice/Adapter falsch")
    if data.get("slotCount") != 3 or data.get("slot") != 1:
        fail(errors, f"{label}: Slotzahl oder Slot falsch")
    if not is_hash(data.get("hash")):
        fail(errors, f"{label}: Hash fehlt")
    for flag in FLAGS:
        if data.get(flag) is not True:
            fail(errors, f"{label}: {flag} ist nicht true")


def run_host(out: Path, saves: Path, errors: list[str]) -> dict:
    env = os.environ.copy()
    env["SAVE_OUT_DIR"] = out.as_posix()
    env["HOST_SAVE_DIR"] = saves.as_posix()
    try:
        result = subprocess.run([str(HOST), "--save-check"], cwd=ROOT,
                                capture_output=True, text=True, timeout=180,
                                env=env)
    except (OSError, subprocess.TimeoutExpired) as exc:
        fail(errors, f"Save-Check nicht ausfuehrbar: {exc}")
        return {}
    output = (result.stdout or "") + (result.stderr or "")
    if result.returncode != 0:
        fail(errors, f"Save-Check Exit {result.returncode}: {output[-700:]}")
        return {}
    if "SAVE PASS" not in output:
        fail(errors, "Host meldet keinen SAVE PASS")
    return load(out / "save-store-check.json", errors)


def count_menu_pixels(path: Path, errors: list[str]) -> int:
    image = read_png(path, errors)
    if image is None:
        return 0
    width, height, bpp, rows = image
    if (width, height) != (1920, 1080):
        fail(errors, f"Menuebild ist {width}x{height} statt 1920x1080")
        return 0
    count = 0
    for y in range(280, 830):
        row = rows[y]
        for x in range(540, 1380):
            offset = x * bpp
            red, green, blue = row[offset], row[offset + 1], row[offset + 2]
            if (abs(red - 232) <= 4 and abs(green - 226) <= 4
                    and abs(blue - 208) <= 4):
                count += 1
    if count < 200:
        fail(errors, f"Menuebild hat nur {count} Textpixel im Panel")
    return count


def check_committed(fresh: dict, errors: list[str]) -> None:
    committed = load(JSON_PATH, errors)
    if not committed:
        return
    check_payload(committed, errors, "eingecheckter Beleg")
    if committed.get("hash") != fresh.get("hash"):
        fail(errors, "eingecheckter Hash weicht vom frischen Lauf ab")
    if committed.get("menuImage") != "docs/09-planning/bilder/save-store-menu-1920x1080.png":
        fail(errors, "eingecheckter Menuepfad ist nicht der Belegpfad")
    if not PNG_PATH.is_file():
        fail(errors, "eingechecktes Menuebild fehlt")
    elif count_menu_pixels(PNG_PATH, errors) < 200:
        fail(errors, "eingechecktes Menuebild ist leer")


def main() -> int:
    errors: list[str] = []
    build(errors)
    if errors:
        for error in errors:
            print("BLOCK: " + error)
        return 1
    if not HOST.exists():
        print(f"BLOCK: Host fehlt: {HOST}")
        return 1
    with tempfile.TemporaryDirectory(prefix="save-store-") as temp:
        base = Path(temp)
        out = base / "out"
        out.mkdir()
        saves = base / "saves"
        first = run_host(out, saves, errors)
        second = run_host(out, saves, errors)
        if first:
            check_payload(first, errors, "Lauf 1")
        if second:
            check_payload(second, errors, "Lauf 2")
        if first and second and first.get("hash") != second.get("hash"):
            fail(errors, "zweiter Lauf gegen denselben Slot liefert anderen Hash")
        for number in (1, 2):
            if not (saves / f"slot-{number}.sav").is_file():
                fail(errors, f"Slot {number} fehlt nach dem Lauf")
            if (saves / f"slot-{number}.sav.tmp").exists():
                fail(errors, f"Temp-Datei fuer Slot {number} blieb liegen")
        pixels = count_menu_pixels(out / "save-store-menu-1920x1080.png", errors)
        if first:
            check_committed(first, errors)
    if errors:
        for error in errors:
            print("BLOCK: " + error)
        return 1
    print(f"SAVE PASS: Roundtrip, atomarer Ersatz, Korruption, Menue "
          f"({pixels} Textpixel, Hash {second.get('hash', '')[:12]})")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
