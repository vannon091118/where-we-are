#!/usr/bin/env python3
"""Werkbank im echten TTY treiben: Tasten 1/2/3 und q ueber eine PTY.

Kein `--once`, kein `--zustand`, kein nachgebauter Zustand: das Skript startet
`tools/werkbank-live.mjs` an einer Pseudoterminal, schickt die Tasten und
prueft, dass jede Taste den erwarteten Screen rendert und `q` den Prozess mit
Exit 0 beendet. Ausgabe ist der wiederholbare Beleg (Screens ohne ANSI).
"""
from __future__ import annotations

import os
import pty
import re
import select
import subprocess
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
LIVE = ROOT / "tools" / "werkbank-live.mjs"
ANSI = re.compile(r"\x1b\[[0-9;?]*[A-Za-z]")
FRIST = 30.0


def sauber(text: str) -> str:
    return ANSI.sub("", text).replace("\r", "")


class Tty:
    def __init__(self, run: str | None = None) -> None:
        self.master, slave = pty.openpty()
        env = dict(os.environ)
        env["TERM"] = "xterm-256color"
        self.proc = subprocess.Popen(
            ["node", str(LIVE), *(["--run", run] if run else [])],
            cwd=str(ROOT),
            stdin=slave,
            stdout=slave,
            stderr=slave,
            env=env,
            close_fds=True,
            start_new_session=True,
        )
        os.close(slave)
        self.puffer = ""

    def lesen(self, bis: float) -> bool:
        """Liest, bis die Frist um ist; True, solange der Kanal offen ist."""
        rest = bis - time.monotonic()
        if rest <= 0:
            return False
        bereit, _, _ = select.select([self.master], [], [], rest)
        if not bereit:
            return False
        try:
            stueck = os.read(self.master, 65536)
        except OSError:
            return False
        if not stueck:
            return False
        self.puffer += stueck.decode("utf-8", "replace")
        return True

    def warten_auf(self, marke: str, frist: float = FRIST) -> str:
        ende = time.monotonic() + frist
        while marke not in sauber(self.puffer):
            if not self.lesen(ende):
                break
        return self.screen()

    def taste(self, zeichen: str) -> None:
        os.write(self.master, zeichen.encode("utf-8"))

    def screen(self) -> str:
        text = sauber(self.puffer)
        teile = text.split("\x1b[H") if "\x1b[H" in text else [text]
        return teile[-1].strip("\n")

    def ende(self, frist: float = FRIST) -> int:
        ende = time.monotonic() + frist
        while self.proc.poll() is None and time.monotonic() < ende:
            self.lesen(ende)
        if self.proc.poll() is None:
            self.proc.kill()
            return -1
        return self.proc.returncode


def main() -> int:
    argv = sys.argv[1:]
    run = argv[argv.index("--run") + 1] if "--run" in argv else None
    if not LIVE.is_file():
        print(f"BLOCK: {LIVE} fehlt")
        return 1
    tty = Tty(run)
    fehler: list[str] = []
    if run:
        print(f"TTY: Lauf {run} angefordert")
    start = tty.warten_auf("WERKBANK")
    if run and "KEIN LAUF" in start:
        fehler.append(f"--run {run}: die Werkbank kennt keinen Lauf {run}")
    elif "RUN " not in start and "KEIN LAUF" not in start:
        fehler.append("Startbild ohne RUN/KEIN LAUF")
    tty.taste("2")
    panel2 = tty.warten_auf("WARTESCHLANGE")
    if "WARTESCHLANGE" not in panel2:
        fehler.append("Taste 2 rendert keine Warteschlange")
    tty.taste("3")
    panel3 = tty.warten_auf("EREIGNISSE")
    if "EREIGNISSE" not in panel3:
        fehler.append("Taste 3 rendert keine Ereignisse")
    tty.taste("1")
    panel1 = tty.warten_auf("JOBS")
    if run and "JOBS (" not in panel1:
        fehler.append(f"--run {run}: Taste 1 rendert keine Jobliste")
    elif "JOBS" not in panel1 and "Kein offener Lauf." not in panel1:
        fehler.append("Taste 1 rendert keine Jobliste")
    tty.taste("q")
    code = tty.ende()
    if code != 0:
        fehler.append(f"q beendet nicht mit Exit 0, sondern {code}")
    print("=== Screen nach Start ===")
    print("\n".join(start.splitlines()[:8]))
    for name, marke, screen in (("2", "WARTESCHLANGE", panel2),
                                ("3", "EREIGNISSE", panel3),
                                ("1", "JOBS", panel1)):
        print(f"=== Screen nach Taste {name} ===")
        zeilen = screen.splitlines()
        stelle = next((i for i, z in enumerate(zeilen) if marke in z), 0)
        print("\n".join(zeilen[stelle:stelle + 6]))
    if panel2 == panel1 and panel3 == panel1:
        fehler.append("Tasten 1/2/3 rendern denselben Screen")
    print(f"TTY: Exit nach q = {code}")
    if fehler:
        for punkt in fehler:
            print(f"BLOCK: {punkt}")
        return 1
    print("WERKBANK_TTY: PASS (1, 2, 3 gerendert, q beendet mit 0)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
