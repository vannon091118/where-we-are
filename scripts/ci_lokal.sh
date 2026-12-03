#!/usr/bin/env bash
# DOC-015: Das Gate laeuft lokal. GitHub Actions und CircleCI gibt es nicht mehr.
set -euo pipefail
cd "$(dirname "$0")/.."

schritt() { printf '\n== %s\n' "$1"; }
stufe="${1:-alle}"

schritt "Preflight"
python3 scripts/preflight.py
python3 scripts/patcher/patch_bundle.py --check

schritt "Paritaetsvektor"
python3 scripts/parity.py --vector

schritt "Goldwerte"
python3 scripts/golden.py --check

schritt "Patch-Vertrag"
python3 scripts/patcher/patch_tests.py
for suite in patch_check_tests patch_validators_tests patch_mirror_tests patch_impact_tests; do
  python3 "scripts/patcher/$suite.py"
done

schritt "Host-Assets"
[ -d build/assets ] || python3 scripts/build_asset_atlas.py

schritt "Red-Team"
if [ -x host/build/where-we-are-host ]; then
  python3 scripts/redteam.py
else
  echo "TOOLCHAIN_REQUIRED: host/build/where-we-are-host fehlt; Mutationsmatrix nicht gefahren"
  python3 scripts/redteam.py --skip-mutation
fi

if [ "$stufe" = "visual" ]; then
  schritt "Sichtpruefung Assets"
  python3 scripts/build_asset_atlas.py
  python3 scripts/verify_visual_assets.py
  python3 -m compileall -q scripts preview
fi

schritt "Ergebnis"
echo "CI_LOKAL: PASS"
