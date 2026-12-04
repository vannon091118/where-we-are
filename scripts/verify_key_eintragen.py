#!/usr/bin/env python3
"""Sechs Szenarien fuer scripts/key-eintragen.sh, ohne echten Schluessel.

Das Skript wird mit `--datei` in ein Wegwerfverzeichnis gelenkt; jeder Fall
prueft Exit-Code, Dateiinhalt, Rechte und dass die Eingabe nirgends im Output
auftaucht. Der Fehlerfall schreibt in ein Verzeichnis, dessen Elternpfad eine
regulaere Datei ist: dort scheitert `mkdir -p`, und der Lauf muss mit Exit 1
enden, ohne "GESCHRIEBEN" zu drucken.
"""
from __future__ import annotations

import re
import stat
import subprocess
import sys
import tempfile
from pathlib import Path

SKRIPT = Path(__file__).resolve().parent / "key-eintragen.sh"
MAX_SZENARIEN = 6


def lauf(datei: Path, eingabe: str) -> subprocess.CompletedProcess[str]:
    return subprocess.run(
        ["bash", str(SKRIPT), "--datei", str(datei)],
        input=eingabe, capture_output=True, text=True, timeout=120,
    )


def zeilen(datei: Path) -> list[str]:
    return datei.read_text(encoding="utf-8").splitlines()


def modus(datei: Path) -> int:
    return stat.S_IMODE(datei.stat().st_mode)


def ohne_echo(ergebnis: subprocess.CompletedProcess[str], *werte: str) -> list[str]:
    """Die Eingabe darf in keiner Ausgabe auftauchen."""
    ausgabe = ergebnis.stdout + ergebnis.stderr
    return [
        f"Eingabe '{wert}' erscheint im Output"
        for wert in werte if wert and wert in ausgabe
    ]


def szenarien(wurzel: Path) -> tuple[list[str], int]:
    fehler: list[str] = []
    faelle = 0

    faelle += 1
    datei = wurzel / "zwei.env"
    ergebnis = lauf(datei, "key1,key2\n")
    if ergebnis.returncode != 0:
        fehler.append(f"zwei Schluessel: Exit {ergebnis.returncode}")
    elif zeilen(datei) != ["AGENT_KEYS=key1,key2"]:
        fehler.append(f"zwei Schluessel: Inhalt {zeilen(datei)}")
    elif modus(datei) != 0o600:
        fehler.append(f"zwei Schluessel: Modus {oct(modus(datei))} statt 0o600")
    fehler.extend(f"zwei Schluessel: {x}" for x in ohne_echo(ergebnis, "key1", "key2"))

    faelle += 1
    datei = wurzel / "trenner.env"
    ergebnis = lauf(datei, "  key3 ; key4 \n")
    if ergebnis.returncode != 0:
        fehler.append(f"Trenner: Exit {ergebnis.returncode}")
    elif zeilen(datei) != ["AGENT_KEYS=key3,key4"]:
        fehler.append(f"Trenner: Inhalt {zeilen(datei)}")
    fehler.extend(f"Trenner: {x}" for x in ohne_echo(ergebnis, "key3", "key4"))

    faelle += 1
    datei = wurzel / "leer.env"
    ergebnis = lauf(datei, "\n")
    if ergebnis.returncode != 1:
        fehler.append(f"leere Eingabe: Exit {ergebnis.returncode} statt 1")
    if datei.exists():
        fehler.append("leere Eingabe: Datei wurde angelegt")

    faelle += 1
    datei = wurzel / "zeichen.env"
    ergebnis = lauf(datei, 'a$b"c\n')
    if ergebnis.returncode != 1:
        fehler.append(f"Sonderzeichen: Exit {ergebnis.returncode} statt 1")
    if datei.exists():
        fehler.append("Sonderzeichen: Datei wurde angelegt")

    faelle += 1
    datei = wurzel / "bestand.env"
    datei.write_text("ANDERE=1\nAGENT_KEYS=alt\n", encoding="utf-8")
    ergebnis = lauf(datei, "neu1,neu2\n")
    inhalt = zeilen(datei) if datei.exists() else []
    keys = [z for z in inhalt if re.match(r"^AGENT_KEYS=", z)]
    if ergebnis.returncode != 0:
        fehler.append(f"Bestand: Exit {ergebnis.returncode}")
    elif "ANDERE=1" not in inhalt:
        fehler.append(f"Bestand: fremde Zeile verloren, Inhalt {inhalt}")
    elif keys != ["AGENT_KEYS=neu1,neu2"]:
        fehler.append(f"Bestand: AGENT_KEYS-Zeilen {keys}")
    elif modus(datei) != 0o600:
        fehler.append(f"Bestand: Modus {oct(modus(datei))} statt 0o600")
    fehler.extend(f"Bestand: {x}" for x in ohne_echo(ergebnis, "neu1", "neu2"))

    faelle += 1
    sperre = wurzel / "sperre"
    sperre.write_text("kein Verzeichnis", encoding="utf-8")
    datei = sperre / "unter" / "keys.env"
    ergebnis = lauf(datei, "key5\n")
    if ergebnis.returncode == 0:
        fehler.append("Schreibfehler: Exit 0 trotz nicht anlegbarem Verzeichnis")
    if "GESCHRIEBEN" in ergebnis.stdout:
        fehler.append("Schreibfehler: meldet GESCHRIEBEN, obwohl nichts geschrieben wurde")
    if datei.exists():
        fehler.append("Schreibfehler: Datei existiert trotz Fehler")

    if faelle != MAX_SZENARIEN:
        fehler.append(f"{faelle} Szenarien gelaufen, {MAX_SZENARIEN} erwartet")
    return fehler, faelle


def main() -> int:
    if not SKRIPT.is_file():
        print(f"BLOCK: {SKRIPT} fehlt")
        return 1
    with tempfile.TemporaryDirectory(prefix="key-eintragen-") as tmp:
        fehler, faelle = szenarien(Path(tmp))
    if fehler:
        for punkt in fehler:
            print(f"FAIL: {punkt}")
        print(f"KEY-EINGABE: FAIL ({len(fehler)} Abweichungen in {faelle} Szenarien)")
        return 1
    print(f"KEY-EINGABE: PASS ({faelle} Szenarien, kein Echo, Fehlerfall mit Exit 1)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
