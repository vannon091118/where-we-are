#!/usr/bin/env python3
"""M5.0: Live-Host und simcore_cli muessen denselben Hash liefern.

Der Host baut dieselbe Welt wie die Live-Ansicht, fuehrt den festen
Command-Strom aus `host/m5_live_commands.txt` aus und schreibt
`docs/09-planning/bilder/m5-live-tick.json`. Der Verifier baut dieselbe
Ausgangswelt fuer `simcore_cli` aus dem vorhandenen M3-Setup, ersetzt nur die
Kartenkoordinaten durch `content/site-instances.json` und vergleicht Start- und
Endhash. Kamera und Auswahl werden im Host nach dem Lauf gesetzt; ihr Hash muss
unveraendert bleiben.
"""
from __future__ import annotations

import json
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
EXE = ROOT / "host" / "build" / ("where-we-are-host.exe"
                                 if sys.platform == "win32" else "where-we-are-host")
CLI = ROOT / "cpp-core" / "build" / ("simcore_cli.exe"
                                     if sys.platform == "win32" else "simcore_cli")
SETUP = ROOT / "host" / "m3_commands.txt"
COMMANDS = ROOT / "host" / "m5_live_commands.txt"
SITES = ROOT / "content" / "site-instances.json"
EVIDENCE = ROOT / "docs" / "09-planning" / "bilder" / "m5-live-tick.json"

CREATE = re.compile(r"^create (\d+) (\d+) (-?\d+) (-?\d+)$")


def fail(errors: list[str], message: str) -> None:
    errors.append(message)


def commands() -> list[str]:
    return [line.strip() for line in COMMANDS.read_text(encoding="utf-8").splitlines()
            if line.strip() and not line.lstrip().startswith("#")]


def cli_setup() -> list[str]:
    """M3-Setup bis zum ersten Arbeitseintrag, mit M4-Kartenkoordinaten."""
    instances = json.loads(SITES.read_text(encoding="utf-8"))["instances"]
    positions = {int(site["id"]): (int(site["mapX"]), int(site["mapY"]))
                 for site in instances}
    raw = [line.strip() for line in SETUP.read_text(encoding="utf-8").splitlines()
           if line.strip() and not line.lstrip().startswith("#")]
    try:
        end = raw.index("work 1 2") + 1
    except ValueError as exc:
        raise RuntimeError("M3-Setup endet nicht mit 'work 1 2'") from exc
    setup = []
    replaced = 0
    for line in raw[:end]:
        match = CREATE.match(line)
        if not match:
            setup.append(line)
            continue
        site_id = int(match.group(1))
        if site_id not in positions:
            raise RuntimeError(f"Kartenposition fuer Staette {site_id} fehlt")
        x, y = positions[site_id]
        setup.append(f"create {site_id} {match.group(2)} {x} {y}")
        replaced += 1
    if replaced != len(positions):
        raise RuntimeError(f"{replaced} Staetten ersetzt, {len(positions)} erwartet")
    return setup


def cli_run(setup: list[str], stream: list[str]) -> tuple[str, str]:
    process = subprocess.Popen(
        [str(CLI)], stdin=subprocess.PIPE, stdout=subprocess.PIPE,
        stderr=subprocess.PIPE, text=True, bufsize=1, encoding="utf-8",
    )

    def send(command: str) -> dict:
        assert process.stdin is not None and process.stdout is not None
        process.stdin.write(command + "\n")
        process.stdin.flush()
        line = process.stdout.readline()
        if not line:
            error = process.stderr.read() if process.stderr else ""
            raise RuntimeError(f"CLI endet bei {command!r}: {error.strip()}")
        try:
            return json.loads(line)
        except ValueError as exc:
            raise RuntimeError(f"CLI-Antwort {command!r}: {line[:200]!r}") from exc

    def status(command: str) -> None:
        result = send(command)
        if result.get("status") != 0:
            raise RuntimeError(f"CLI-Command {command!r}: {result}")

    try:
        for command in setup:
            status(command)
        start = send("hash").get("hash")
        if not start:
            raise RuntimeError("CLI liefert keinen StartHash")
        for command in stream:
            status(command)
        end = send("hash").get("hash")
        if not end:
            raise RuntimeError("CLI liefert keinen EndHash")
        return start, end
    finally:
        if process.poll() is None:
            assert process.stdin is not None
            process.stdin.write("quit\n")
            process.stdin.flush()
            try:
                process.wait(timeout=5)
            except subprocess.TimeoutExpired:
                process.kill()
                process.wait(timeout=5)
        if process.returncode not in (0, None):
            error = process.stderr.read() if process.stderr else ""
            raise RuntimeError(f"CLI Exit {process.returncode}: {error.strip()}")


def main() -> int:
    errors: list[str] = []
    for path in (EXE, CLI, SETUP, COMMANDS, SITES):
        if not path.exists():
            fail(errors, f"fehlt: {path.relative_to(ROOT)}")
    if errors:
        for error in errors:
            print("BLOCK: " + error)
        return 1

    stream = commands()
    try:
        setup = cli_setup()
    except (OSError, ValueError, RuntimeError, KeyError) as exc:
        print(f"BLOCK: Setup: {exc}")
        return 1
    if not stream:
        print("BLOCK: leerer M5-Command-Strom")
        return 1

    host = subprocess.run([str(EXE), "--world-live-check"], cwd=ROOT,
                          capture_output=True, text=True)
    if host.returncode != 0:
        print(f"BLOCK: Host Exit {host.returncode}: {host.stderr.strip()}")
        return 1
    try:
        evidence = json.loads(EVIDENCE.read_text(encoding="utf-8"))
    except (OSError, ValueError) as exc:
        print(f"BLOCK: Beleg {EVIDENCE.relative_to(ROOT)}: {exc}")
        return 1

    try:
        cli_start, cli_end = cli_run(setup, stream)
    except (OSError, RuntimeError, ValueError) as exc:
        print(f"BLOCK: CLI: {exc}")
        return 1

    if evidence.get("slice") != "M5.0":
        fail(errors, f"Beleg-Slice {evidence.get('slice')!r} statt 'M5.0'")
    if evidence.get("commandFile") != "host/m5_live_commands.txt":
        fail(errors, "Beleg nennt den falschen Command-Strom")
    if evidence.get("commands") != stream:
        fail(errors, f"Beleg-Commands {evidence.get('commands')} statt {stream}")
    expected_ticks = sum(int(line.split()[1]) for line in stream
                         if line.split()[0] == "tick")
    if evidence.get("tick") != expected_ticks:
        fail(errors, f"Beleg-Tick {evidence.get('tick')} statt {expected_ticks}")
    if evidence.get("startHash") != cli_start:
        fail(errors, f"StartHash Host {evidence.get('startHash')} != CLI {cli_start}")
    if evidence.get("hash") != cli_end:
        fail(errors, f"EndHash Host {evidence.get('hash')} != CLI {cli_end}")
    if evidence.get("hudHash") != cli_end:
        fail(errors, f"HUD-Hash {evidence.get('hudHash')} != CLI {cli_end}")
    if not evidence.get("sameDisplayHash"):
        fail(errors, "Kamera/Auswahl haben den Hash veraendert")
    if evidence.get("displayHash") != evidence.get("hash"):
        fail(errors, "displayHash und hash weichen ab")
    if evidence.get("hash") == evidence.get("startHash"):
        fail(errors, "Tick-Strom hat den Hash nicht veraendert")

    if errors:
        print("BLOCK:")
        for error in errors:
            print(" - " + error)
        return 1
    print(f"PASS M5.0: Host=CLI {evidence['hash']} nach {expected_ticks} Ticks, "
          f"Start {evidence['startHash']}, Kamera/Auswahl hashneutral")
    return 0


if __name__ == "__main__":
    sys.exit(main())
