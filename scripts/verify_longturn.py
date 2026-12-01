#!/usr/bin/env python3
"""Prueft den sichtbaren Longturn: echte Welt-Meilensteine, Bild gegen Zahlen,
Kalender, nicht-schwarze Frames und den kumulativen Tick-Benchmark."""
import json
import os
import subprocess
import sys
from pathlib import Path

from longturn_pixels import (ORANGE, PINK, CYAN, RED, YELLOW, balken_breite,
                             bild_hash, farben_anzahl, komponenten, png_lesen,
                             welt_anteil)

ROOT = Path(__file__).resolve().parent.parent
HOST = ROOT / "host/build/where-we-are-host.exe"
SHOTS = ROOT / "artifacts/longturn-shots"
PLAYTHROUGH = SHOTS / "playthrough.json"
BENCH = ROOT / "artifacts/longturn-bench.json"


def lauf(*args):
    env = dict(os.environ)
    env["HOST_PT_DIR"] = "artifacts/longturn-shots"
    env["HOST_PT_JSON"] = str(PLAYTHROUGH)
    try:
        return subprocess.run([str(HOST), *args], cwd=ROOT, env=env,
                              capture_output=True, text=True, timeout=300)
    except subprocess.TimeoutExpired:
        return subprocess.CompletedProcess([str(HOST), *args], 124, "",
                                           "Timeout nach 300 s")


def check_milestone(m, fehler):
    """Ein Frame muss Welt zeigen und die Formen muessen zu den Zahlen passen."""
    pfad = SHOTS / m.get("file", "")
    if not m.get("file") or not pfad.exists():
        fehler.append(f"Meilenstein {m.get('name')}: Bild fehlt")
        return None
    breite, hoehe, bpp, zeilen = png_lesen(pfad)
    if not zeilen:
        fehler.append(f"Meilenstein {m.get('name')}: PNG unlesbar")
        return None
    if farben_anzahl(zeilen, bpp) < 6:
        fehler.append(f"Meilenstein {m.get('name')}: einfarbig")
    anteil = welt_anteil(zeilen, bpp, 300, 250, 1000, 550)
    if anteil < 0.35:
        fehler.append(f"Meilenstein {m.get('name')}: keine Weltpixel "
                      f"({anteil:.2f})")
    buerger = komponenten(zeilen, bpp, PINK, 8)
    raeume = komponenten(zeilen, bpp, CYAN, 8)
    regionen = komponenten(zeilen, bpp, ORANGE, 8)
    if buerger != m.get("citizens"):
        fehler.append(f"Meilenstein {m.get('name')}: {buerger} Buerger-Punkte "
                      f"statt {m.get('citizens')}")
    if raeume != m.get("rooms"):
        fehler.append(f"Meilenstein {m.get('name')}: {raeume} Haus-Punkte "
                      f"statt {m.get('rooms')}")
    if regionen != m.get("regions"):
        fehler.append(f"Meilenstein {m.get('name')}: {regionen} Claim-Marker "
                      f"statt {m.get('regions')}")
    scale = breite / 640.0
    rot = balken_breite(zeilen, bpp, RED)
    gelb = balken_breite(zeilen, bpp, YELLOW)
    erwartet_rot = round(scale * (m.get("deaths", 0) // 10))
    erwartet_gelb = round(scale * (m.get("arrivals", 0) // 10))
    if abs(rot - erwartet_rot) > 4:
        fehler.append(f"Meilenstein {m.get('name')}: Tote-Balken {rot}px "
                      f"statt ~{erwartet_rot}px")
    if abs(gelb - erwartet_gelb) > 4:
        fehler.append(f"Meilenstein {m.get('name')}: Ankunft-Balken {gelb}px "
                      f"statt ~{erwartet_gelb}px")
    return bild_hash(pfad)


def check_visible(fehler):
    SHOTS.mkdir(parents=True, exist_ok=True)
    for alt in SHOTS.glob("pt-*.png"):
        alt.unlink()
    for alt in ROOT.glob("pt-*.png"):
        alt.unlink()
    result = lauf("--longturn")
    if result.returncode != 0:
        fehler.append(f"Longturn: Exit {result.returncode}: "
                      f"{(result.stderr or '')[-300:]}")
        return
    if not PLAYTHROUGH.exists():
        fehler.append("Longturn: playthrough.json fehlt")
        return
    d = json.loads(PLAYTHROUGH.read_text(encoding="utf-8"))
    if d.get("fehler") != 0:
        fehler.append(f"Longturn: Playthrough meldet {d.get('fehler')} Fehler")
    if d.get("aktionen") != 10 or d.get("screenshots") != 11:
        fehler.append(f"Longturn: {d.get('aktionen')} Aktionen, "
                      f"{d.get('screenshots')} Bilder")
    if d.get("ticksAtPause", 0) < 360 * 144:
        fehler.append(f"Longturn: nur {d.get('ticksAtPause')} Ticks bis Pause")
    tag = d.get("ticksAtPause", 0) // 144
    if d.get("dayAtPause") != tag:
        fehler.append(f"Kalender: Tag {d.get('dayAtPause')} statt {tag}")
    if d.get("yearAtPause") != tag // 360 + 1:
        fehler.append(f"Kalender: Jahr {d.get('yearAtPause')}")
    if d.get("monthAtPause") != (tag % 360) // 30 + 1:
        fehler.append(f"Kalender: Monat {d.get('monthAtPause')}")
    if d.get("dayOfMonthAtPause") != tag % 30 + 1:
        fehler.append(f"Kalender: Monatstag {d.get('dayOfMonthAtPause')}")
    if d.get("hourAtPause") != (d.get("ticksAtPause", 0) % 144) * 10 // 60:
        fehler.append(f"Kalender: Stunde {d.get('hourAtPause')}")
    if d.get("deathsRun") is None:
        fehler.append("Longturn: Tote des Laufs fehlen")
    if d.get("citizensAtPause", 0) <= 20:
        fehler.append(f"Longturn: {d.get('citizensAtPause')} Personen in Pause")
    if d.get("regionsAtPause", 0) < 2:
        fehler.append(f"Longturn: {d.get('regionsAtPause')} Regionen in Pause")
    if d.get("roomsAtPause", 0) <= d.get("roomsInitial", 0):
        fehler.append("Longturn: kein Raum im 602-Tage-Lauf gebaut")

    ms = d.get("milestones", [])
    if len(ms) < 3:
        fehler.append(f"Meilensteine: nur {len(ms)}")
        return
    hashes = []
    for m in ms:
        h = check_milestone(m, fehler)
        if h:
            hashes.append(h)
    if len(set(hashes)) != len(hashes):
        fehler.append("Meilensteine: pixelgleiche Frames")
    namen = [m.get("name") for m in ms]
    if namen[0] != "tag0" or "mitte" not in namen or "pause" not in namen:
        fehler.append(f"Meilensteine: Namen {namen}")
        return
    start, mitte = ms[0], next(m for m in ms if m.get("name") == "mitte")
    ende = next(m for m in ms if m.get("name") == "pause")
    if start.get("tick") != 0 or start.get("day") != 0:
        fehler.append("Tag-0-Meilenstein startet nicht bei Tick 0")
    if not (0 < mitte.get("tick", 0) < ende.get("tick", 0)):
        fehler.append("Laufmitte liegt nicht zwischen Tag 0 und Ende")
    if ende.get("tick") != d.get("ticksAtPause"):
        fehler.append("Ende-Meilenstein passt nicht zu ticksAtPause")
    if ende.get("citizens") != d.get("citizensAtPause"):
        fehler.append("Ende-Meilenstein passt nicht zu citizensAtPause")
    if ende.get("rooms") != d.get("roomsAtPause"):
        fehler.append("Ende-Meilenstein passt nicht zu roomsAtPause")
    if ende.get("regions") != d.get("regionsAtPause"):
        fehler.append("Ende-Meilenstein passt nicht zu regionsAtPause")
    if ende.get("deaths") != d.get("deathsAtPause"):
        fehler.append("Ende-Meilenstein passt nicht zu deathsAtPause")
    if ende.get("arrivals") != d.get("arrivalsAtPause"):
        fehler.append("Ende-Meilenstein passt nicht zu arrivalsAtPause")
    if start.get("rooms") != d.get("roomsInitial"):
        fehler.append("Tag-0-Meilenstein passt nicht zu roomsInitial")
    if not (start.get("citizens", 0) < ende.get("citizens", 0)
            and start.get("rooms", 0) < ende.get("rooms", 0)
            and start.get("regions", 0) <= ende.get("regions", 0)):
        fehler.append("Meilensteine zeigen kein Wachstum")

    shots = sorted(SHOTS.glob("pt-*.png"))
    if len(shots) != 11:
        fehler.append(f"Longturn: {len(shots)} Screenshots statt 11")
    for shot in shots:
        b, h, bpp, zeilen = png_lesen(shot)
        if not zeilen or farben_anzahl(zeilen, bpp) < 3:
            fehler.append(f"Longturn: {shot.name} ist einfarbig")
            break
    if list(ROOT.glob("pt-*.png")):
        fehler.append("Longturn: Bildreste im Wurzelverzeichnis")


def check_bench(fehler):
    result = lauf("--longturn-bench", "1000", "100000")
    if result.returncode != 0:
        fehler.append(f"Bench: Exit {result.returncode}: "
                      f"{(result.stderr or '')[-300:]}")
        return
    if not BENCH.exists():
        fehler.append("Bench: longturn-bench.json fehlt")
        return
    d = json.loads(BENCH.read_text(encoding="utf-8"))
    stages = d.get("stages", [])
    if len(stages) < 2:
        fehler.append(f"Bench: nur {len(stages)} Stufen")
    if d.get("result") != "clear":
        fehler.append(f"Bench: Ergebnis {d.get('result')} (kein clear)")
    for stufe in stages:
        if stufe.get("citizens", 0) <= 0:
            fehler.append(f"Bench: {stufe.get('ticks')} Ticks ohne Personen")
            break
    for i, stufe in enumerate(stages):
        if stufe.get("ticks") != 1000 * (2 ** i):
            fehler.append(f"Bench: Stufe {i + 1} hat {stufe.get('ticks')} "
                          f"Ticks statt {1000 * (2 ** i)}")
    if d.get("result") == "clear" and len(stages) < 5:
        fehler.append(f"Bench: clear, aber nur {len(stages)} Stufen")
    if stages and stages[-1].get("ticks", 0) < 60000:
        fehler.append(f"Bench: groesste Stufe nur {stages[-1].get('ticks')} Ticks")
    if not any(st.get("regions", 0) >= 1 for st in stages):
        fehler.append("Bench: keine Region beansprucht")
    if not any(st.get("rooms", 0) > 0 for st in stages):
        fehler.append("Bench: kein Raum gebaut")


def main():
    if not HOST.exists():
        print(f"BLOCK: Host fehlt: {HOST} (make -C host)")
        return 2
    fehler = []
    check_visible(fehler)
    check_bench(fehler)
    if fehler:
        print("LONGTURN FAIL")
        for punkt in fehler:
            print(f"- {punkt}")
        return 1
    d = json.loads(PLAYTHROUGH.read_text(encoding="utf-8"))
    b = json.loads(BENCH.read_text(encoding="utf-8"))
    ms = d.get("milestones", [])
    beschreibung = ", ".join(
        f"{m['name']} Tag {m['day']} B{m['citizens']}/H{m['rooms']}/"
        f"R{m['regions']}/T{m['deaths']}" for m in ms)
    print(f"LONGTURN PASS sichtbar: {d['aktionen']} Aktionen, "
          f"{d['screenshots']} Bilder, {d.get('ticksAtPause')} Ticks "
          f"(Tag {d.get('dayAtPause')}, Jahr {d.get('yearAtPause')} Monat "
          f"{d.get('monthAtPause')} Tag {d.get('dayOfMonthAtPause')}, "
          f"{d.get('hourAtPause')}:{d.get('minuteAtPause'):02d}), "
          f"Meilensteine {beschreibung}; BENCH {b['stageCount']} Stufen bis "
          f"{b['stages'][-1]['ticks']} Ticks ({b['result']})")
    return 0


if __name__ == "__main__":
    sys.exit(main())
