#!/usr/bin/env python3
"""Build-, SSOT- und C-Testprüfung für Preflight."""
from __future__ import annotations

import re
import subprocess
import sys
from pathlib import Path

from toolchain import finde_make, make_env, make_version


def run_build_checks(root: Path, blocking: list[str]) -> str:
    """Baut, testet, blockt bei Fehlern und liefert die Berichtszeilen."""
    zeilen: list[str] = []
    make_pfad, quelle, gesucht, fehler = finde_make(root)
    if not make_pfad:
        if fehler == "env":
            blocking.append(
                "AGENT_BUILD_TOOLCHAIN ist gesetzt, enthaelt aber kein ausfuehrbares make: "
                + ", ".join(gesucht)
                + "; Repo und PATH werden bewusst nicht versucht."
            )
        else:
            blocking.append(
                "Build-Toolchain nicht gefunden. Gesucht: "
                + ", ".join(gesucht)
                + "; ohne make gibt es keinen Build-Nachweis."
            )
        return "\n".join(zeilen)
    version = make_version(make_pfad)
    zeilen.append(f"Toolchain: {quelle} -> {make_pfad}")
    zeilen.append(f"make: {version}")
    if version.startswith("nicht ermittelbar"):
        blocking.append(
            f"make --version nicht ermittelbar ({make_pfad}); die Toolchain gilt als nicht nutzbar."
        )
        return "\n".join(zeilen)

    tracked = subprocess.run(
        ["git", "ls-files", "cpp-core/build"], cwd=root, capture_output=True, text=True,
    )
    if tracked.returncode == 0 and tracked.stdout.strip():
        blocking.append(
            "cpp-core/build/ enthaelt versionierte Build-Artefakte; 'make clean' vor Commit ausfuehren"
        )

    try:
        compile_result = subprocess.run(
            [make_pfad, "-C", str(root / "cpp-core"), "clean", "all"],
            capture_output=True, text=True, timeout=120, env=make_env(make_pfad),
        )
        if compile_result.returncode != 0:
            blocking.append(
                "make clean all fehlgeschlagen: "
                f"{compile_result.stderr.strip() or compile_result.stdout.strip()}"
            )
        else:
            zeilen.append("Build-Test: Kompilierung erfolgreich")
            # Das Gate baut denselben Satz wie `make all` und legt die Assets
            # dazu: nur so beschreibt die Erwartungsliste genau den Baum, den
            # der Lauf hinterlaesst.
            atlas = subprocess.run(
                [sys.executable, str(root / "scripts" / "build_asset_atlas.py")],
                capture_output=True, text=True, timeout=60, cwd=root,
            )
            if atlas.returncode != 0:
                blocking.append(
                    "build_asset_atlas.py fehlgeschlagen: "
                    f"{atlas.stderr.strip() or atlas.stdout.strip()}"
                )
            ssot = subprocess.run([sys.executable, str(root / "scripts" / "verify_ssot.py")], capture_output=True, text=True, timeout=60, cwd=root)
            if ssot.returncode:
                blocking.append(f"SSOT-Konstanten verletzt: {ssot.stdout.strip() or ssot.stderr.strip()}")
            else:
                zeilen.append("SSOT: Konstanten und Quellregeln bestanden")
            test_bin = root / "cpp-core" / "build" / "test_simcore"
            if not test_bin.exists():
                test_bin = root / "cpp-core" / "build" / "test_simcore.exe"
            if not test_bin.exists():
                blocking.append(
                    "Testbinary fehlt: weder build/test_simcore noch build/test_simcore.exe"
                )
            else:
                try:
                    run_result = subprocess.run(
                        [str(test_bin)],
                        capture_output=True, text=True, timeout=60,
                    )
                    if run_result.returncode != 0:
                        blocking.append(
                            f"Test-Ausfuehrung fehlgeschlagen: "
                            f"{run_result.stderr.strip() or run_result.stdout.strip()}"
                        )
                    else:
                        # Die Binaerdatei druckt mehrere Zwischenergebnisse; der Bericht
                        # nennt nur die letzte, vollstaendige Summe.
                        gefunden = ""
                        for line in run_result.stdout.splitlines():
                            if "Ergebnis:" in line or "Tests bestanden" in line or "Result:" in line:
                                gefunden = line.strip()
                        if not gefunden:
                            blocking.append("Testsumme fehlt: das Testbinary meldet kein Ergebnis.")
                        else:
                            zeilen.append(f"Tests: {gefunden}")
                            fehl = re.search(r"(\d+)\s+(failed|fehlgeschlagen)", gefunden)
                            if not fehl:
                                blocking.append(f"Testsumme ohne Fehlschlag-Angabe: {gefunden}")
                            elif int(fehl.group(1)) > 0:
                                blocking.append(
                                    f"Testbinary meldet {fehl.group(1)} fehlgeschlagene Tests: {gefunden}"
                                )
                except (OSError, subprocess.TimeoutExpired) as exc:
                    # noexec auf Android-Dateisystem: natives Binary kann hier
                    # nicht ausgefuehrt werden. Ohne Testlauf gibt es kein PASS.
                    blocking.append(f"Test-Ausfuehrung nicht moeglich: {exc}")
    except (OSError, subprocess.TimeoutExpired) as exc:
        blocking.append(f"Build-Test nicht ausfuehrbar: {exc}")
    return "\n".join(zeilen)
