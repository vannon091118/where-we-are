#!/usr/bin/env python3
"""UX-Playtest: neun Nutzerreisen gegen den Raylib-Host plus Bildmatrix.

Jede Reise startet den Host in einem dokumentierten Modus, spielt die
Nutzeraktionen (Auswahl, Arbeit, Bau, Panels, Zoom, Speichern, Tasten, Draw)
und prueft die Beleg-JSONs und Bilder. Vor dem Lauf werden die committeten
Belege gesichert und danach zurueckgestellt; die neu gerenderten Bilder
liegen in build/ux-playtest/shots.

Aufruf: python scripts/verify_ux.py [--only start,bau] [--list]
"""
from __future__ import annotations

import argparse
import hashlib
import json
import shutil
import subprocess
import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from verify_roof_lod import read_png

ROOT = Path(__file__).resolve().parents[1]
HOST = ROOT / "host" / "build" / ("where-we-are-host.exe"
                                if sys.platform == "win32"
                                else "where-we-are-host")
BILDER = ROOT / "docs" / "09-planning" / "bilder"
WORK = ROOT / "build" / "ux-playtest"
SHOTS = WORK / "shots"
BACKUP = WORK / "belege"
OPERATOREN = {"len", "min", "max", "ne", "ne_path", "eq_path", "minlen",
              "lt_path", "le_path"}

SZENARIEN: list[dict] = [
    {"name": "start", "mode": "--world-live-check", "beleg": "m5-live-tick.json",
     "reise": "Welt starten, 194 Ticks laufen lassen, Anzeige hash-stabil",
     "schritte": ["Welt oeffnen", "3 Kern-Commands", "194 Ticks", "Kamera 100 %", "Site 4"],
     "checks": [("slice", "M5.0"), ("tick", 194), ("sameDisplayHash", True),
                ("commands", {"len": 3}), ("hash", {"ne_path": "startHash"}),
                ("displayHash", {"eq_path": "hash"})]},
    {"name": "auswahl", "mode": "--m51-check", "beleg": "m5-live-work.json",
     "reise": "Person 2 anklicken, ungueltige Site ablehnen, dann Site 4 zuweisen",
     "schritte": ["Person 2", "Werkzeug Arbeit", "Site 1 (scheitert)", "Site 4"],
     "checks": [("citizen", 2), ("assigned", True), ("fromWorkplace", 0),
                ("toWorkplace", 4), ("site", 4),
                ("invalidWork.hashUnchanged", True), ("invalidWork.status", {"ne": 0}),
                ("invalidWork.notice", {"minlen": 3}), ("clickPath", {"len": 3})]},
    {"name": "arbeit", "mode": "--m51-check", "beleg": "m5-live-work.json",
     "reise": "Arbeitsplatz wechseln und Rezept im Panel aktivieren",
     "schritte": ["Site 4 zuweisen", "Panel Rezepte", "Rezept per Enter"],
     "checks": [("panels.recipes", {"min": 1}), ("panels.recipeId", {"min": 1}),
                ("panels.assigned", True), ("siteSpan.width", {"min": 1})]},
    {"name": "bau", "mode": "--m52-check", "beleg": "m5-live-build.json",
     "reise": "Drei Raeume bauen, Kosten buchen, belegte Stelle erneut ablehnen",
     "schritte": ["Werkzeug Bauen", "Raumtyp", "3 freie Felder", "Feld erneut", "Dach"],
     "checks": [("rooms", 3), ("built", {"len": 3}),
                ("costs.branchAfter", {"lt_path": "costs.branchBefore"}),
                ("built.0.occupiedRetry", {"ne": 0}), ("roofOrder.different", True),
                ("roofOrder.roofsAfterActors", True)]},
    {"name": "zoom", "mode": "--m6-check", "beleg": "m6-live.json",
     "reise": "Vier Zoomstufen 20/45/100/450 Prozent mit Agenten-LOD",
     "schritte": ["20 Agenten", "Zoom 20 %", "45 %", "100 %", "450 %"],
     "checks": [("citizenCount", 20), ("lod", {"len": 4}), ("lod.0.zoom", 0.2),
                ("lod.1.zoom", 0.45), ("lod.2.zoom", 1.0), ("lod.3.zoom", 4.5),
                ("lod.0.stride", {"min": 2}), ("lod.3.stride", 1),
                ("lod.0.drawn", {"le_path": "lod.0.visible"}),
                ("lod.1.drawn", {"le_path": "lod.1.visible"}),
                ("lod.2.drawn", {"le_path": "lod.2.visible"}),
                ("lod.3.drawn", {"le_path": "lod.3.visible"})]},
    {"name": "speichern", "mode": "--save-check", "beleg": "save-store-check.json",
     "reise": "Slot 1/2 speichern und laden, Korruption und Abbruch ablehnen",
     "schritte": ["25 Ticks", "Slot 1 speichern", "Slot 1 laden", "Slot 2",
                  "Korruption", "Abbruch", "Slot 3 fehlt", "F5-Menue S/L"],
     "checks": [("saved", True), ("roundtripHash", True), ("citizenCountStable", True),
                ("secondSaveStable", True), ("corruptRejected", True),
                ("corruptHashStable", True), ("abortRejected", True), ("previousKept", True),
                ("tempRemoved", True), ("staleTempIgnored", True),
                ("missingRejected", True), ("missingHashStable", True),
                ("menuSave", True), ("menuLoad", True), ("menuTickSynced", True)]},
    {"name": "tasten", "mode": "--ux-keys", "beleg": "ux-keys.json",
     "reise": "Tastenbindungen ohne Fenster: E/R/ESC, Pfeile/Enter, F5/1-3/S/L, WASD, Mausrad",
     "schritte": ["E/R Panels", "Pfeile/Enter", "F5/2/S/L", "WASD/Mausrad"],
     "checks": [("checks", 21), ("fehler", 0), ("zoom", {"ne": 1.0}), ("center.0", {"min": 2064})]},
    {"name": "inject", "mode": "--ux-inject", "beleg": "ux-inject.json",
     "reise": "Echte Raylib-Events: Tasten, Maus, Bewegung, Pause/Neustart/Ende",
     "schritte": ["PlayAutomationEvent", "IsKeyPressed", "Mausrad", "W pannt"],
     "checks": [("checks", 10), ("fehler", 0), ("raylib", "5.5")]},
    {"name": "flow", "mode": "--ux-flow", "beleg": "ux-flow.json",
     "reise": "Pause, Neustart und Beenden wirken im laufenden Host",
     "schritte": ["P friert Tick", "P laeuft", "F2 Tick 0", "ESC Exit 0"],
     "checks": [("pausedStable", True), ("resumed", True), ("restartTick", 0), ("restartPaused", False), ("quit", True), ("fehler", 0)]},
    {"name": "playthrough", "mode": "--playthrough", "beleg": "playthrough.json",
     "reise": "90 s Sim sichtbar: neun Aktionen, Pause, Neustart, Screenshots",
     "schritte": ["E", "R", "Pfeil", "Enter", "Zoom", "W", "P", "P", "F2"],
     "checks": [("aktionen", 10), ("screenshots", 11), ("fehler", 0)]},
    {"name": "live", "mode": None, "beleg": None,
     "cmd": [sys.executable, "scripts/verify_host_live.py"], "marker": "HOST-LIVE PASS",
     "reise": "Interaktiver Host laeuft weiter und schreibt keine Belege",
     "schritte": ["--world-live 3 s", "ux-flow.json unveraendert"], "checks": []},
    {"name": "draw", "mode": None, "beleg": None,
     "cmd": [sys.executable, "scripts/verify_draw_parity.py"], "marker": "DRAW-PARITAET PASS",
     "reise": "Kern-Draw-Liste gegen die Preview-Liste in Node",
     "schritte": ["Snapshot dumpen", "Node rechnet die Liste", "id/x/y/frame/layer vergleichen"],
     "checks": []},
]

MATRIX = [("m5-live-work-480x270.png", 480, 270), ("m5-live-work-960x540.png", 960, 540),
          ("m5-live-work-1920x1080.png", 1920, 1080), ("m5-live-build-480x270.png", 480, 270),
          ("m5-live-build-960x540.png", 960, 540), ("m5-live-build-1920x1080.png", 1920, 1080),
          ("m5-live-roof-50-480x270.png", 480, 270), ("m5-live-roof-50-1920x1080.png", 1920, 1080),
          ("m5-live-panels-1920x1080.png", 1920, 1080), ("m5-live-events-1920x1080.png", 1920, 1080),
          ("m6-agents-20.png", 1920, 1080), ("m6-agents-450.png", 1920, 1080),
          ("save-store-menu-1920x1080.png", 1920, 1080)]


def wert(doc, pfad: str):
    node = doc
    for teil in pfad.split("."):
        if isinstance(node, list):
            node = node[int(teil)]
        elif isinstance(node, dict) and teil in node:
            node = node[teil]
        else:
            return None
    return node


def passt(actual, erwartet, doc) -> bool:
    if not isinstance(erwartet, dict):
        return actual == erwartet
    if set(erwartet) - OPERATOREN:
        return False
    if "len" in erwartet and (not isinstance(actual, list) or len(actual) != erwartet["len"]):
        return False
    if "min" in erwartet and (actual is None or actual < erwartet["min"]):
        return False
    if "max" in erwartet and (actual is None or actual > erwartet["max"]):
        return False
    if "ne" in erwartet and actual == erwartet["ne"]:
        return False
    if "minlen" in erwartet and (not isinstance(actual, str) or len(actual) < erwartet["minlen"]):
        return False
    for op in ("ne_path", "eq_path", "lt_path", "le_path"):
        if op in erwartet:
            other = wert(doc, erwartet[op])
            if actual is None or other is None:
                return False
            if op == "ne_path" and actual == other:
                return False
            if op == "eq_path" and actual != other:
                return False
            if op == "lt_path" and not actual < other:
                return False
            if op == "le_path" and actual > other:
                return False
    return True


def digest(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def sichern() -> dict[str, str]:
    shutil.rmtree(BACKUP, ignore_errors=True)
    BACKUP.mkdir(parents=True, exist_ok=True)
    stand = {}
    for datei in sorted(BILDER.iterdir()):
        if datei.is_file():
            shutil.copy2(datei, BACKUP / datei.name)
            stand[datei.name] = digest(datei)
    return stand


def zurueck(stand: dict[str, str]) -> list[str]:
    geaendert = []
    for datei in sorted(BILDER.iterdir()):
        if not datei.is_file() or datei.name in stand and stand[datei.name] == digest(datei):
            continue
        geaendert.append(datei.name)
        if datei.name in stand:
            shutil.copy2(BACKUP / datei.name, datei)
        else:
            datei.unlink()
    return geaendert


def reise(szenario: dict, fehler: list[str], bericht: list[dict],
          start: float, cache: dict) -> None:
    name = szenario["name"]
    eintrag = {"reise": name, "titel": szenario["reise"],
               "schritte": szenario["schritte"], "ergebnis": "PASS"}
    bericht.append(eintrag)
    if szenario.get("cmd"):
        result = subprocess.run(szenario["cmd"], cwd=ROOT, capture_output=True,
                                text=True, timeout=180)
        output = ((result.stdout or "") + (result.stderr or "")).strip()
        eintrag["modus"] = " ".join(szenario["cmd"][1:])
        if result.returncode != 0 or szenario["marker"] not in output:
            fehler.append(f"{name}: Exit {result.returncode}, Marker fehlt: {output[-300:]}")
            eintrag["ergebnis"] = "BLOCK"
        else:
            eintrag["beleg"] = output.splitlines()[-1]
        return
    if szenario["mode"]:
        if szenario["mode"] not in cache:
            result = subprocess.run([str(HOST), szenario["mode"]], cwd=ROOT,
                                    capture_output=True, text=True, timeout=180)
            cache[szenario["mode"]] = (result.returncode,
                                       ((result.stdout or "") + (result.stderr or "")).strip())
        rc, output = cache[szenario["mode"]]
        eintrag["modus"] = szenario["mode"]
        if rc != 0:
            fehler.append(f"{name}: {szenario['mode']} Exit {rc}: {output[-400:]}")
            eintrag["ergebnis"] = "BLOCK"
            return
    if szenario["beleg"]:
        pfad = BILDER / szenario["beleg"]
        if not pfad.exists() or pfad.stat().st_mtime < start:
            fehler.append(f"{name}: Beleg fehlt oder ist nicht frisch: {szenario['beleg']}")
            eintrag["ergebnis"] = "BLOCK"
            return
        doc = json.loads(pfad.read_text(encoding="utf-8"))
        eintrag["beleg"] = szenario["beleg"]
        for pfad_text, erwartet in szenario["checks"]:
            actual = wert(doc, pfad_text)
            if not passt(actual, erwartet, doc):
                fehler.append(f"{name}: {pfad_text}={actual!r}, erwartet {erwartet!r}")
                eintrag["ergebnis"] = "BLOCK"


def matrix(fehler: list[str], bericht: list[dict]) -> None:
    eintrag = {"reise": "matrix", "titel": "Bildmatrix in drei Groessen",
               "schritte": ["13 Belege"], "ergebnis": "PASS"}
    for datei, breite, hoehe in MATRIX:
        pfad = BILDER / datei
        size = read_png(pfad, []) if pfad.exists() else None
        if size is None or size[:2] != (breite, hoehe):
            fehler.append(f"matrix: {datei} ist {size[:2] if size else None}, "
                          f"erwartet {(breite, hoehe)}")
            eintrag["ergebnis"] = "BLOCK"
    bericht.append(eintrag)


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--only", default="")
    parser.add_argument("--list", action="store_true")
    args = parser.parse_args()
    if args.list:
        for s in SZENARIEN:
            print(f"{s['name']:10s} {s['reise']}")
        return 0
    if not HOST.exists():
        print(f"BLOCK: Host fehlt: {HOST} (make -C host)")
        return 2
    nur = {n.strip() for n in args.only.split(",") if n.strip()}
    auswahl = [s for s in SZENARIEN if not nur or s["name"] in nur]
    if nur and not auswahl:
        print(f"BLOCK: --only {args.only!r} trifft keine Reise")
        return 2
    fehler: list[str] = []
    bericht: list[dict] = []
    cache: dict = {}
    start = time.time()
    stand = sichern()
    try:
        for szenario in auswahl:
            reise(szenario, fehler, bericht, start, cache)
        if not nur:
            matrix(fehler, bericht)
        SHOTS.mkdir(parents=True, exist_ok=True)
        for datei in sorted(BILDER.iterdir()):
            if datei.is_file() and stand.get(datei.name) != digest(datei):
                shutil.copy2(datei, SHOTS / datei.name)
    finally:
        geaendert = zurueck(stand)
    print(f"UX-PLAYTEST: {len(auswahl)} Reisen, {len(fehler)} Fehler, "
          f"{len(geaendert)} Belegdateien neu gerendert und zurueckgestellt")
    for text in fehler:
        print(f"BLOCK: {text}")
    (WORK / "report.json").write_text(
        json.dumps({"reisen": bericht, "fehler": fehler, "bilderNeu": geaendert},
                   ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    if geaendert:
        print("Hinweis: neu gerenderte Bilder liegen in build/ux-playtest/shots")
    return 0 if not fehler else 1


if __name__ == "__main__":
    sys.exit(main())
