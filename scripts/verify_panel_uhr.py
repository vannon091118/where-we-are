#!/usr/bin/env python3
"""Verifier: die Uhr steht, solange ein Vollbild-Panel offen ist.

Drei Stufen, jede mit Exit-Code:

1. Verdrahtung: jede Vollbild-Flaeche in `preview/index.html` traegt eine
   Marke, die Marken stehen in `HOLD_CHIPS`, und jedes Modul, das ein Panel
   oeffnet, ruft `setPanelOpen` mit seinem Namen.
2. Verhalten der Pause: `scripts/js_kette/panel_uhr.mjs` laedt dieselben
   Module mit einem Stub-DOM und prueft `panelPause`, die Marken und die
   Trennung von `game.paused`.
3. Server: `preview/server.py` liefert die Seite und den Kern.

Die Tick-Differenz im laufenden Spiel haengt an einem echten Browser und wird
dort gemessen; dieser Verifier behauptet sie nicht.
"""
from __future__ import annotations

import os
import re
import socket
import subprocess
import sys
import time
import urllib.error
import urllib.request
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
CHIPS = {"age": "ageHold", "day": "dayHold", "save": "saveHold", "work": "workHold"}
MODULE = {
    "age": "preview/lib/world-age.js",
    "day": "preview/lib/day-report.js",
    "save": "preview/lib/save-ui.js",
    "work": "preview/lib/controls.js",
}
FRIST = 90


def _frei() -> int:
    with socket.socket() as sock:
        sock.bind(("127.0.0.1", 0))
        return int(sock.getsockname()[1])


def verdrahtung() -> list[str]:
    fehler: list[str] = []
    html = (ROOT / "preview/index.html").read_text(encoding="utf-8")
    clock = (ROOT / "preview/lib/panel-clock.js").read_text(encoding="utf-8")
    liste = re.search(r"HOLD_CHIPS\s*=\s*\{([^}]*)\}", clock)
    if not liste:
        return ["preview/lib/panel-clock.js: HOLD_CHIPS fehlt"]
    paare = set(re.findall(r"(\w+)\s*:\s*\"(\w+)\"", liste.group(1)))
    for name, chip in CHIPS.items():
        if f'class="holdChip" id="{chip}"' not in html:
            fehler.append(f"preview/index.html: Marke {chip} fuer {name} fehlt")
        if (chip, name) not in paare:
            fehler.append(f"preview/lib/panel-clock.js: {chip} zeigt nicht auf {name}")
        quelle = (ROOT / MODULE[name]).read_text(encoding="utf-8")
        if not re.search(rf'setPanelOpen\("{name}"', quelle):
            fehler.append(f"{MODULE[name]}: setPanelOpen(\"{name}\", ...) fehlt")
    return fehler


def verhalten() -> list[str]:
    lauf = subprocess.run(["node", "scripts/js_kette/panel_uhr.mjs"], cwd=ROOT,
                          capture_output=True, text=True, timeout=FRIST)
    for zeile in lauf.stdout.splitlines():
        print(zeile)
    if lauf.returncode != 0:
        return [f"panel_uhr.mjs Exit {lauf.returncode}: {lauf.stderr.strip()[:200]}"]
    return []


def server() -> list[str]:
    port = _frei()
    # Umgebung erben, nicht ersetzen: sonst schreibt der Kindprozess Bytecode,
    # den die Restliste nicht kennt, und das Gate scheitert an einem Nebeneffekt.
    umgebung = {**os.environ, "HOST": "127.0.0.1", "PORT": str(port),
                "PYTHONDONTWRITEBYTECODE": "1"}
    prozess = subprocess.Popen(
        [sys.executable, "server.py"], cwd=ROOT / "preview", env=umgebung,
        stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
    )
    try:
        basis = f"http://127.0.0.1:{port}"
        for _ in range(FRIST * 2):
            try:
                with urllib.request.urlopen(f"{basis}/", timeout=2) as antwort:
                    if antwort.status == 200 and b"holdChip" in antwort.read():
                        break
            except (urllib.error.URLError, OSError):
                time.sleep(0.5)
        else:
            return [f"preview/server.py liefert auf Port {port} keine Seite mit Marke"]
        anfrage = urllib.request.Request(f"{basis}/api/game", data=b"{}",
                                         headers={"content-type": "application/json"})
        with urllib.request.urlopen(anfrage, timeout=10) as antwort:
            if antwort.status != 200:
                return [f"POST /api/game lieferte {antwort.status}"]
        print(f"PASS  Server liefert Seite mit Marke und /api/game (Port {port})")
        return []
    finally:
        prozess.terminate()
        try:
            prozess.wait(timeout=10)
        except subprocess.TimeoutExpired:
            prozess.kill()


def main() -> int:
    fehler = verdrahtung()
    for eintrag in fehler:
        print(f"FAIL  {eintrag}")
    if not fehler:
        print(f"PASS  Verdrahtung: {len(CHIPS)} Marken, {len(MODULE)} Panels, HOLD_CHIPS vollstaendig")
    fehler += verhalten()
    fehler += server()
    print(f"PANEL_UHR: {'PASS' if not fehler else 'FAIL'} ({len(fehler)} Befunde)")
    return 0 if not fehler else 1


if __name__ == "__main__":
    raise SystemExit(main())
