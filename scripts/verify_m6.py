#!/usr/bin/env python3
"""M6.5: ein Lauf prueft den geplanten Mechanikblock gegen Kern und Host.

Die Kernprobe liefert Route, Agenten, Wear, Transport und Save/Hash als JSON.
Der Host liefert nur seine LOD-Beobachtung; beide werden hier gegen die
erwarteten Kernwerte geprueft. Der Verifier baut fehlende Binaries selbst und
schreibt dieselben Belege, die im Baum liegen. Bei jeder Abweichung Exit 1.
"""
from __future__ import annotations

import json
import os
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

from toolchain import finde_make

ROOT = Path(__file__).resolve().parents[1]
BUILD = ROOT / "cpp-core" / "build"
PROBE = BUILD / ("m6_probe.exe" if sys.platform == "win32" else "m6_probe")
HOST = ROOT / "host" / "build" / ("where-we-are-host.exe"
                                  if sys.platform == "win32" else "where-we-are-host")
EVIDENCE = ROOT / "docs" / "09-planning" / "bilder"
CORE_JSON = EVIDENCE / "m6-core.json"
LIVE_JSON = EVIDENCE / "m6-live.json"
PNG = [(0.20, "m6-agents-20.png", 8), (0.45, "m6-agents-45.png", 8),
       (1.00, "m6-agents-100.png", 1), (4.50, "m6-agents-450.png", 1)]


def fail(errors: list[str], message: str) -> None:
    errors.append(message)


def run(command: list[str], extra_env: dict[str, str] | None = None) -> subprocess.CompletedProcess[str]:
    env = os.environ.copy()
    tools = ROOT / "tools" / "w64devkit" / "bin"
    if tools.exists():
        env["PATH"] = str(tools) + os.pathsep + env.get("PATH", "")
    if extra_env:
        env.update(extra_env)
    return subprocess.run(command, cwd=ROOT, capture_output=True, text=True,
                          env=env)


def build(errors: list[str]) -> None:
    make_pfad, _, _, _ = finde_make(ROOT)
    if not make_pfad:
        fail(errors, "Build-Toolchain fehlt: make nicht gefunden")
        return
    umgebung = {"PATH": str(Path(make_pfad).parent) + os.pathsep + os.environ.get("PATH", "")}
    for command in ([make_pfad, "-C", "cpp-core", "m6-probe"],
                    [make_pfad, "-C", "cpp-core", "build/libsimcore.a"],
                    [make_pfad, "-C", "host"]):
        result = run(command, umgebung)
        if result.returncode != 0:
            fail(errors, f"Build {command[-1]} Exit {result.returncode}: "
                         f"{(result.stderr or result.stdout).strip()[-500:]}")


def png_size(path: Path) -> tuple[int, int] | None:
    try:
        raw = path.read_bytes()[:24]
    except OSError:
        return None
    if len(raw) < 24 or raw[:8] != b"\x89PNG\r\n\x1a\n":
        return None
    return struct.unpack(">II", raw[16:24])


def load(path: Path, errors: list[str]) -> dict:
    try:
        value = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, ValueError) as exc:
        label = path.relative_to(ROOT) if path.is_relative_to(ROOT) else path
        fail(errors, f"Beleg {label}: {exc}")
        return {}
    return value if isinstance(value, dict) else {}


def is_hash(value: object) -> bool:
    return isinstance(value, str) and len(value) == 64 and all(
        c in "0123456789abcdef" for c in value)


def check_core(core: dict, errors: list[str]) -> None:
    route = core.get("route", {})
    agents = core.get("agents", {})
    wear = core.get("wear", {})
    transport = core.get("transport", {})
    save = core.get("save", {})
    if core.get("slice") != "M6.5":
        fail(errors, f"Kern-Slice {core.get('slice')!r} statt 'M6.5'")
    if route.get("steps") != 2 or route.get("deterministic") is not True:
        fail(errors, "Route ist nicht A->B mit zwei Schritten deterministisch")
    if route.get("hashUnchanged") is not True:
        fail(errors, "Route-Query hat den Kernhash veraendert")
    if agents.get("count") != 20 or agents.get("distinctHomes") is not True:
        fail(errors, "20 Agenten oder ihre Heimatpositionen fehlen")
    if agents.get("moving") != 1:
        fail(errors, "kein Agent ist nach dem Tick in Bewegung")
    if not (isinstance(agents.get("progressAfter"), int)
            and isinstance(agents.get("progressStart"), int)
            and agents["progressAfter"] > agents["progressStart"]):
        fail(errors, "Agentenfortschritt steigt nicht")
    if agents.get("hashUnchanged") is not True:
        fail(errors, "Agenten-Query hat den Kernhash veraendert")
    if wear.get("runs") != 100 or wear.get("value") != 100:
        fail(errors, "Wear ist nach 100 Laeufen nicht 100")
    if wear.get("level") != 3:
        fail(errors, "Wear-Stufe ist nicht 3")
    if not (isinstance(wear.get("costAfter"), int)
            and isinstance(wear.get("costBefore"), int)
            and wear["costAfter"] < wear["costBefore"]):
        fail(errors, "Wegkosten sinken mit Wear nicht")
    if transport.get("picked") != 6 or transport.get("capacity") != 10:
        fail(errors, "Transportkapazitaet oder Pickup-Menge falsch")
    if transport.get("overloadStatus") in (0, None):
        fail(errors, "Kapazitaetsgrenze wird nicht abgelehnt")
    if not (isinstance(transport.get("sourceAfter"), int)
            and transport["sourceAfter"] < 100):
        fail(errors, "Pickup hat die Quelle nicht reduziert")
    if transport.get("delivered") != 6 or transport.get("targetAfter") != 6:
        fail(errors, "Dropoff hat nicht sechs Einheiten am Ziel gebucht")
    if transport.get("cargoAfter") != 0:
        fail(errors, "Traeger ist nach Dropoff nicht leer")
    if save.get("hashSame") is not True or not is_hash(save.get("hash")):
        fail(errors, "Save/Load ist nicht hashgleich")


def check_host(live: dict, base: Path, errors: list[str]) -> None:
    if live.get("slice") != "M6.5" or live.get("citizenCount") != 20:
        fail(errors, "Host-Beleg nennt nicht 20 Buerger")
    if not is_hash(live.get("hash")):
        fail(errors, "Host-Hash fehlt")
    rows = live.get("lod")
    if not isinstance(rows, list) or len(rows) != 4:
        fail(errors, "Host-LOD hat nicht vier Zoomstufen")
        return
    for row, (zoom, name, stride) in zip(rows, PNG):
        if not isinstance(row, dict):
            fail(errors, f"LOD-Eintrag {name} ist kein Objekt")
            continue
        if abs(float(row.get("zoom", -1)) - zoom) > 1e-9:
            fail(errors, f"LOD-Zoom {row.get('zoom')} statt {zoom}")
        path = Path(str(row.get("path")))
        if path.resolve() != (base / name).resolve():
            fail(errors, f"LOD-Pfad {row.get('path')!r} statt {name}")
        if row.get("stride") != stride:
            fail(errors, f"LOD-Stride bei {zoom}: {row.get('stride')} statt {stride}")
        visible, drawn = row.get("visible"), row.get("drawn")
        if not (isinstance(visible, int) and isinstance(drawn, int)
                and 0 <= drawn <= visible <= 20):
            fail(errors, f"LOD-Zaehler bei {zoom}: visible={visible}, drawn={drawn}")
            continue
        if zoom < 1.0 and drawn >= visible:
            fail(errors, f"Fern-LOD bei {zoom} zeichnet nicht ausgeduennt")
        if zoom >= 1.0 and drawn != visible:
            fail(errors, f"Nah-LOD bei {zoom} zeichnet nicht alle sichtbaren")
        if png_size(path) != (1920, 1080):
            fail(errors, f"Bild {name} fehlt oder ist nicht 1920x1080")


def check_committed(core: dict, live: dict, errors: list[str]) -> None:
    committed_core = load(CORE_JSON, errors)
    committed_live = load(LIVE_JSON, errors)
    if committed_core and committed_core != core:
        fail(errors, "committed Kernbeleg weicht vom frischen Lauf ab")
    if committed_live and committed_live.get("hash") != live.get("hash"):
        fail(errors, "committed Hostbeleg hat einen anderen Hash")
    fresh_lod = live.get("lod", [])
    if len(committed_live.get("lod", [])) != 4 or len(fresh_lod) != 4:
        fail(errors, "committed Hostbeleg hat nicht vier LOD-Zeilen")
    for row, fresh, (zoom, name, stride) in zip(committed_live.get("lod", []),
                                                  fresh_lod, PNG):
        if row.get("path") != f"docs/09-planning/bilder/{name}":
            fail(errors, f"committed LOD-Pfad {row.get('path')!r} statt {name}")
        if row.get("stride") != stride or abs(float(row.get("zoom", -1)) - zoom) > 1e-9:
            fail(errors, f"committed LOD-Metadaten bei {name} falsch")
        if (row.get("visible"), row.get("drawn")) != (fresh.get("visible"),
                                                       fresh.get("drawn")):
            fail(errors, f"committed LOD-Zaehler bei {name} veraltet")
        if png_size(ROOT / "docs" / "09-planning" / "bilder" / name) != (1920, 1080):
            fail(errors, f"committed Bild {name} fehlt")


def main() -> int:
    errors: list[str] = []
    build(errors)
    if errors:
        for error in errors:
            print("BLOCK: " + error)
        return 1
    with tempfile.TemporaryDirectory(prefix="m6-evidence-") as temp:
        base = Path(temp)
        core_path = base / "m6-core.json"
        live_path = base / "m6-live.json"
        probe = run([str(PROBE), str(core_path)])
        if probe.returncode != 0:
            fail(errors, f"Kernprobe Exit {probe.returncode}: "
                         f"{(probe.stderr or probe.stdout).strip()}")
        live_run = run([str(HOST), "--m6-check"],
                       {"M6_OUT_DIR": base.as_posix()})
        if live_run.returncode != 0:
            fail(errors, f"Host Exit {live_run.returncode}: "
                         f"{(live_run.stderr or live_run.stdout).strip()[-500:]}")
        if "M6 PASS 20 Agenten" not in live_run.stdout:
            fail(errors, "Host meldet keinen M6-PASS")
        core = load(core_path, errors)
        live = load(live_path, errors)
        if core:
            check_core(core, errors)
        if live:
            check_host(live, base, errors)
        if core and live:
            check_committed(core, live, errors)
    if errors:
        for error in errors:
            print("BLOCK: " + error)
        return 1
    print(f"M6 PASS: Route, 20 Agenten, Wear, Transport, LOD, Save "
          f"({live.get('hash')[:12]})")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
