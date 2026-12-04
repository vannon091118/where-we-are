#!/usr/bin/env python3
"""Apply-Gate: nur vollstaendig gepruefte Patches, danach Run-Evidence stempeln."""
from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path

HIER = str(Path(__file__).resolve().parent)
SCRIPTS = str(Path(HIER).parent)
for eintrag in (HIER, SCRIPTS):
    if eintrag not in sys.path:
        sys.path.insert(0, eintrag)

import patch_check
import patch_parse
import patch_tx
import patch_validators


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Patch pruefen, anwenden und Beleg stempeln")
    parser.add_argument("--patch", required=True)
    parser.add_argument("--root", default=".")
    parser.add_argument("--mode", choices=("auto",) + patch_check.MODI, default="auto")
    args = parser.parse_args(argv)
    root = Path(args.root).resolve()
    patch = patch_parse.lade(Path(args.patch))
    c_anteil = any(patch_validators.sprache(op["path"]) == "c" for op in patch["operations"])
    mode = args.mode if args.mode != "auto" else ("native" if c_anteil else "vm")
    bericht = patch_check.run(mode, root, args.patch)
    print(json.dumps(bericht, ensure_ascii=False, indent=2))
    if not bericht["apply_allowed"]:
        return patch_check.exit_code(bericht)
    ergebnis = patch_tx.wende_an(root, patch, journal_pfad=None)
    if ergebnis["status"] != "applied":
        print(json.dumps(ergebnis, ensure_ascii=False, indent=2))
        return 1
    sys.path.insert(0, str(root / "scripts"))
    import preflight_run_evidence
    stempel = preflight_run_evidence.stempel(root)
    print(json.dumps({"status": "applied", "touched": ergebnis["touched"],
                      "stempel": stempel}, ensure_ascii=False, indent=2))
    return 0 if stempel == 0 else 1


if __name__ == "__main__":
    sys.exit(main())
