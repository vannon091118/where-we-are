#!/usr/bin/env bash
# DOC-015: Das Gate laeuft lokal. GitHub Actions und CircleCI gibt es nicht mehr.
set -euo pipefail
cd "$(dirname "$0")/.."
export PYTHONDONTWRITEBYTECODE=1

schritt() { printf '\n== %s\n' "$1"; }
stufe() { if ! "$@"; then echo "STUFE: FAIL ($*)"; exit 1; fi; }

schritt "Buendel"
stufe python3 scripts/patcher/patch_bundle.py --check

schritt "Agent Board"
stufe node .agents_factory/ci/board.mjs --pruefen

schritt "Rollen"
stufe node .agents_factory/ci/rollen-check.mjs

schritt "Preflight"
stufe python3 scripts/preflight.py

schritt "Paritaetsvektor"
stufe python3 scripts/parity.py --vector
stufe python3 scripts/parity.py --check

schritt "Goldwerte"
stufe python3 scripts/golden.py --check

schritt "Panel-Uhr"
stufe python3 scripts/verify_panel_uhr.py

schritt "Patch-Vertrag"
stufe python3 scripts/patcher/patch_tests.py
for suite in patch_check_tests patch_validators_tests patch_mirror_tests patch_impact_tests patch_bundle_tests; do
  stufe python3 "scripts/patcher/$suite.py"
done

schritt "Host-Assets"
[ -d build/assets ] || stufe python3 scripts/build_asset_atlas.py

# Erst die Assets bauen, dann die Restliste pruefen: im frischen Checkout fehlen
# die drei Atlas-Dateien, und die Liste erwartet sie, sobald der Schritt lief.
stufe python3 scripts/patcher/bundle_reste.py --check

schritt "Red-Team"
if [ -x host/build/where-we-are-host ]; then
  stufe python3 scripts/redteam.py
else
  echo "TOOLCHAIN_REQUIRED: host/build/where-we-are-host fehlt; Mutationsmatrix nicht gefahren"
  stufe python3 scripts/redteam.py --skip-mutation
fi

if [ "${1:-alle}" = "visual" ]; then
  schritt "Sichtpruefung Assets"
  stufe python3 scripts/build_asset_atlas.py
  stufe python3 scripts/verify_visual_assets.py
  stufe python3 -m compileall -q scripts preview
fi

schritt "Werkbank-TTY"
stufe python3 scripts/verify_werkbank_tty.py

schritt "Key-Eingabe"
stufe python3 scripts/verify_key_eintragen.py

schritt "Ergebnis"
echo "CI_LOKAL: PASS"
