#!/usr/bin/env python3
"""Build-, SSOT- und C-Testprüfung für Preflight."""
from __future__ import annotations

import subprocess
import sys
from pathlib import Path


def run_build_checks(root: Path, blocking: list[str]) -> str:
    """Baut, testet, blockt bei Fehlern und liefert die letzte Testsumme."""
    summary = ""
    # Build & Test-Check (F-12): Preflight baut den SimCore-Kern (inklusive
    # libsimcore.so) und fuehrt die C-Tests aus. Ein Test-Ausfall blockiert,
    # statt still PASS zu melden.
    # Nur versionierte Artefakte blockieren. Der Ordner ist ignoriert; dieser
    # Lauf baut selbst hinein und darf sich nicht als Baustelle melden.
    tracked = subprocess.run(
        ["git", "ls-files", "cpp-core/build"], cwd=root, capture_output=True, text=True,
    )
    if tracked.returncode == 0 and tracked.stdout.strip():
        blocking.append(
            "cpp-core/build/ enthaelt versionierte Build-Artefakte; 'make clean' vor Commit ausfuehren"
        )

    try:
        compile_result = subprocess.run(
            ["make", "-C", str(root / "cpp-core"), "clean",
             "build/test_simcore", "build/libsimcore.so", "build/libsimcore.a",
             "build/simcore_cli"],
            capture_output=True, text=True, timeout=120,
        )
        if compile_result.returncode != 0:
            blocking.append(
                "make clean build/test_simcore build/libsimcore.so fehlgeschlagen: "
                f"{compile_result.stderr.strip() or compile_result.stdout.strip()}"
            )
        else:
            print("Build-Test: Kompilierung erfolgreich")
            ssot = subprocess.run([sys.executable, str(root / "scripts" / "verify_ssot.py")], capture_output=True, text=True, timeout=60, cwd=root)
            if ssot.returncode:
                blocking.append(f"SSOT-Konstanten verletzt: {ssot.stdout.strip() or ssot.stderr.strip()}")
            else:
                print("SSOT: Konstanten und Quellregeln bestanden")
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
                        # Die Binärdatei druckt mehrere Zwischenergebnisse; der Bericht
                        # nennt nur die letzte, vollständige Summe.
                        for line in run_result.stdout.splitlines():
                            if "Ergebnis:" in line or "Tests bestanden" in line or "Result:" in line:
                                summary = line.strip()
                        if summary:
                            print(f"Tests: {summary}")
                except (OSError, PermissionError) as exc:
                    # noexec auf Android-Dateisystem: natives Binary kann hier
                    # nicht ausgeführt werden. Kompilierung war erfolgreich;
                    # das ist eine Infrastruktur-Grenze, kein Code-Problem.
                    print(f"Hinweis: Test-Ausfuehrung auf noexec-Dateisystem nicht moeglich: {exc}")
                    print("Kompilierung erfolgreich, Test-Binary erstellt aber nicht ausfuehrbar.")
    except (FileNotFoundError, subprocess.TimeoutExpired) as exc:
        blocking.append(f"Build-Test nicht ausfuehrbar: {exc}")
    return summary
